// Das Spiel kopiert einmal pro Bild den Rahmen der Kamera und baut daraus den Viewport
// (+0x4A24896: call +0x874E80; rcx Viewport, rdx Kopie: Matrix rechts/vorne/oben/Ort,
// +0x50 Sichtfeld, +0x54 Nahschnitt). Nur diese Kopie wird geaendert: kein Zeitversatz,
// keine Hardware-Haltepunkte, die Spielkamera bleibt fuer Animationen und Steuerung.
//
// Portiert aus vilaherba-design/gta6-vr (GPL-3.0): vivr/src/viewport.rs (Aufrufstelle, Seite
// mit Sprungcode CODE, Patch; global_cam fuer Haare) - Fundstelle urspruenglich aus larp (GPL-3).
// Cockpit-Blick = Fahrzeugkurs statt Verfolgerkamera: vivr/src/car.rs.
#include "camera.h"
#include "look.h"
#include "skeleton.h"

namespace vp::camera {
namespace {

constexpr std::uintptr_t kCallSite = 0x4A24896, kGlobalPos = 0xA02CF40 + 0x30;
constexpr size_t kPage = 0x1000, kFnSlot = 0x80, kOrigSlot = 0x88, kMarkAt = 0x90;
constexpr std::uint64_t kMark = 0x3157454956504456ull;   // "VDPVIEW1"
const std::uint8_t kCode[0x50] = {
    0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x48, 0x83, 0xEC, 0x68, 0x0F, 0x11, 0x44, 0x24, 0x20, 0x0F,
    0x11, 0x4C, 0x24, 0x30, 0x0F, 0x11, 0x54, 0x24, 0x40, 0x0F, 0x11, 0x5C, 0x24, 0x50, 0x48, 0x8B,
    0x05, 0x5B, 0x00, 0x00, 0x00, 0x48, 0x85, 0xC0, 0x74, 0x02, 0xFF, 0xD0, 0x0F, 0x10, 0x44, 0x24,
    0x20, 0x0F, 0x10, 0x4C, 0x24, 0x30, 0x0F, 0x10, 0x54, 0x24, 0x40, 0x0F, 0x10, 0x5C, 0x24, 0x50,
    0x48, 0x83, 0xC4, 0x68, 0x41, 0x59, 0x41, 0x58, 0x5A, 0x59, 0xFF, 0x25, 0x38, 0x00, 0x00, 0x00};

std::uintptr_t g_page = 0;
Shared<Params> g_params;
Shared<Status> g_status;
volatile LONG g_busy = 0;

// Zustand zwischen zwei Bildern (nur im Haken benutzt)
struct State {
    bool live = false;
    double t = 0;
    V3 sightLocal;
    float sightFov = 0, sightNear = 0;
    float aimPhase = 0, engage = 0, carK = 0, aimK = 0;
    V3 head, lastMat, vel, lastEye, lastOrig;
    float lookYaw = 0, lookPitch = 0, idle = 10;
} s;
Status st;

// Verschiebung auch auf die globale Kamera legen (Haare/Kleidung werden von dort gezeichnet)
bool g_globalSet = false;
V3 g_globalWrote, g_globalDelta;
void moveGlobal(const V3* delta) {
    std::uint8_t raw[16];
    if (!readMem(g_base + kGlobalPos, raw, sizeof raw)) return;
    V3 g = unpack(raw);
    bool changed = false;
    if (g_globalSet) {
        if (len(g - g_globalWrote) < 0.002f) { g = g - g_globalDelta; changed = true; }  // Spiel hat nicht neu geschrieben
        g_globalSet = false;
    }
    if (delta && finite(g) && len(*delta) < 15) {
        g = g + *delta;
        g_globalDelta = *delta;
        g_globalSet = true;
        changed = true;
    }
    if (changed && finite(g)) {
        pack(g, raw);
        writeMem(g_base + kGlobalPos, raw, sizeof raw);
        g_globalWrote = unpack(raw);
    }
}

bool basisOk(const Basis& b) {
    return std::fabs(dot(b.r, b.r) - 1) < 0.05f && std::fabs(dot(b.f, b.f) - 1) < 0.05f &&
           std::fabs(dot(b.r, b.f)) < 0.05f && std::fabs(dot(b.f, b.u)) < 0.05f;
}

void drop() {
    if (g_globalSet) moveGlobal(nullptr);
    s = State{};
}

void onViewport(std::uintptr_t frame) {
    st.calls++;
    const Params p = g_params.get();
    const bool held = p.buttons && look::aimHeld();
    if (!p.apply || (p.vanillaAim && held)) { st.off++; drop(); return; }
    if (GetTickCount() - p.stamp > 300) { st.stale++; drop(); return; }   // Script steht: Menue, Laden

    float m[24];
    std::memcpy(m, reinterpret_cast<const void*>(frame), sizeof m);
    const Basis game{{m[0], m[1], m[2]}, {m[4], m[5], m[6]}, {m[8], m[9], m[10]}};
    if (!basisOk(game)) { st.badBasis++; drop(); return; }

    const double now = nowSec();
    const float dt = s.live ? clampf(static_cast<float>(now - s.t), 0.0001f, 0.1f) : 0.016f;
    s.t = now;

    // Kopf und Koerper: Weltmatrix genau jetzt, Kopfknochen aus der letzten Pose
    const skel::Head h = skel::head();
    skel::Matrix body;
    const bool haveMat = now - h.t < 0.5 && skel::readMatrix(h.matrix, body);
    s.carK += ((p.car ? 1.0f : 0.0f) - s.carK) * (s.live ? ease(dt, 0.15f) : 1.0f);
    V3 head;
    if (haveMat) {
        const float tau = p.smooth + (0.35f - p.smooth) * s.carK;   // im Auto ruhiger Sitzpunkt
        if (!s.live || len(h.local - s.head) > 0.5f) s.head = h.local;
        else s.head = lerp(s.head, h.local, ease(dt, tau));
        head = body.pos + body.b.r * s.head.x + body.b.f * s.head.y + body.b.u * s.head.z;
        V3 v = s.live ? (body.pos - s.lastMat) * (1.0f / dt) : V3{};
        if (len(v) > 120) v = {};
        s.vel = lerp(s.vel, v, ease(dt, 0.1f));
        s.lastMat = body.pos;
    } else {
        head = p.fallbackHead;
        s.vel = {};
        st.noMatrix++;
    }
    // Die Kopie traegt den Ort wie alle Matrizen des Spiels gepackt (Sektor*32 + Rest, Sektoren im 4. Wert).
    // Zur Sicherheit beide Lesarten pruefen: die, die beim Kopf liegt, gilt und wird auch so zurueckgeschrieben.
    const V3 asPlain{m[12], m[13], m[14]};
    const V3 asPacked = unpack(reinterpret_cast<const std::uint8_t*>(&m[12]));
    const float dPlain = finite(asPlain) ? len(head - asPlain) : 1e9f, dPacked = finite(asPacked) ? len(head - asPacked) : 1e9f;
    const bool packed = dPacked < dPlain;
    V3 orig = packed ? asPacked : asPlain;
    if (!finite(head) || !(std::min(dPlain, dPacked) <= 30)) {
        st.tooFar++; st.farPlain = dPlain; st.farPacked = dPacked;
        drop();
        return;
    }
    (packed ? st.packed : st.plain)++;
    if (!p.sight && s.live && len(orig - s.lastEye) < 0.005f) { orig = s.lastOrig; st.reused++; }  // Kopie enthaelt noch unseren Ort

    if (p.buttons) { st.original=orig; st.forward=game.f; st.sampleTime=GetTickCount(); }

    // Blickrichtung
    const Angles ga = anglesOf(game);
    Angles view = ga;
    Basis vehicle = game;
    s.aimK += ((p.carAim ? 1.0f : 0.0f) - s.aimK) * ease(dt, 0.1f);
    long dx = 0, dy = 0;
    look::takeMouse(dx, dy);
    float px = 0, py = 0;
    look::pad(px, py);
    if (haveMat) {
        const Angles b = anglesOf(body.b);
        vehicle = basisOf({b.yaw, b.pitch * p.tilt, b.roll * p.tilt});
    }
    if (p.car && haveMat) {
        const bool input = dx || dy || px != 0 || py != 0;
        if (px != 0 || py != 0) st.pad++;
        s.idle = input ? 0 : s.idle + dt;
        s.lookYaw = wrapAngle(s.lookYaw - dx * 0.0022f * p.mouseSens - px * 2.6f * dt);
        s.lookPitch = clampf(s.lookPitch - dy * 0.0018f * p.mouseSens + py * 1.8f * dt, -1.1f, 0.9f);
        s.lookYaw = clampf(s.lookYaw, -2.8f, 2.8f);
        if (s.idle > p.recenter) {
            const float k = ease(dt, 0.3f);
            s.lookYaw -= s.lookYaw * k;
            s.lookPitch -= s.lookPitch * k;
        }
        st.maxLook = std::max(st.maxLook, std::fabs(s.lookYaw));
    } else {
        s.lookYaw = s.lookPitch = 0;
        s.idle = 10;
    }
    const float cockpit = haveMat ? s.carK * (1.0f - s.aimK) : 0;
    bool turned = false;
    if (cockpit > 0.001f) {
        const Angles b = anglesOf(vehicle);
        const Angles want{b.yaw + s.lookYaw, clampf(b.pitch + s.lookPitch, -1.4f, 1.4f), b.roll * std::cos(s.lookYaw)};
        view = {wrapAngle(ga.yaw + wrapAngle(want.yaw - ga.yaw) * cockpit), ga.pitch + (want.pitch - ga.pitch) * cockpit,
                ga.roll + wrapAngle(want.roll - ga.roll) * cockpit};
        turned = true;
    }
    Basis look = turned ? basisOf(view) : game;

    // Augpunkt zu Fuss: in Blickrichtung vor dem Kopf
    const V3 up{0, 0, 1};
    V3 flat = norm(V3{look.f.x, look.f.y, 0});
    const V3 right{flat.y, -flat.x, 0};
    const float down = clampf(-look.f.z / 0.8f, 0, 1);
    V3 dir = flat;
    if (p.hideHead && !held) dir = norm(V3{look.f.x, look.f.y, look.f.z * 0.7f});
    const float speed = len(s.vel);
    V3 foot = head + dir * (p.fwd + p.lookDown * down) + right * p.side + up * (p.up + 0.03f * down);
    if (haveMat) foot = foot + norm(V3{body.b.f.x, body.b.f.y, 0}) * (p.runFwd * clampf((speed - 2) / 3, 0, 1));
    foot = head + (foot - head) * p.collide;
    // Augpunkt im Fahrzeug: fest in den Fahrzeugachsen
    const V3 seat = head + vehicle.r * p.side + vehicle.f * p.fwd + vehicle.u * p.up + s.vel * (p.syncMs * 0.001f);
    V3 eye = lerp(foot, seat, s.carK);

    // Cache the last native eye relative to the head, never the chase camera.
    // On release the cached eye follows the player until the blend reaches zero.
    const float unit = m[20] > 0 && m[20] < 3.2f ? 0.0174533f : 1.0f;
    const bool ready = p.sight && p.nativeReady && len(orig-head) < .85f;
    if (ready) {
        const V3 d = orig-head;
        s.sightLocal = {dot(d,game.r),dot(d,game.f),dot(d,game.u)};
        s.sightFov = clampf(m[20]/unit,1,179);
        s.sightNear = m[21];
    }
    const float step = p.blendMs > 0 ? dt*1000.f/p.blendMs : 1.f;
    s.aimPhase = p.sight ? clampf(s.aimPhase + (ready ? step : -step),0,1) : 0;
    const float k = s.aimPhase*s.aimPhase*(3-2*s.aimPhase);
    if (k > 0) {
        const V3 d = s.sightLocal + p.aimOffset;
        eye = lerp(eye,head + game.r*d.x + game.f*d.y + game.u*d.z,k);
    }
    if (p.resumeFoot || (p.sight && held)) s.engage = 1;
    s.engage += (1.0f - s.engage) * ease(dt, 0.08f);
    if (s.engage < 0.99f) eye = lerp(orig, eye, s.engage);
    if (p.buttons && p.converge && (held || p.aiming)) {
        const V3 target = orig + game.f * p.zero - eye;
        // A hit behind the new eye must never flip the camera.
        if (dot(target,game.f) > 0.20f && dot(norm(target),game.f) > 0.80f) {
            look.f = norm(target);
            look.r = norm(game.r - look.f * dot(game.r,look.f));
            look.u = cross(look.r, look.f);
            turned = true;
        }
    }
    if (!finite(eye) || !basisOk(look)) { drop(); return; }

    // Wert-Kontrolle: Sprung = Bewegung des Auges, die die Figur nicht erklaert
    if (s.live && s.engage > 0.99f) {
        const float jump = len(eye - s.lastEye - s.vel * dt);
        float& mx = p.car ? st.maxCar : st.maxFoot;
        mx = std::max(mx, jump);
        if (jump > 0.25f) (p.car ? st.jumpsCar : st.jumpsFoot)++;
    }

    if (packed) pack(eye, reinterpret_cast<std::uint8_t*>(&m[12]));
    else { m[12] = eye.x; m[13] = eye.y; m[14] = eye.z; }
    if (turned) {
        const V3 rows[3] = {look.r, look.f, look.u};
        for (int i = 0; i < 3; i++) { m[i * 4] = rows[i].x; m[i * 4 + 1] = rows[i].y; m[i * 4 + 2] = rows[i].z; }
    }
    const float targetFov = p.zoom > 0 ? p.zoom : s.sightFov;
    const float fov = k > 0 ? p.fov + (targetFov-p.fov)*k : p.fov;
    m[20] = fov * unit;
    const float nearClip = (held || p.aiming) ? std::max(p.nearClip, p.aimNear) : p.nearClip;   // Kopf wegschneiden
    m[21] = k > 0 && s.sightNear > 0 ? nearClip + (s.sightNear-nearClip)*k : nearClip;
    std::memcpy(reinterpret_cast<void*>(frame), m, sizeof m);

    const V3 delta = eye - orig;
    moveGlobal(p.hair ? &delta : nullptr);
    s.lastEye = eye;
    s.lastOrig = orig;
    s.live = true;
    st.applied++;
    st.speed = speed;
    st.fov = fov;
    st.lookYaw = s.lookYaw;
}

void __stdcall callback(std::uintptr_t, std::uintptr_t frame) {
    if (!frame || InterlockedExchange(&g_busy, 1)) return;
    onViewport(frame);
    g_status.set(st);
    InterlockedExchange(&g_busy, 0);
}

// Freie Seite in Reichweite eines rel32-Aufrufs
std::uintptr_t allocNear(std::uintptr_t site) {
    const std::uintptr_t gran = 0x10000, start = site & ~(gran - 1);
    for (std::uintptr_t k = 1; k < 0x7000; k++)
        for (std::uintptr_t want : {start - k * gran, start + k * gran}) {
            void* got = VirtualAlloc(reinterpret_cast<void*>(want), kPage, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
            if (!got) continue;
            const long long d = static_cast<long long>(reinterpret_cast<std::uintptr_t>(got)) - static_cast<long long>(site + 5);
            if (d > INT32_MIN + 0x1000ll && d < INT32_MAX - 0x1000ll) return reinterpret_cast<std::uintptr_t>(got);
            VirtualFree(got, 0, MEM_RELEASE);
        }
    return 0;
}

void setSlot(std::uintptr_t a, std::uintptr_t v) {
    InterlockedExchange64(reinterpret_cast<volatile LONG64*>(a), static_cast<LONG64>(v));
}

}  // namespace

const char* install() {
    st.hooked = false;
    if (g_page) { st.hooked = true; return nullptr; }
    const std::uintptr_t site = g_base + kCallSite;
    std::uint8_t op = 0;
    std::int32_t rel = 0;
    if (!g_base || !readMem(site, &op, 1) || op != 0xE8 || !readMem(site + 1, &rel, 4)) return "camera hook point not found";
    const std::uintptr_t dest = site + 5 + static_cast<std::intptr_t>(rel);
    const std::uintptr_t fn = reinterpret_cast<std::uintptr_t>(&callback);
    if (rd<std::uint64_t>(dest + kMarkAt) == kMark) {   // Seite einer frueher geladenen Kopie
        setSlot(dest + kFnSlot, fn);
        g_page = dest;
        st.hooked = true;
        return nullptr;
    }
    if (((site + 1) & 63) > 60) return "camera hook alignment";
    const std::uintptr_t page = allocNear(site);
    if (!page) return "no free memory page";
    std::memcpy(reinterpret_cast<void*>(page), kCode, sizeof kCode);
    setSlot(page + kOrigSlot, dest);        // eine bereits vorhandene Umleitung (Vodka-FOV) laeuft weiter
    setSlot(page + kFnSlot, fn);
    std::memcpy(reinterpret_cast<void*>(page + kMarkAt), &kMark, 8);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(page), kPage);
    DWORD old = 0;
    if (!VirtualProtect(reinterpret_cast<void*>(site), 5, PAGE_EXECUTE_READWRITE, &old)) return "game code not writable";
    std::int32_t value = static_cast<std::int32_t>(static_cast<long long>(page) - static_cast<long long>(site + 5));
    // xchg ist immer atomar (lock): ein laufender Thread sieht den alten oder den neuen Aufruf
#ifdef _MSC_VER
    InterlockedExchange(reinterpret_cast<volatile LONG*>(site + 1), value);
#else
    __asm__ __volatile__("xchgl %0, (%1)" : "+r"(value) : "r"(site + 1) : "memory");
#endif
    VirtualProtect(reinterpret_cast<void*>(site), 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(site), 5);
    g_page = page;
    st.hooked = true;
    return nullptr;
}

void remove() {
    if (!g_page) return;
    g_params.set(Params{});
    setSlot(g_page + kFnSlot, 0);   // Sprungcode bleibt und reicht nur noch durch
    for (int i = 0; i < 100 && g_busy; i++) Sleep(1);
    if (g_globalSet) moveGlobal(nullptr);
    g_page = 0;
}

void set(const Params& p) { g_params.set(p); }
Status status() { Status x = g_status.get(); x.hooked = g_page != 0; return x; }

void describe(FILE* f) {
    const Status x = status();
    std::fprintf(f, "  Wert-Kontrolle: Haken %s, Viewport-Aufrufe %ld, angewendet %ld, unser Ort wiedergesehen %ld, ohne Matrix %ld; "
                    "Spruenge >0.25 m zu Fuss %ld (max %.2f), im Auto %ld (max %.2f)\n",
                 x.hooked ? "ja" : "nein", x.calls, x.applied, x.reused, x.noMatrix, x.jumpsFoot, x.maxFoot, x.jumpsCar, x.maxCar);
    std::fprintf(f, "  Bild: gepackt %ld, direkt %ld; nicht angewendet: aus %ld, Script steht %ld, Matrix ungueltig %ld, zu weit %ld (%.0f / %.0f m)\n",
                 x.packed, x.plain, x.off, x.stale, x.badBasis, x.tooFar, x.farPlain, x.farPacked);
    std::fprintf(f, "  Cockpit: Maus-Ereignisse %ld, Pad-Bilder %ld, groesster Blickwinkel %.2f rad, Tempo zuletzt %.1f m/s\n",
                 look::mouseEvents(), x.pad, x.maxLook, x.speed);
}

}  // namespace vp::camera
