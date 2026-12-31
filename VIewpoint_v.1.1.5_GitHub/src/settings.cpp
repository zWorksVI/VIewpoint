#include "settings.h"
#include <cstdlib>

namespace vp {
Cfg cfg;
Sight sight;
WeaponCam wcam;
VehicleProfile vehicle;
namespace {
unsigned g_weapon = 0;
struct Key { const char* name; float Cfg::*v; };
const Key kKeys[] = {
    {"CheckUpdates", &Cfg::checkUpdates},
    {"XeSSFGCompatibility", &Cfg::fgMode},
    {"AdaptiveFootClip", &Cfg::adaptiveClip}, {"CloseNearClip", &Cfg::closeNear},
    {"HeadReleaseDelayMs", &Cfg::releaseMs},
    {"NativeSightFovOn", &Cfg::nativeFovOn},
    {"NativeSightFov", &Cfg::nativeFov},
    {"NativeSightUp", &Cfg::nativeUp},
    {"NativeSightForward", &Cfg::nativeForward},
    {"NativeSightSide", &Cfg::nativeSide},
    {"NativeSightBlendMs", &Cfg::nativeBlendMs},
    {"Preset", &Cfg::preset}, {"Fov", &Cfg::fov}, {"Up", &Cfg::up}, {"Forward", &Cfg::fwd}, {"Side", &Cfg::side},
    {"Smooth", &Cfg::smooth}, {"SpeedFov", &Cfg::speedFov}, {"LookDown", &Cfg::lookDown}, {"RunForward", &Cfg::runFwd},
    {"NearClip", &Cfg::nearClip}, {"EgoAlign", &Cfg::egoAlign}, {"AimMode", &Cfg::aimMode}, {"AimPush", &Cfg::aimPush}, {"SightFov", &Cfg::sightFov},
    {"SightNearClip", &Cfg::sightNear}, {"ZeroDistance", &Cfg::zero}, {"AimCorrection", &Cfg::converge},
    {"VehFov", &Cfg::vFov}, {"VehUp", &Cfg::vUp}, {"VehForward", &Cfg::vFwd}, {"VehSide", &Cfg::vSide},
    {"VehNearClip", &Cfg::vNear}, {"VehTilt", &Cfg::tilt}, {"MouseSens", &Cfg::mouseSens}, {"Recenter", &Cfg::recenter},
    {"Language", &Cfg::lang}, {"VehSyncMs", &Cfg::syncMs}, {"Cockpit", &Cfg::cockpit}, {"HideHead", &Cfg::hideHead}, {"HideExtra", &Cfg::extras}, {"AimNearClip", &Cfg::aimNear},
    {"TurnWithView", &Cfg::turn}, {"TurnAngle", &Cfg::turnAngle}, {"Collision", &Cfg::collide}, {"HairFix", &Cfg::hair},
};

// Mitgelieferte Kamera je Waffe (Hash): Sichtfeld, Hoehe, Abstand, Seite, Kopf-Schnitt
struct Preset { unsigned weapon; float fov, up, fwd, side, cut; };
const Preset kWeapons[] = {
    {0x9FCAD864u, 56, 0.05f, 0.03f, 0.07f, 0.13f},  {0x298D4E30u, 54, 0.03f, 0.02f, 0.05f, 0.08f},
    {0x5DD5E66Du, 56, 0.05f, 0.03f, 0.05f, 0.09f},  {0xF238661Cu, 56, 0.05f, 0.03f, 0.06f, 0.08f},
    {0x218CBD7Du, 56, 0.07f, 0.05f, 0.06f, 0.09f},  {0x9A605B86u, 56, 0.07f, 0.03f, 0.06f, 0.12f},
    {0x63701876u, 56, 0.05f, 0.05f, -0.04f, 0.13f},
};

float readKey(const char* sec, const char* key, float def) {
    char path[MAX_PATH], buf[32];
    modPath(path, ".ini");
    GetPrivateProfileStringA(sec, key, "", buf, sizeof buf, path);
    if (!buf[0]) return def;
    char* end = nullptr;
    const float v = std::strtof(buf, &end);
    if (end == buf || !std::isfinite(v)) return def;
    while (*end == ' ' || *end == '\t') ++end;
    return !*end || *end == ';' || *end == '#' ? v : def;
}
void writeKey(const char* sec, const char* key, float v) {
    char path[MAX_PATH], buf[32];
    modPath(path, ".ini");
    std::snprintf(buf, sizeof buf, "%.3g", static_cast<double>(v));
    WritePrivateProfileStringA(sec, key, buf, path);
}
struct VehicleField { const char* name; float Cfg::*field; float lo,hi; };
constexpr VehicleField vehicleFields[] = {
    {"Cockpit",&Cfg::cockpit,0,1}, {"Fov",&Cfg::vFov,45,105},
    {"SeatUp",&Cfg::vUp,-.3f,.4f}, {"SeatForward",&Cfg::vFwd,-.3f,.45f},
    {"SeatSide",&Cfg::vSide,-.3f,.3f}, {"Tilt",&Cfg::tilt,0,1},
    {"MouseSensitivity",&Cfg::mouseSens,.2f,3}, {"Recenter",&Cfg::recenter,.2f,6}
};
void vehicleSection(char (&sec)[32]) {
    std::snprintf(sec,sizeof sec,"Vehicle_%016llX",static_cast<unsigned long long>(vehicle.model));
}
void saveVehicle() {
    if (!vehicle.model || !vehicle.dirty) return;
    char sec[32]; vehicleSection(sec);
    writeKey(sec,"UseProfile",vehicle.own);
    if (vehicle.stored) for(const auto& item:vehicleFields)
        writeKey(sec,item.name,vehicle.values.*(item.field));
    vehicle.dirty=false;
}
}  // namespace

Cfg& vehicleSettings() { return ownVehicle() ? vehicle.values : cfg; }
void selectVehicle(ModelKey model) {
    if (model==vehicle.model) return;
    saveVehicle();
    vehicle={};
    vehicle.model=model;
    if (!model) return;
    char sec[32]; vehicleSection(sec);
    const float enabled=readKey(sec,"UseProfile",-1);
    if (enabled!=0 && enabled!=1) return;
    vehicle.own=enabled;
    vehicle.stored=true;
    for (const auto& item:vehicleFields) {
        const float initial=cfg.*(item.field);
        const float value=readKey(sec,item.name,initial);
        vehicle.values.*(item.field)=value>=item.lo && value<=item.hi ? value : initial;
    }
}
void toggleVehicleProfile() {
    if (!vehicle.model) return;
    if (!vehicle.stored) { vehicle.values=cfg; vehicle.stored=true; }
    vehicle.own=ownVehicle() ? 0.f : 1.f;
    vehicle.dirty=true;
}

WeaponCam standardWeaponCam(unsigned weapon) {
    for (const Preset& p : kWeapons)
        if (p.weapon == weapon) return {1, p.fov, p.up, p.fwd, p.side, p.cut, true};
    return WeaponCam{};
}
#ifdef _MSC_VER
_Use_decl_annotations_
#endif
void modPath(char (&path)[MAX_PATH], const char* ext) {
    path[0]=0;
    // Never use a truncated module path or the binary itself for a log/INI.
    const DWORD n=GetModuleFileNameA(g_module,path,MAX_PATH);
    if (!n || n>=MAX_PATH) { path[0]=0; return; }
    path[n]=0;
    char* dot=std::strrchr(path,'.');
    if (!dot || std::strpbrk(dot,"/\\") || std::strlen(ext)>std::strlen(dot)) {
        path[0]=0;
        return;
    }
    std::strcpy(dot,ext);
}
void loadSettings() {
    selectVehicle(0);
    const Cfg defaults;
    for (const Key& k : kKeys) cfg.*(k.v) = readKey("V2", k.name, defaults.*(k.v));
    auto choice = [](float& v, int lo, int hi, float fallback) {
        if (v < lo || v > hi || v != std::floor(v)) v = fallback;
    };
    choice(cfg.lang,-1,8,defaults.lang);
    choice(cfg.aimMode,0,2,defaults.aimMode);
    choice(cfg.checkUpdates,0,1,0);
    choice(cfg.fgMode,0,2,defaults.fgMode);
    choice(cfg.adaptiveClip,0,1,defaults.adaptiveClip);
    choice(cfg.preset,0,2,defaults.preset);
    cfg.closeNear=clampf(cfg.closeNear,.003f,.05f);
    cfg.releaseMs=clampf(cfg.releaseMs,2,250);
    cfg.nativeFov = clampf(cfg.nativeFov,25,105);
    cfg.nativeBlendMs = clampf(cfg.nativeBlendMs,0,500);
    cfg.nativeUp = clampf(cfg.nativeUp,-.15f,.15f);
    cfg.nativeForward = clampf(cfg.nativeForward,-.10f,.25f);
    cfg.nativeSide = clampf(cfg.nativeSide,-.15f,.15f);
}
void loadSight(unsigned weapon) {
    g_weapon = weapon;
    char sec[24];
    std::snprintf(sec, sizeof sec, "Waffe_%08X", weapon);
    const Sight d;
    sight = {d.height, d.side, d.dist};
    wcam = {0, cfg.fov, cfg.up, cfg.fwd, cfg.side, cfg.aimNear, false};
    if (!weapon) return;
    sight = {readKey(sec, "Height", d.height), readKey(sec, "Side", d.side), readKey(sec, "Distance", d.dist)};
    // ini geht vor, sonst die mitgelieferten Werte, sonst die allgemeinen
    WeaponCam base = standardWeaponCam(weapon);
    if (!base.stored) base = wcam;
    wcam.stored = base.stored || readKey(sec, "CamFov", -1) > 0;
    wcam.own = readKey(sec, "OwnCamera", base.own);
    wcam.fov = readKey(sec, "CamFov", base.fov);
    wcam.up = readKey(sec, "CamUp", base.up);
    wcam.fwd = readKey(sec, "CamForward", base.fwd);
    wcam.side = readKey(sec, "CamSide", base.side);
    wcam.aimNear = readKey(sec, "CamHeadCut", base.aimNear);
}
void startWeaponCam() {
    if (!wcam.stored) wcam = {wcam.own, cfg.fov, cfg.up, cfg.fwd, cfg.side, cfg.aimNear, true};
}
void saveSettings() {
    saveVehicle();
    for (const Key& k : kKeys) writeKey("V2", k.name, cfg.*(k.v));
    if (!g_weapon) return;
    char sec[24];
    std::snprintf(sec, sizeof sec, "Waffe_%08X", g_weapon);
    writeKey(sec, "Height", sight.height);
    writeKey(sec, "Side", sight.side);
    writeKey(sec, "Distance", sight.dist);
    writeKey(sec, "OwnCamera", wcam.own);
    if (!wcam.stored) return;
    writeKey(sec, "CamFov", wcam.fov);
    writeKey(sec, "CamUp", wcam.up);
    writeKey(sec, "CamForward", wcam.fwd);
    writeKey(sec, "CamSide", wcam.side);
    writeKey(sec, "CamHeadCut", wcam.aimNear);
}
// 0 Standard, 1 Realistisch, 2 Filmisch - aendert nur das Bildgefuehl, nicht die Augposition
void applyPreset(int n) {
    const Cfg d;
    cfg.preset = static_cast<float>(n);
    cfg.fov = d.fov; cfg.vFov = d.vFov; cfg.smooth = d.smooth; cfg.speedFov = d.speedFov; cfg.tilt = d.tilt; cfg.recenter = d.recenter;
    if (n == 1) { cfg.fov = 66; cfg.vFov = 90; cfg.smooth = 0.02f; cfg.speedFov = 0; cfg.tilt = 1; cfg.recenter = 2.0f; }
    if (n == 2) { cfg.fov = 48; cfg.vFov = 72; cfg.smooth = 0.12f; cfg.speedFov = 7; cfg.tilt = 0.4f; cfg.recenter = 0.9f; }
}
}  // namespace vp
