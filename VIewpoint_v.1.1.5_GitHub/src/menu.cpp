#include "updates.h"
#include "controls.h"
#include "menu.h"
#include <string_view>
#include "lang.h"
#include "settings.h"
#include "main.h"

namespace vp::menu {
namespace {
using lang::Id;
using lang::tr;

enum Kind { SLIDER, TOGGLE, CHOICE, BIND, RESET };
enum Value {
    NONE, KEYVIEW, KEYMENU, PADVIEW, PADMENU, ALIGN_EGO, EFOVON, EFOV, EUP, EFORWARD, ESIDE, EBLEND, OWN, FOV, UP, FWD, SIDE, HEADCUT, ADAPTIVE, AIMMODE, ZOOM, SUP, SSIDE, SDIST, VEHICLEOWN, COCKPIT, VFOV, VUP, VFWD, VSIDE, TILT, MOUSE, RECENTER,
    LANGUAGE, PRESET, FGCOMPAT, UPDATECHECK, SMOOTH, SPEEDFX, TURN
};
struct Item {
    Kind kind;
    Value id;
    Id label, help;
    float step = 0, lo = 0, hi = 0;
    const char* unit = "";
    float scale = 1;
};
constexpr int kMaxRows = 10, kPageCount = 5;
struct Page { Item items[kMaxRows]; int n = 0; void add(Item i) { if (n < kMaxRows) items[n++] = i; } };

volatile bool g_open = false;
volatile LONG g_tabs = 0, g_rows = 0, g_steps = 0, g_enter = 0, g_close = 0;
int g_page = 0, g_row = 0;   // Zeile 0 = Seitenleiste
unsigned g_weapon = 0;

bool ownCam() { return g_weapon && wcam.own > 0.5f; }

float* value(Value id) {
    static float language = 0;
    switch (id) {
        case OWN: return &wcam.own;
        case FOV: return ownCam() ? &wcam.fov : &cfg.fov;
        case UP: return ownCam() ? &wcam.up : &cfg.up;
        case FWD: return ownCam() ? &wcam.fwd : &cfg.fwd;
        case SIDE: return ownCam() ? &wcam.side : &cfg.side;
        case HEADCUT: return ownCam() ? &wcam.aimNear : &cfg.aimNear;
        case ADAPTIVE: return &cfg.adaptiveClip;
        case ALIGN_EGO: return &cfg.egoAlign;
        case EFOVON: return &cfg.nativeFovOn;
        case EFOV: return &cfg.nativeFov;
        case EUP: return &cfg.nativeUp;
        case EFORWARD: return &cfg.nativeForward;
        case ESIDE: return &cfg.nativeSide;
        case EBLEND: return &cfg.nativeBlendMs;
        case AIMMODE: return &cfg.aimMode;
        case ZOOM: return &cfg.sightFov;
        case SUP: return &sight.height;
        case SSIDE: return &sight.side;
        case SDIST: return &sight.dist;
        case VEHICLEOWN: return &vehicle.own;
        case COCKPIT: return &vehicleSettings().cockpit;
        case VFOV: return &vehicleSettings().vFov;
        case VUP: return &vehicleSettings().vUp;
        case VFWD: return &vehicleSettings().vFwd;
        case VSIDE: return &vehicleSettings().vSide;
        case TILT: return &vehicleSettings().tilt;
        case MOUSE: return &vehicleSettings().mouseSens;
        case RECENTER: return &vehicleSettings().recenter;
        case LANGUAGE: language = static_cast<float>(lang::current()); return &language;
        case PRESET: return &cfg.preset;
        case UPDATECHECK: return &cfg.checkUpdates;
        case FGCOMPAT: return &cfg.fgMode;
        case SMOOTH: return &cfg.smooth;
        case SPEEDFX: return &cfg.speedFov;
        case TURN: return &cfg.turn;
        default: return nullptr;
    }
}
float standard(Value id) {
    const Cfg d;
    const Sight s;
    if (ownCam()) {
        const WeaponCam w = standardWeaponCam(g_weapon);
        if (id == FOV) return w.fov;
        if (id == UP) return w.up;
        if (id == FWD) return w.fwd;
        if (id == SIDE) return w.side;
        if (id == HEADCUT) return w.aimNear;
    }
    switch (id) {
        case FOV: return d.fov;
        case UP: return d.up;
        case FWD: return d.fwd;
        case SIDE: return d.side;
        case HEADCUT: return d.aimNear;
        case ADAPTIVE: return d.adaptiveClip;
        case ALIGN_EGO: return d.egoAlign;
        case EFOVON: return d.nativeFovOn;
        case EFOV: return d.nativeFov;
        case EUP: return d.nativeUp;
        case EFORWARD: return d.nativeForward;
        case ESIDE: return d.nativeSide;
        case EBLEND: return d.nativeBlendMs;
        case AIMMODE: return d.aimMode;
        case ZOOM: return d.sightFov;
        case SUP: return s.height;
        case SSIDE: return s.side;
        case SDIST: return s.dist;
        case COCKPIT: return d.cockpit;
        case VFOV: return d.vFov;
        case VUP: return d.vUp;
        case VFWD: return d.vFwd;
        case VSIDE: return d.vSide;
        case TILT: return d.tilt;
        case MOUSE: return d.mouseSens;
        case RECENTER: return d.recenter;
        case PRESET: return d.preset;
        case UPDATECHECK: return d.checkUpdates;
        case FGCOMPAT: return d.fgMode;
        case SMOOTH: return d.smooth;
        case SPEEDFX: return d.speedFov;
        case TURN: return d.turn;
        default: return 0;
    }
}

// Seiten werden je Bild aufgebaut, damit nur passende Zeilen erscheinen
Page build(int n) {
    Page p;
    const Item reset{RESET, NONE, lang::Reset, lang::ResetHelp};
    if (n == 0) {
        p.add({TOGGLE, OWN, lang::OwnCam, lang::OwnCamHelp});
        p.add({SLIDER, FOV, lang::Fov, lang::FovHelp, 2, 45, 105, "°"});
        p.add({SLIDER, UP, lang::Height, lang::HeightHelp, .01f, -.2f, .4f, " cm", 100});
        p.add({SLIDER, FWD, lang::Forward, lang::ForwardHelp, .01f, -.1f, .45f, " cm", 100});
        p.add({SLIDER, SIDE, lang::Side, lang::SideHelp, .01f, -.3f, .3f, " cm", 100});
        if (cfg.aimMode > 0.5f && cfg.aimMode < 1.5f)
            p.add({SLIDER, HEADCUT, lang::HeadCut, lang::HeadCutHelp, .01f, .06f, .45f, " cm", 100});
        p.add({TOGGLE, ADAPTIVE, lang::Adaptive, lang::AdaptiveHelp});
    } else if (n == 1) {
        p.add({CHOICE, AIMMODE, lang::AimMode, lang::AimModeHelp, 1, 0, 2});
        if (cfg.aimMode > .5f && cfg.aimMode < 1.5f) {
            p.add({TOGGLE, ALIGN_EGO, lang::AlignEgo, lang::AlignHelp});
        } else if (cfg.aimMode > 1.5f) {
            p.add({TOGGLE, EFOVON, lang::CustomZoom, lang::CustomZoomHelp});
            if (cfg.nativeFovOn > .5f)
                p.add({SLIDER, EFOV, lang::Fov, lang::FovHelp, 1, 25, 105, "°"});
            p.add({SLIDER, EUP, lang::Height, lang::AimDelta, .005f, -.15f, .15f, " cm", 100});
            p.add({SLIDER, EFORWARD, lang::Forward, lang::AimDelta, .005f, -.10f, .25f, " cm", 100});
            p.add({SLIDER, ESIDE, lang::Side, lang::AimDelta, .005f, -.15f, .15f, " cm", 100});
            p.add({SLIDER, EBLEND, lang::Blend, lang::BlendHelp, 10, 0, 500, " ms"});
        }
    } else if (n == 2) {
        p.add({TOGGLE, VEHICLEOWN, lang::VehicleOwn, lang::VehicleOwnHelp});
        p.add({TOGGLE, COCKPIT, lang::Cockpit, lang::CockpitHelp});
        p.add({SLIDER, VFOV, lang::CarFov, lang::FovHelp, 2, 45, 105, "°"});
        p.add({SLIDER, VUP, lang::SeatUp, lang::SeatHelp, .01f, -.3f, .4f, " cm", 100});
        p.add({SLIDER, VFWD, lang::SeatFwd, lang::SeatHelp, .01f, -.3f, .45f, " cm", 100});
        p.add({SLIDER, VSIDE, lang::SeatSide, lang::SeatHelp, .01f, -.3f, .3f, " cm", 100});
        p.add({SLIDER, TILT, lang::Tilt, lang::TiltHelp, .1f, 0, 1, " %", 100});
        p.add({SLIDER, MOUSE, lang::Mouse, lang::MouseHelp, .1f, .2f, 3, " %", 100});
        p.add({SLIDER, RECENTER, lang::Recenter, lang::RecenterHelp, .2f, .2f, 6, " s"});
    } else if (n == 3) {
        p.add({CHOICE, LANGUAGE, lang::Language, lang::LanguageHelp, 1, 0, lang::kLangs - 1});
        p.add({CHOICE, PRESET, lang::Profile, lang::ProfileHelp, 1, 0, 2});
        p.add({SLIDER, SMOOTH, lang::Smooth, lang::SmoothHelp, .01f, 0, .3f, " ms", 1000});
        p.add({SLIDER, SPEEDFX, lang::SpeedFx, lang::SpeedFxHelp, 1, 0, 10, "°"});
        p.add({TOGGLE, TURN, lang::Turn, lang::TurnHelp});
        p.add({CHOICE, FGCOMPAT, lang::FgMode, lang::FgHelp, 1, 0, 2});
        p.add({TOGGLE, UPDATECHECK, lang::UpdateCheck, lang::UpdateHelp});
    } else {
        p.add({BIND,KEYVIEW,lang::KeyView,lang::BindHelp});
        p.add({BIND,KEYMENU,lang::KeyMenu,lang::BindHelp});
        p.add({BIND,PADVIEW,lang::PadView,lang::BindHelp});
        p.add({BIND,PADMENU,lang::PadMenu,lang::BindHelp});
    }
    if (n==2 && ownVehicle()) p.add({RESET,NONE,lang::Reset,lang::VehicleReset});
    else p.add(reset);
    return p;
}

// ---------------- Zeichnen ----------------
// Flach und kantig wie die Menues des Spiels: schwarze Flaeche, weisser Auswahlbalken, ein Akzent aus dem Logo.
constexpr uint32_t kHeader = 0x000000FA, kPanel = 0x0A0A0CE6, kWhite = 0xF4F4F4FF, kBlack = 0x0B0B0DFF;
constexpr uint32_t kGrey = 0x9A9AA0FF, kFaint = 0xFFFFFF1C, kAccent = 0xFF2E88FF;
constexpr float kAspect = 16.0f / 9.0f;

float g_alpha = 1;
uint32_t fade(uint32_t c) { return (c & 0xFFFFFF00u) | static_cast<uint32_t>((c & 0xFF) * clampf(g_alpha, 0, 1)); }
void rect(float x, float y, float w, float h, uint32_t c) { drawRect(x, y, w, h, fade(c)); }

float textWidth(const char* t, float size) {
    typedef float (*Fn)(const char*, float);
    static Fn fn = dynProc<Fn>(GetModuleHandleW(L"ViceHook.dll"), "getTextWidth");
    return fn ? fn(t, size) : size * 0.3f * static_cast<float>(std::strlen(t));
}
// Text, der bei Bedarf kleiner wird, damit lange Sprachen passen
void text(const char* t, float x, float y, float size, uint32_t c, int align, float maxW) {
    const float w = textWidth(t, size);
    if (w > maxW && w > 0) { const float k = maxW / w; y += size * (1 - k) * 0.5f; size *= k; }
    drawText(t, x, y, size, fade(c), align);
}

void blockKeys() {
    typedef void (*Fn)(int);
    static Fn fn = dynProc<Fn>(GetModuleHandleW(L"ViceHook.dll"), "blockGameKey");
    if (!fn) return;
    for (int vk : {VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_BACK, VK_RETURN, VK_PRIOR, VK_NEXT}) fn(vk);
}

void logo(float x, float y, float h) {
    typedef int (*CreateFn)(const char*);
    typedef void (*DrawFn)(int, float, float, float, float, float);
    static int tex = -2;
    static DrawFn drawFn = nullptr;
    if (tex == -2) {
        const HMODULE vh = GetModuleHandleW(L"ViceHook.dll");
        CreateFn create = dynProc<CreateFn>(vh, "createTexture");
        drawFn = dynProc<DrawFn>(vh, "drawImage");
        tex = -1;
        if (create && drawFn) {
            char path[MAX_PATH];
            modPath(path, ".png");
            tex = create(path);
        }
    }
    if (tex >= 0 && drawFn) drawFn(tex, x, y, h / 0.2364f / kAspect, h, g_alpha);
    else drawText("VIEWPOINT", x, y + h * 0.1f, h * 0.8f, fade(kWhite), 0);
}

// Namen bekannter Waffen (Hash = joaat des Namens); unbekannte heissen "diese Waffe"
const char* weaponName(unsigned hash) {
    static const char* const names[][2] = {
        {"weapon_pistol", "Pistol"}, {"weapon_combatpistol", "Combat Pistol"}, {"weapon_appistol", "AP Pistol"},
        {"weapon_pistol50", "Pistol .50"}, {"weapon_heavypistol", "Heavy Pistol"}, {"weapon_revolver", "Revolver"},
        {"weapon_microsmg", "Micro SMG"}, {"weapon_smg", "SMG"}, {"weapon_assaultsmg", "Assault SMG"},
        {"weapon_assaultrifle", "Assault Rifle"}, {"weapon_carbinerifle", "Carbine Rifle"}, {"weapon_advancedrifle", "Advanced Rifle"},
        {"weapon_pumpshotgun", "Pump Shotgun"}, {"weapon_sawnoffshotgun", "Sawed-Off"}, {"weapon_assaultshotgun", "Assault Shotgun"},
        {"weapon_sniperrifle", "Sniper Rifle"}, {"weapon_heavysniper", "Heavy Sniper"}, {"weapon_mg", "MG"},
        {"weapon_combatmg", "Combat MG"}, {"weapon_rpg", "RPG"}, {"weapon_knife", "Knife"}, {"weapon_bat", "Bat"}};
    for (const auto& n : names) {
        std::uint32_t h = 0;
        for (const char* c = n[0]; *c; c++) { h += static_cast<unsigned char>(*c); h += h << 10; h ^= h >> 6; }
        h += h << 3; h ^= h >> 11; h += h << 15;
        if (h == hash) return n[1];
    }
    return tr(lang::CurrentWeapon);
}

// Optional ViceHook vehicle catalogue. A missing or unfamiliar field only
// affects the label. The profile always uses the VM's full model key.
using TextView=std::string_view;
TextView catalogField(TextView obj, TextView field) {
    const auto at=obj.find(field);
    if (at==TextView::npos) return {};
    auto p=obj.find_first_not_of(" \r\n\t",at+field.size());
    if(p==TextView::npos || obj[p]!=':') return {};
    p=obj.find_first_not_of(" \r\n\t",p+1);
    if(p==TextView::npos || obj[p]!='"') return {};
    const auto end=obj.find('"',p+1);
    if(end==TextView::npos) return {};
    const auto s=obj.substr(p+1,end-p-1);
    return s.find('\\')==TextView::npos ? s : TextView{};
}
bool lookupModel(TextView json,ModelKey model,char (&name)[96]) {
    char key[24];
    std::snprintf(key,sizeof key,"%016llx",static_cast<unsigned long long>(model));
    const auto at=json.find(key);
    if (at==TextView::npos) return false;
    const auto start=json.rfind('{',at), end=json.find('}',at);
    if (start==TextView::npos || end==TextView::npos) return false;
    const auto entry=json.substr(start,end-start+1);
    if(catalogField(entry,"\"key\"")!=key) return false;
    auto label=catalogField(entry,"\"name\"");
    if (label.empty()) label=catalogField(entry,"\"id\"");
    if(label.empty() || label.size()>=sizeof name) return false;
    std::memcpy(name,label.data(),label.size());name[label.size()]=0;
    return true;
}
const char* modelLabel(ModelKey model) {
    using Catalog=int(*)(const char*,char*,int);
    static auto get=dynProc<Catalog>(GetModuleHandleW(L"ViceHook.dll"),"catalogGet");
    static ModelKey last=0;
    static char name[96]{};
    static int tries=0;
    static DWORD stamp=0;
    if(last!=model) {
        last=model;
        tries=0;
        std::snprintf(name,sizeof name,"#%016llX",static_cast<unsigned long long>(model));
    }
    const DWORD now=GetTickCount();
    if (get && tries<8 && (!tries || now-stamp>=1000)) {
        stamp=now; ++tries;
        const int n=get("vehicle",nullptr,0);
        if(n>0 && n<=4194304) {
            char* data=static_cast<char*>(HeapAlloc(GetProcessHeap(),0,n+1));
            if(data) {
                const int size=get("vehicle",data,n+1);
                if(size>0 && size<=n) {
                    lookupModel(TextView(data,size),model,name);
                    tries=8;
                }
                HeapFree(GetProcessHeap(),0,data);
            }
        } else if(n!=0) tries=8;
    }
    return name;
}

void change(const Page& page, const Item& it, int steps, bool enter) {
    if (it.kind == BIND) {
        if (enter) controls::capture(it.id-KEYVIEW);
        return;
    }
    if (it.kind == RESET) {
        if (!enter) return;
        if (g_page==2 && ownVehicle()) {
            vehicle.values=cfg;
            vehicle.dirty=true;
            showNotification(tr(lang::Restored));
            return;
        }
        if (g_page == 4) { controls::reset(); showNotification(tr(lang::Restored)); return; }
        if (g_page == 1 && cfg.aimMode > 1.5f) cfg.nativeFov = Cfg{}.nativeFov;
        for (int i = 0; i < page.n; i++) {
            const Value id = page.items[i].id;
            if (id == NONE || id == OWN || id == VEHICLEOWN || id == LANGUAGE || id == UPDATECHECK) continue;
            if (id == PRESET) applyPreset(0);
            else if (float* v = value(id)) *v = standard(id);
        }
        showNotification(tr(lang::Restored));
        return;
    }
    if (enter && it.kind != SLIDER) steps = 1;
    float* v = value(it.id);
    if (!steps || !v) return;
    if (it.id==VEHICLEOWN) { toggleVehicleProfile(); return; }
    if (it.id>=COCKPIT && it.id<=RECENTER && ownVehicle()) vehicle.dirty=true;
    if (it.id == OWN) {
        if (!g_weapon) return;
        *v = *v > 0.5f ? 0.0f : 1.0f;
        if (*v > 0.5f) startWeaponCam();
    } else if (it.kind == TOGGLE) *v = *v > 0.5f ? 0.0f : 1.0f;
    else if (it.kind == CHOICE) {
        const int n = static_cast<int>(it.hi) + 1;
        const int next = ((static_cast<int>(*v + 0.5f) + steps) % n + n) % n;
        if (it.id == PRESET) applyPreset(next);
        else if (it.id == LANGUAGE) cfg.lang = static_cast<float>(next);
        else *v = static_cast<float>(next);
    } else *v = clampf(std::round((*v + steps * it.step) / it.step) * it.step, it.lo, it.hi);
}

const char* choiceName(Value id, int n) {
    static const Id aim[] = {lang::AimGame, lang::AimEgo, lang::AimSight};
    static const Id preset[] = {lang::Standard, lang::Realistic, lang::Cinematic};
    if (id == LANGUAGE) return lang::kLangNames[n];
    if (id == FGCOMPAT) return n==0 ? "Auto" : tr(n==1 ? lang::On : lang::Off);
    return tr(id == AIMMODE ? aim[n] : preset[n]);
}

// Animationen: Werte laufen weich auf ihr Ziel zu
struct Anim {
    float open = 0, bar = 0, tab = 0, page = 1, fill[kMaxRows] = {}, height = 0;
    double last = 0;
    int lastPage = -1;
} a;
float towards(float from, float to, float dt, float tau) { return from + (to - from) * (1 - std::exp(-dt / tau)); }

void drawItem(const Item& it, int i, float x, float y, float w, float h, bool sel, float dt) {
    const uint32_t main = sel ? kBlack : kWhite, side = sel ? kBlack : kGrey;
    const float size = 0.0185f, ty = y + h * 0.22f, pad = 0.013f, right = x + w - pad;
    if (it.kind == RESET) {
        text(tr(it.label), x + pad, ty, size, side, 0, w - 2 * pad);
        return;
    }
    const bool locked = (it.id == OWN && !g_weapon) || (it.id==VEHICLEOWN && !vehicle.model);
    text(tr(it.label), x + pad, ty, size, locked ? kGrey : main, 0, w * 0.60f);
    if (it.kind == BIND) {
        text(controls::label(it.id-KEYVIEW),right,ty,size,main,2,w*.34f);
        return;
    }
    const float v = *value(it.id);
    char val[64];
    if (it.kind == SLIDER) {
        const float shown = v * it.scale;
        std::snprintf(val, sizeof val, sel ? "‹  %.0f%s  ›" : "%.0f%s", static_cast<double>(std::fabs(shown) < 0.5f ? 0.0f : shown), it.unit);
        if (it.step * it.scale < 0.99f && it.step * it.scale > 0)
            std::snprintf(val, sizeof val, sel ? "‹  %.1f%s  ›" : "%.1f%s", static_cast<double>(shown), it.unit);
        text(val, right, ty, size, main, 2, w * 0.34f);
        const float k = clampf((v - it.lo) / (it.hi - it.lo), 0, 1);
        a.fill[i] = towards(a.fill[i], k, dt, 0.06f);
        rect(x + pad, y + h - 0.0055f, w - 2 * pad, 0.0022f, sel ? 0x0000002A : kFaint);
        rect(x + pad, y + h - 0.0055f, (w - 2 * pad) * a.fill[i], 0.0022f, sel ? kAccent : 0xFFFFFF70);
        return;
    }
    if (it.kind == TOGGLE) std::snprintf(val, sizeof val, "%s", tr(v > 0.5f && !locked ? lang::On : lang::Off));
    else std::snprintf(val, sizeof val, sel ? "‹  %s  ›" : "%s", choiceName(it.id, static_cast<int>(clampf(v + 0.5f, 0, it.hi))));
    text(val, right, ty, size, locked ? kGrey : main, 2, w * 0.38f);
}

}  // namespace

bool isOpen() { return g_open; }
void toggle() {
    if (g_open) InterlockedExchange(&g_close, 1);
    else g_open = true;
}
void key(DWORD vk, bool firstPress) {
    if (!g_open) return;
    if (vk == VK_UP) InterlockedDecrement(&g_rows);
    if (vk == VK_DOWN) InterlockedIncrement(&g_rows);
    if (vk == VK_LEFT) InterlockedDecrement(&g_steps);
    if (vk == VK_RIGHT) InterlockedIncrement(&g_steps);
    if (vk == VK_PRIOR && firstPress) InterlockedDecrement(&g_tabs);
    if (vk == VK_NEXT && firstPress) InterlockedIncrement(&g_tabs);
    if (vk == VK_RETURN && firstPress) InterlockedExchange(&g_enter, 1);
    if (vk == VK_BACK && firstPress) InterlockedExchange(&g_close, 1);
}

void draw(const Info& info) {
    const double now = nowSec();
    const float dt = a.last > 0 ? clampf(static_cast<float>(now - a.last), 0, 0.1f) : 0.016f;
    a.last = now;
    g_weapon = info.weapon;
    static ModelKey lastModel=0;
    if (lastModel!=vehicle.model && g_page==2 && g_open) {
        // Never apply a held adjustment to a different profile on exit or a seat change.
        g_row=1;
        InterlockedExchange(&g_steps,0);
        InterlockedExchange(&g_enter,0);
    }
    lastModel=vehicle.model;
    if (g_open && InterlockedExchange(&g_close, 0)) {
        g_open = false;
        saveSettings();
        showNotification(tr(lang::Saved));
    }
    a.open = clampf(a.open + (g_open ? dt : -dt) / 0.22f, 0, 1);
    if (a.open <= 0) return;

    Page p = build(g_page);
    if (g_open) {
        blockKeys();
        auto turn = [&](int d) { g_page = ((g_page + d) % kPageCount + kPageCount) % kPageCount; p = build(g_page); };
        const int tabs = static_cast<int>(InterlockedExchange(&g_tabs, 0));
        if (tabs) { turn(tabs); g_row = std::min(g_row, p.n); }
        const int rows = static_cast<int>(InterlockedExchange(&g_rows, 0));
        g_row = ((std::min(g_row, p.n) + rows) % (p.n + 1) + p.n + 1) % (p.n + 1);
        const int steps = static_cast<int>(InterlockedExchange(&g_steps, 0));
        const bool enter = InterlockedExchange(&g_enter, 0) != 0;
        if (g_row == 0 && steps) turn(steps);
        else if (g_row > 0) {
            change(p, p.items[g_row - 1], steps, enter);
            p = build(g_page);   // Zielmodus blendet Zeilen ein und aus
            g_row = std::min(g_row, p.n);
        }
    }

    const float ease = 1 - (1 - a.open) * (1 - a.open) * (1 - a.open);
    g_alpha = ease;
    const float x = 0.035f - 0.06f * (1 - ease), y = 0.085f, w = 0.285f;
    const float headH = 0.092f, tabH = 0.044f, scopeH = (g_page == 0 || g_page == 2) ? 0.034f : 0.0f, rowH = 0.042f, footH = 0.082f;
    if (a.lastPage != g_page) {
        if (a.lastPage >= 0) a.page = 0;
        a.lastPage = g_page;
        for (int i = 0; i < kMaxRows; i++) a.fill[i] = 0;
        a.bar = static_cast<float>(std::max(g_row - 1, 0));
    }
    a.page = clampf(a.page + dt / 0.18f, 0, 1);
    const float bodyH = scopeH + rowH * p.n + 0.008f;
    a.height = a.height > 0 ? towards(a.height, bodyH, dt, 0.05f) : bodyH;

    // Kopf
    rect(x, y, w, headH, kHeader);
    logo(x + 0.014f, y + 0.024f, 0.044f);
    drawText(updates::version, x + w - 0.028f, y + 0.038f, 0.0138f, fade(kGrey), 2);
    rect(x + w - 0.020f, y + 0.040f, 0.006f, 0.011f, info.active ? kAccent : 0x55555AFF);

    // Seiten mit gleitender Markierung
    static const Id tabNames[kPageCount] = {lang::TabCamera, lang::TabAim, lang::TabCar, lang::TabGeneral, lang::Inputs};
    const float ty = y + headH, tw = w / kPageCount;
    rect(x, ty, w, tabH, kHeader);
    a.tab = towards(a.tab, static_cast<float>(g_page), dt, 0.06f);
    for (int i = 0; i < kPageCount; i++)
        text(tr(tabNames[i]), x + tw * (i + 0.5f), ty + 0.010f, 0.0175f, i == g_page ? kWhite : kGrey, 1, tw - 0.008f);
    rect(x, ty + tabH - 0.0015f, w, 0.0015f, kFaint);
    rect(x + tw * a.tab, ty + tabH - 0.004f, tw, 0.004f, g_row == 0 ? kWhite : kAccent);

    // Inhalt
    const float by = ty + tabH;
    rect(x, by, w, a.height, kPanel);
    const float content = g_alpha;
    g_alpha = content * a.page;
    const float slide = (1 - a.page) * 0.012f;
    if (scopeH > 0) {
        char line[160];
        const bool local=g_page==2 ? ownVehicle() : ownCam();
        const char* scope=g_page==2 ? (local ? modelLabel(vehicle.model) : tr(lang::AllVehicles))
                                  : (local ? weaponName(g_weapon) : tr(lang::AllWeapons));
        std::snprintf(line,sizeof line,"%s: %s",tr(lang::AppliesTo),scope);
        text(line,x+.013f+slide,by+.009f,.0155f,local?kAccent:kGrey,0,w-.026f);
    }
    const float ry = by + scopeH + 0.004f;
    if (g_row > 0) {
        a.bar = towards(a.bar, static_cast<float>(g_row - 1), dt, 0.045f);
        rect(x + slide, ry + rowH * a.bar, w, rowH, kWhite);
    } else a.bar = 0;
    for (int i = 0; i < p.n; i++) {
        // Zeile wird erst dunkel beschriftet, wenn der Balken angekommen ist
        const bool sel = g_row == i + 1 && std::fabs(a.bar - i) < 0.5f;
        drawItem(p.items[i], i, x + slide, ry + rowH * i, w, rowH, sel, dt);
    }
    g_alpha = content;

    // Beschreibung
    const float fy = by + a.height + 0.006f;
    rect(x, fy, w, footH, kPanel);
    rect(x, fy, w, 0.0025f, kAccent);
    Id help = g_row > 0 ? p.items[g_row - 1].help : lang::TabHint;
    if (g_row > 0 && p.items[g_row - 1].id == OWN && !g_weapon) help = lang::Unavailable;
    if (g_row>0 && p.items[g_row-1].id==VEHICLEOWN && !vehicle.model) help=lang::VehicleMissing;
    char message[160]{};
    if (help==lang::UpdateHelp && cfg.checkUpdates>.5f) {
        const auto& release=updates::status();
        switch (release.state) {
            case updates::State::Checking: help=lang::UpdateChecking; break;
            case updates::State::Unavailable: help=lang::UpdateFailed; break;
            case updates::State::Current: help=lang::UpdateCurrent; break;
            case updates::State::Available:
                std::snprintf(message,sizeof message,"%s %s",tr(lang::UpdateAvailable),release.tag);
                break;
            default: break;
        }
    }
    text(message[0]?message:tr(help), x + 0.013f, fy + 0.016f, 0.0170f, kWhite, 0, w - 0.026f);
    text(controls::usingPad() ? "D-Pad    LB/RB    A OK    B <" : tr(lang::Keys), x + 0.013f, fy + 0.052f, 0.0138f, kGrey, 0, w - 0.026f);
    g_alpha = 1;
}

}  // namespace vp::menu
