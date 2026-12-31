// Kamera: ein Haken im Viewport-Aufbau des Spiels (einmal pro Bild).
#pragma once
#include "common.h"

namespace vp::camera {

// Drive-by input is determined by the game. A trigger can also be the
// accelerator or brake, so never infer shooting from raw buttons.
struct DriveByGate {
    bool latched=false;
    DWORD last=0;
    bool update(bool inCar,bool freeAim,bool driveBy,bool firing,DWORD now) {
        if (!inCar) { latched=false; return false; }
        if (freeAim || driveBy || firing) { last=now; latched=true; }
        if (now-last>=240u) latched=false;
        return latched;
    }
};

// Vorgaben aus dem Script-Thread fuer die naechsten Bilder
inline bool useFgMode(float mode, bool tequila, bool dll) {
    return mode==1 || (mode==0 && tequila && dll);
}
struct Params {
    bool buttons = false, vanillaAim = false;   // zu Fuss: Zieltaste zaehlt / Zielen = Spielkamera
    bool apply = false, car = false, carAim = false, hideHead = true, converge = true, hair = true;
    float fwd = 0.2f, up = 0.07f, side = 0, fov = 72, nearClip = 0.1f;
    float lookDown = 0.06f, runFwd = 0.12f, smooth = 0.03f, collide = 1;
    float tilt = 1, mouseSens = 1, recenter = 1.2f, syncMs = 0;
    bool aiming = false, sight = false, nativeReady = false, resumeFoot = false;
    float zoom = 0, blendMs = 160;
    V3 aimOffset; // right, forward, up
    float aimNear = 0;          // Nahschnitt, solange gezielt wird (0 = aus)
    bool driveGap = false;
    bool reload = false, pistol = false, foot = false, adaptive = false, protect = false, longGun = false;
    float closeNear = .008f, moveSpeed = 0;
    float zero = 25;  // 0 means no valid result this tick
    unsigned raySample = 0, weapon = 0;
    bool fgCompat = false, xessLoaded = false;
    V3 fallbackHead;                                 // falls die Weltmatrix nicht lesbar ist
    DWORD stamp = 0;                                 // Lebenszeichen
};
struct Status {
    V3 original, forward;
    DWORD sampleTime = 0;
    bool hooked = false;
    float speed = 0, fov = 0, lookYaw = 0;
    long calls = 0, applied = 0, reused = 0, noMatrix = 0, jumpsFoot = 0, jumpsCar = 0, pad = 0;
    float maxFoot = 0, maxCar = 0, maxLook = 0;
    long off = 0, stale = 0, badBasis = 0, tooFar = 0, packed = 0, plain = 0;
    float nearUsed = 0;
    long driveEntries=0, driveFrames=0, driveGaps=0, driveArmFrames=0;
    float maxArmLift=0;
    long rayHeld=0, repeated=0, fgFrames=0;
    bool fgCompat=false, xessLoaded=false;
    float rawRange=0, usedRange=0;
    bool reload=false, pistol=false, faceVisible=false;
    int samples=0;
    long reloadFrames = 0, closeFrames = 0, faceFrames = 0, pistolFrames = 0;
    float farPlain = 0, farPacked = 0;
};

const char* install();     // nullptr = ok, sonst Grund
void remove();
void set(const Params& p);
Status status();
void describe(FILE* f);

}  // namespace vp::camera
