// Kamera: ein Haken im Viewport-Aufbau des Spiels (einmal pro Bild).
#pragma once
#include "common.h"

namespace vp::camera {

// Vorgaben aus dem Script-Thread fuer die naechsten Bilder
struct Params {
    bool buttons = false, vanillaAim = false;   // zu Fuss: Zieltaste zaehlt / Zielen = Spielkamera
    bool apply = false, car = false, carAim = false, hideHead = true, converge = true, hair = true;
    float fwd = 0.2f, up = 0.07f, side = 0, fov = 72, nearClip = 0.1f;
    float lookDown = 0.06f, runFwd = 0.12f, smooth = 0.03f, collide = 1;
    float tilt = 1, mouseSens = 1, recenter = 1.2f, syncMs = 0;
    bool sight = false;
    V3 gunRel;                                       // Waffe relativ zum Kopf (Welt)
    bool aiming = false;         // Spiel zielt ohne gedrueckte Taste
    float aimNear = 0;          // Nahschnitt, solange gezielt wird (0 = aus)
    float sightUp = 0.1f, sightSide = 0, sightDist = 0.3f, sightFov = 52, sightNear = 0.06f, zero = 25;
    V3 fallbackHead;                                 // falls die Weltmatrix nicht lesbar ist
    DWORD stamp = 0;                                 // Lebenszeichen
};
struct Status {
    bool hooked = false;
    float speed = 0, fov = 0, lookYaw = 0;
    long calls = 0, applied = 0, reused = 0, noMatrix = 0, jumpsFoot = 0, jumpsCar = 0, pad = 0;
    float maxFoot = 0, maxCar = 0, maxLook = 0;
    long off = 0, stale = 0, badBasis = 0, tooFar = 0, packed = 0, plain = 0;
    float farPlain = 0, farPacked = 0;
};

const char* install();     // nullptr = ok, sonst Grund
void remove();
void set(const Params& p);
Status status();
void describe(FILE* f);

}  // namespace vp::camera
