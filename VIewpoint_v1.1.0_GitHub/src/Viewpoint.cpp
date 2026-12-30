#include "controls.h"
// Viewpoint - Ego-Kamera fuer GTA VI (Build 1.0.2.1, Vodka + ViceHook). Nur offline.
// Aufbau:  camera   Viewport-Haken, rechnet Auge und Blick einmal pro Bild
//          skeleton Kopf messen und verstecken, Weltmatrix der Figur
//          look     Maus/Stick im Fahrzeug
//          settings Viewpoint.ini     menu  Oberflaeche
//          diese Datei: Script-Schleife (Spielzustand einsammeln, Vorgaben an die Kamera)
#include "camera.h"
#include "common.h"
#include "lang.h"
#include "look.h"
#include "main.h"
#include "menu.h"
#include "settings.h"
#include "skeleton.h"

namespace vp {

HMODULE g_module;
std::uintptr_t g_base;

namespace {

volatile bool g_toggle = false, g_logReq = false, g_lt = false;
bool g_active = false, g_buildOk = false;

void writeLog(const char* why) {
    char path[MAX_PATH];
    modPath(path, ".log");
    if (FILE* f = std::fopen(path, "a")) {
        std::fprintf(f, "--- %s\n", why);
        camera::describe(f);
        skel::describe(f);
        std::fprintf(f, "  Einstellungen: VehUp/Fwd/Side %.2f/%.2f/%.2f, VehSyncMs %.0f, Cockpit %.0f, AimMode %.0f\n",
                     static_cast<double>(cfg.vUp), static_cast<double>(cfg.vFwd), static_cast<double>(cfg.vSide),
                     static_cast<double>(cfg.syncMs), static_cast<double>(cfg.cockpit), static_cast<double>(cfg.aimMode));
        std::fclose(f);
    }
}

// Build-Erkennung an mehreren Stellen: andere Mods oder der Runner duerfen einzelne davon umschreiben.
// Passen mindestens zwei, ist es 1.0.2.1. Die Befunde stehen im Log.
bool checkBuild() {
    if (g_buildOk) return true;
    typedef void* (*BaseFn)();
    const BaseFn base = dynProc<BaseFn>(GetModuleHandleW(L"ViceHook.dll"), "getGameBase");
    if (base) g_base = reinterpret_cast<std::uintptr_t>(base());
    struct Site { std::uintptr_t rva; std::uint8_t sig[8]; const char* name; };
    static const Site sites[] = {
        {0x4F2B0E0, {0xC5, 0xF9, 0x6F, 0x05, 0x88, 0x1E, 0x10, 0x05}, "Kamera-Lesen"},
        {0x4A2489B, {0xC5, 0xF8, 0x28, 0x74, 0x24, 0x30, 0x48, 0x83}, "nach Viewport-Aufruf"},
        {0x874E80, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48}, "Viewport-Funktion"},
        {0x4DA5740, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54}, "Pose"},
    };
    char path[MAX_PATH];
    modPath(path, ".log");
    FILE* f = std::fopen(path, "a");
    int hits = 0;
    for (const Site& s : sites) {
        std::uint8_t got[8] = {};
        const bool read = g_base && readMem(g_base + s.rva, got, sizeof got);
        const bool same = read && !std::memcmp(got, s.sig, sizeof got);
        hits += same;
        if (f) std::fprintf(f, "  %-22s +%llX: %s %02X %02X %02X %02X %02X %02X %02X %02X\n", s.name,
                            static_cast<unsigned long long>(s.rva), same ? "ok      " : read ? "anders  " : "unlesbar",
                            got[0], got[1], got[2], got[3], got[4], got[5], got[6], got[7]);
    }
    g_buildOk = hits >= 2;
    if (f) {
        std::fprintf(f, "Spiel-Basis %llX, %d von 4 Stellen passen: %s\n", static_cast<unsigned long long>(g_base), hits,
                     g_buildOk ? "Build 1.0.2.1" : "UNBEKANNT");
        std::fclose(f);
    }
    return g_buildOk;
}

void onKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL wasDown, BOOL isUp) {
    if (key == 0xC9) g_lt = !isUp;       // VK_GAMEPAD_LEFT_TRIGGER
    if (isUp) return;
    if (key == VK_NUMPAD0 && !wasDown) g_logReq = true;
    else if (controls::keyboard(key,!wasDown)) g_toggle = true;
}

// Zielt der Spieler? Taste und Spielsignal zusammen, kurzes Flackern wird ueberbrueckt
bool aimingNow() {
    static DWORD until = 0, released = 0;
    static bool wasHeld = false;
    const DWORD now = GetTickCount();
    const bool held = look::aimHeld() || g_lt;
    if (wasHeld && !held) { released = now; until = 0; }          // losgelassen: sofort vorbei
    wasHeld = held;
    if (held) return true;
    if (released && now - released < 600) return false;           // Spielsignal haengt noch nach
    if (PLAYER::IS_PLAYER_FREE_AIMING(PLAYER::GET_PLAYER_INDEX())) until = now + 350;
    return timerLive(until, now, 350);
}

// Im Stand dreht sich der Koerper mit; die Drehanimation kommt vom Spiel
void turnBody(Ped me, float fx, float fy) {
    static bool turning = false;
    if (cfg.turn < 0.5f || ENTITY::GET_ENTITY_SPEED(me) > 0.3f || PED::IS_PED_RAGDOLL(me) || PED::IS_PED_FALLING(me) ||
        PED::IS_PED_CLIMBING(me) || PED::IS_PED_JUMPING(me)) {
        turning = false;
        return;
    }
    const float yaw = std::atan2(-fx, fy);
    const float diff = std::fabs(wrapAngle(yaw - ENTITY::GET_ENTITY_HEADING(me))) * 57.29578f;
    if (diff > cfg.turnAngle) turning = true;
    else if (diff < 8) turning = false;
    if (turning) PED::SET_PED_DESIRED_HEADING(me, yaw);
}

// Anteil des Weges Kopf -> Kamera, der frei ist (Strahl gegen Welt und Objekte)
float freeShare(Ped me, V3 head, V3 eye) {
    const V3 way = eye - head;
    const float L = len(way) + 0.30f;
    if (L < 0.35f) return 1;
    const V3 end = head + norm(way) * L;
    Vector3 a{}, b{};
    a.x = head.x; a.y = head.y; a.z = head.z;
    b.x = end.x; b.y = end.y; b.z = end.z;
    const int handle = SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(a, b, 1 | 16, me, 7);
    alignas(16) std::uint8_t hit[64] = {}, at[64] = {}, normal[64] = {}, ent[64] = {};
    auto ptr = [](void* p) { return static_cast<Any>(reinterpret_cast<std::uintptr_t>(p)); };
    SHAPETEST::GET_SHAPE_TEST_RESULT(handle, ptr(hit), ptr(at), ptr(normal), ptr(ent), FALSE);
    int flag = 0;
    float e[3];
    std::memcpy(&flag, hit, sizeof flag);
    std::memcpy(e, at, sizeof e);
    if (!flag) return 1;
    const float d = len(V3{e[0], e[1], e[2]} - head);
    return d < L + 0.5f ? clampf((d - 0.30f) / (L - 0.30f), 0, 1) : 1;
}

// WEAPON_UNARMED zaehlt als keine Waffe
unsigned heldWeapon(unsigned hash) { return hash == 0xA2719263u ? 0 : hash; }

// Gehaltene Waffe lesen und beim Wechsel deren Werte laden
Hash trackWeapon(Ped me) {
    static Hash last = 0;
    const Hash weapon = WEAPON::_GET_PED_CURRENT_HELD_WEAPON(me);
    if (weapon != last) {
        if (menu::isOpen()) saveSettings();
        last = weapon;
        loadSight(heldWeapon(static_cast<unsigned>(weapon)));
    }
    return weapon;
}

// ViceHook 0.29.2+, script thread. Release only our own request.
bool nativeSight(bool want) {
    static auto mode = dynProc<int(*)()>(GetModuleHandleW(L"ViceHook.dll"), "cameraViewMode");
    static auto set = dynProc<BOOL(*)(int)>(GetModuleHandleW(L"ViceHook.dll"), "cameraViewModeSet");
    static bool owned = false, warned = false;
    if (!want && !owned) warned = false;
    if (want != owned && (!want || !warned)) {
        if (set && mode && set(want ? 2 : -1)) owned = want;
        else if (!warned) { warned = true; showNotification("VIewpoint: native camera unavailable"); }
    }
    return want && owned && mode && mode() == 2;
}

// Measure range on the original gameplay ray. Rebuild direction in the viewport
// so a low script rate does not freeze mouse input between ticks.
float aimRange(Ped me, Vector3 rot) {
    struct Hit { Vector3 pos, normal; Entity entity; };
    static_assert(sizeof(Hit) == 48);
    static auto ray = dynProc<int(*)(const Vector3*,const Vector3*,int,Entity,int,Hit*)>(
        GetModuleHandleW(L"ViceHook.dll"), "raycast");
    if (!ray) return 25;
    const auto frame = camera::status();
    const bool fresh = frame.sampleTime && GetTickCount()-frame.sampleTime < 100;
    const auto a = fresh ? Vector3{frame.original.x,frame.original.y,frame.original.z} : CAM::GET_GAMEPLAY_CAM_COORD();
    const float c = std::cos(rot.x);
    const V3 f = fresh ? frame.forward : V3{-std::sin(rot.z)*c, std::cos(rot.z)*c, std::sin(rot.x)};
    const Vector3 b{a.x+300*f.x, a.y+300*f.y, a.z+300*f.z};
    Hit h{};
    int result = ray(&a, &b, -1, me, 4, &h);
    if (result != 1) return result == 0 ? 300.f : 25.f;
    float d = dot(V3{h.pos.x-a.x,h.pos.y-a.y,h.pos.z-a.z},f);
    return d > 0 && d <= 301 ? d : 25.f;
}

struct Frame { bool ok = false, car = false, aiming = false; unsigned weapon = 0; };

// Spielzustand einsammeln und die Vorgaben fuer die Kamera setzen
Frame update() {
    Frame out;
    const Ped me = PLAYER::PLAYER_PED_ID();
    camera::Params p;
    static float push = 0, fovSpeed = 0, share = 1;
    static double last = 0;
    static DWORD lastAim = 0, lastGameplay = 0;
    static DWORD enterUntil = 0, resolveAt = 0;


    const double now = nowSec();
    const float dt = last > 0 ? clampf(static_cast<float>(now - last), 0, 0.1f) : 0.016f;
    last = now;
    const DWORD tick = GetTickCount();

    if (!me.valid() || ENTITY::IS_ENTITY_DEAD(me) || CAM::IS_SCREEN_FADED_OUT() || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS() ||
        CAM::IS_CINEMATIC_CAM_RENDERING()) {
        lastAim = lastGameplay = 0;
        nativeSight(false);
        camera::set(p);
        skel::hideFor(0);
        return out;
    }
    const bool car = PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE);
    bool entering = !car && (PED::IS_PED_GETTING_INTO_A_VEHICLE(me) || PED::IS_PED_JACKING(me) ||
                             PED::GET_VEHICLE_PED_IS_ENTERING(me, FALSE).valid());
    if (entering) enterUntil = tick + 1600;
    entering = timerLive(enterUntil, tick, 1600);
    const bool aiming = car ? static_cast<bool>(PLAYER::IS_PLAYER_FREE_AIMING(PLAYER::GET_PLAYER_INDEX())) : aimingNow();

    const Hash weapon = trackWeapon(me);
    const bool own = !car && wcam.own > 0.5f && heldWeapon(static_cast<unsigned>(weapon));

    // Zu Fuss nur, wenn die Spielkamera zeichnet (Cutscenes, Telefon, Laeden bleiben unberuehrt)
    const bool sniper = weapon && WEAPON::_IS_WEAPON_SNIPER(weapon);
    const bool sightMode = !car && !entering && cfg.aimMode > 1.5f && heldWeapon(weapon) && !sniper;
    p.sight = sightMode;
    const bool footAim = aiming && !car;
    p.nativeReady = nativeSight(sightMode && aiming);
    const bool vanillaAim = !car && (cfg.aimMode < 0.5f || sniper);
    const bool gameplay = car || CAM::IS_GAMEPLAY_CAM_RENDERING();
    if (!sightMode) lastAim = lastGameplay = 0;
    else {
        if (gameplay) lastGameplay = tick;
        if (footAim) lastAim = tick;
        p.resumeFoot = footAim || (lastAim && tick-lastAim < 250);
    }
    // A short gap between follow and aim cameras must not restart the chase-camera blend.
    const bool bridge = p.resumeFoot || (lastGameplay && tick-lastGameplay < 85);
    const bool base = gameplay || aiming || entering || bridge;
    const bool ok = base && !(aiming && (vanillaAim || sniper));

    if (footAim) skel::hideFor(0);
    if (tick - resolveAt > 500) { resolveAt = tick; skel::resolve(me, !aiming); }

    // Restore the original first-person camera push outside native sights.
    const float target = ok && aiming && !car && !sightMode ? 1.0f : 0.0f;
    push += (target - push) * ease(dt, target > push ? 0.08f : 0.45f);
    if (sightMode || (push < 0.002f && target == 0)) push = 0;
    if (sightMode) {
        p.zoom = cfg.nativeFovOn > .5f ? clampf(cfg.nativeFov,25,105) : 0;
        p.blendMs = clampf(cfg.nativeBlendMs,0,500);
        p.aimOffset = {clampf(cfg.nativeSide,-.15f,.15f),
                       clampf(cfg.nativeForward,-.10f,.25f),
                       clampf(cfg.nativeUp,-.15f,.15f)};
    }

    // Beim Zielen bleibt der Kopf unangetastet: das Spiel behaelt die Third-Person-Haltung
    skel::setExtras(cfg.extras > 0.5f);
    const bool hide = base && !footAim && cfg.hideHead > 0.5f;

    const skel::Head h = skel::head();
    skel::Matrix body;
    const bool haveMat = now - h.t < 0.5 && skel::readMatrix(h.matrix, body);
    if (!hide) skel::hideFor(0);
    else if (haveMat) skel::hideFor(400, !car, footAim);
    V3 head;
    if (haveMat)
        head = body.pos + body.b.r * h.local.x + body.b.f * h.local.y + body.b.u * h.local.z;
    else {
        const Vector3 b = PED::GET_PED_BONE_COORDS(me, 21030, Vector3{});
        head = {b.x, b.y, b.z};
    }

    p.apply = base && !(vanillaAim && footAim);
    p.buttons = !car;
    p.vanillaAim = vanillaAim;
    p.car = car && cfg.cockpit > 0.5f;
    p.carAim = car && PLAYER::IS_PLAYER_FREE_AIMING(PLAYER::GET_PLAYER_INDEX());
    p.hideHead = hide && !footAim;
    p.fwd = car ? cfg.vFwd : (entering ? 0.05f : (own ? wcam.fwd : cfg.fwd) + cfg.aimPush * push);
    p.up = car ? cfg.vUp : (own ? wcam.up : cfg.up);
    p.side = car ? cfg.vSide : (own ? wcam.side : cfg.side);
    p.lookDown = car || entering ? 0 : cfg.lookDown;
    p.runFwd = car || entering ? 0 : cfg.runFwd;
    p.smooth = cfg.smooth;
    p.tilt = cfg.tilt;
    p.mouseSens = cfg.mouseSens;
    p.recenter = cfg.recenter;
    p.syncMs = cfg.syncMs;
    p.hair = cfg.hair > 0.5f;
    p.converge = ok && !car && !entering && !vanillaAim && !sightMode && heldWeapon(weapon) && cfg.egoAlign > 0.5f;
    p.fallbackHead = head;
    p.aiming = footAim;
    p.aimNear = (!car && ((cfg.aimMode > .5f && cfg.aimMode < 1.5f) || sightMode)) && cfg.hideHead > 0.5f ? (own ? wcam.aimNear : cfg.aimNear) : 0;


    const float speed = ENTITY::GET_ENTITY_SPEED(me);
    const float k = clampf((speed - (car ? 8.0f : 4.0f)) / (car ? 35.0f : 4.0f), 0, 1);
    fovSpeed += (k - fovSpeed) * ease(dt, 0.15f);
    p.fov = (car ? cfg.vFov : (own ? wcam.fov : cfg.fov)) + cfg.speedFov * fovSpeed;
    p.nearClip = std::max(0.06f, car ? cfg.vNear : cfg.nearClip);

    const Vector3 camRot = CAM::GET_GAMEPLAY_CAM_ROT(2);
    if (p.converge && aiming) p.zero = aimRange(me, camRot);
    const float yaw = camRot.z, fx = -std::sin(yaw), fy = std::cos(yaw);
    float want = 1;
    if (ok && !car && cfg.collide > 0.5f)
        want = freeShare(me, head, head + V3{fx, fy, 0} * p.fwd + V3{fy, -fx, 0} * p.side + V3{0, 0, p.up});
    share = want < share ? want : share + (want - share) * ease(dt, 0.15f);
    p.collide = share;
    p.stamp = tick;
    camera::set(p);

    if (ok && !car && !aiming && !entering) turnBody(me, fx, fy);
    out = {ok, car, aiming, static_cast<unsigned>(weapon)};
    return out;
}

void setActive(bool on) {
    if (!on) {
        nativeSight(false);
        g_active = false;
        camera::set(camera::Params{});
        skel::hideFor(0);
        look::listen(false);
        writeLog("Ego aus");
        showNotification(lang::tr(lang::EgoOff));
        return;
    }
    if (!checkBuild()) { showNotification("VIewpoint: unsupported game build, see Viewpoint.log"); return; }
    if (!menu::isOpen()) loadSettings();
    if (const char* error = camera::install()) {
        char msg[128];
        std::snprintf(msg, sizeof msg, "Viewpoint: %s", error);
        showNotification(msg);
        writeLog(error);
        return;
    }
    const bool head = skel::installHook();
    g_active = true;
    showNotification(head ? lang::tr(lang::EgoOn) : "VIewpoint: on (head hook failed, see Viewpoint.log)");
}

void scriptMain() {
    loadSettings();
    controls::load();
    bool wasCar = false;
    for (;;) {
        if (controls::poll()) g_toggle = true;
        if (g_toggle) { g_toggle = false; setActive(!g_active); }
        Frame f;
        if (g_active) {
            look::pollPad();
            f = update();
            look::listen(f.ok && f.car && !menu::isOpen());
            if (wasCar && !f.car) writeLog("ausgestiegen");
            wasCar = f.car;
        }
        else if (menu::isOpen()) {
            const Ped me = PLAYER::PLAYER_PED_ID();
            if (me.valid()) f.weapon = static_cast<unsigned>(trackWeapon(me));
        }
        menu::draw({g_active, f.car, heldWeapon(f.weapon)});
        if (g_logReq) {
            g_logReq = false;
            writeLog("Messung");
            if (FILE* lf = [] { char path[MAX_PATH]; modPath(path, ".log"); return std::fopen(path, "a"); }()) {
                std::fprintf(lf, "  Ego %d, Waffe %08X, eigene Kamera %.0f, Sprache %d\n", g_active, heldWeapon(f.weapon),
                             static_cast<double>(wcam.own), lang::current());
                std::fclose(lf);
            }
            showNotification("VIewpoint: diagnostics written to Viewpoint.log");
        }
        WAIT(0);
    }
}

}  // namespace
}  // namespace vp

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    using namespace vp;
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        char path[MAX_PATH];
        modPath(path, ".log");
        if (FILE* f = std::fopen(path, "w")) {
            std::fprintf(f, "VIewpoint v1.1.0\n");
            std::fclose(f);
        }
        look::start();
        keyboardHandlerRegister(onKey);
        scriptRegister(module, scriptMain);
    } else if (reason == DLL_PROCESS_DETACH) {
        camera::remove();
        skel::removeHook();
        look::stop();
        keyboardHandlerUnregister(onKey);
        scriptUnregister(module);
    }
    return TRUE;
}
