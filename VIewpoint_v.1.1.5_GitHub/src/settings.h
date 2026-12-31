// Einstellungen: Viewpoint.ini, Abschnitt [V2] (alte Schluessel aus [View] werden nie gelesen).
#pragma once
#include "common.h"

namespace vp {

struct Cfg {
    // Ansicht (zu Fuss)
    float preset = 0, fov = 56, up = 0.05f, fwd = 0.03f, side = 0.06f, smooth = 0.04f, speedFov = 4;
    float lookDown = 0.06f, runFwd = 0.12f, nearClip = 0.10f;
    // Zielen
    float nativeFovOn = 0, nativeFov = 50, nativeUp = 0, nativeForward = 0, nativeSide = 0, nativeBlendMs = 160;
    float adaptiveClip=1, closeNear=.008f, releaseMs=2;
    float checkUpdates = 1;
    float fgMode = 0; // 0 auto, 1 on, 2 off
    float egoAlign = 1;
    float aimMode = 1, aimPush = 0.01f, sightFov = 50, sightNear = 0.06f, zero = 25, converge = 1;
    // Fahrzeug
    float vFov = 84, vUp = 0, vFwd = 0.11f, vSide = 0, vNear = 0.10f, tilt = 1, mouseSens = 1, recenter = 1.0f, syncMs = 0;
    float cockpit = 1;
    float lang = -1;   // -1 = Sprache von Windows
    // Kopf und Koerper
    float aimNear = 0.13f;
    float hideHead = 1, extras = 1, turn = 1, turnAngle = 45, collide = 1, hair = 1;
};
struct Sight { float height = 0.10f, side = 0, dist = 0.30f; };

// Eigene Kamera je Waffe (zu Fuss). stored: in der ini stehen schon Werte fuer diese Waffe.
struct WeaponCam { float own = 0, fov = 56, up = 0.05f, fwd = 0.03f, side = 0.06f, aimNear = 0.13f; bool stored = false; };

// Vehicle identity is the full game model key, never the temporary entity reference.
using ModelKey = std::uint64_t;
struct VehicleProfile {
    ModelKey model = 0;
    float own = 0;
    bool stored = false, dirty = false;
    Cfg values{};
};
extern VehicleProfile vehicle;
inline bool ownVehicle() { return vehicle.model && vehicle.own>.5f; }
void selectVehicle(ModelKey model);
void toggleVehicleProfile();
Cfg& vehicleSettings();

extern WeaponCam wcam;
extern Cfg cfg;
extern Sight sight;

void modPath(
#ifdef _MSC_VER
    _Out_writes_z_(MAX_PATH)
#endif
    char (&path)[MAX_PATH], const char* ext);
void loadSettings();
void loadSight(unsigned weapon);
void saveSettings();
void applyPreset(int n);
void startWeaponCam();
WeaponCam standardWeaponCam(unsigned weapon);   // mitgelieferte Werte, sonst die allgemeinen Standardwerte   // beim Einschalten: mit den allgemeinen Werten beginnen

}  // namespace vp
