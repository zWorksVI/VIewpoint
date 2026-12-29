#include "settings.h"
#include <cstdlib>

namespace vp {
Cfg cfg;
Sight sight;
WeaponCam wcam;
namespace {
unsigned g_weapon = 0;
struct Key { const char* name; float Cfg::*v; };
const Key kKeys[] = {
    {"Preset", &Cfg::preset}, {"Fov", &Cfg::fov}, {"Up", &Cfg::up}, {"Forward", &Cfg::fwd}, {"Side", &Cfg::side},
    {"Smooth", &Cfg::smooth}, {"SpeedFov", &Cfg::speedFov}, {"LookDown", &Cfg::lookDown}, {"RunForward", &Cfg::runFwd},
    {"NearClip", &Cfg::nearClip}, {"AimMode", &Cfg::aimMode}, {"AimPush", &Cfg::aimPush}, {"SightFov", &Cfg::sightFov},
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
    const float v = static_cast<float>(std::atof(buf));
    return std::isfinite(v) ? v : def;
}
void writeKey(const char* sec, const char* key, float v) {
    char path[MAX_PATH], buf[32];
    modPath(path, ".ini");
    std::snprintf(buf, sizeof buf, "%.3g", static_cast<double>(v));
    WritePrivateProfileStringA(sec, key, buf, path);
}
}  // namespace

WeaponCam standardWeaponCam(unsigned weapon) {
    for (const Preset& p : kWeapons)
        if (p.weapon == weapon) return {1, p.fov, p.up, p.fwd, p.side, p.cut, true};
    return WeaponCam{};
}
void modPath(char (&path)[MAX_PATH], const char* ext) {
    path[0] = 0;
    GetModuleFileNameA(g_module, path, MAX_PATH);
    char* dot = std::strrchr(path, '.');
    if (dot && std::strlen(ext) <= std::strlen(dot)) std::strcpy(dot, ext);
}
void loadSettings() {
    for (const Key& k : kKeys) cfg.*(k.v) = readKey("V2", k.name, cfg.*(k.v));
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
