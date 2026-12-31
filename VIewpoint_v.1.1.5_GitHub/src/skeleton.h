// Skelett der eigenen Figur: Kopf messen, Kopf in die Brust verkleinern, Weltmatrix.
#pragma once
#include "common.h"
#include "natives.h"

namespace vp::skel {

// Pose-thread clock. The first unprotected pose starts the timer and stays intact.
struct ReleaseGuard {
    bool active = false;
    double until = 0;
    bool protect(bool aiming, double now, float delayMs) {
        if (aiming) { active = true; until = 0; return true; }
        if (active) { active = false; until = now + delayMs*.001; }
        return now < until;
    }
};
constexpr int kProbes = 14;
struct Head {
    V3 surface[kProbes]{};
    int samples = 0;
    V3 arm[6]{}; // pairs R/L: wrist, forearm, upper arm
    unsigned valid = 0;
    bool protectedPose = false;
    V3 local;                 // Kopfknochen im Raum der Figur (vor dem Verkleinern gemessen)
    std::uintptr_t matrix = 0; // Zeiger auf die Weltmatrix der Figur
    double t = 0;              // Zeitpunkt der Messung
};
// Pose time, independent of script tick rate. Wait for the weapon to drop,
// but never let a missing wrist or a high idle pose keep the face exposed.
struct LoweringGuard {
    double start = 0;
    bool pending = false;
    bool keep(bool active, bool pistol, bool reload, double now, const Head& h) {
        if (active || reload) {
            pending = pistol || reload;
            start = 0;
            return true;
        }
        if (!pending) return false;
        if (!start) start=now;
        const double elapsed=now-start;
        const bool lowered=(h.valid&1u) && h.local.z-h.arm[0].z>.32f;
        pending=elapsed>=0 && elapsed<.70 && (elapsed<.22 || !lowered);
        return pending;
    }
};
struct Matrix { Basis b; V3 pos; };

bool installHook();
void removeHook();
bool hooked();
void resolve(Ped ped, bool allowNewMask);   // Script-Thread
void hideFor(DWORD ms, bool buttons = false, bool aiming = false, float delayMs = 2, bool pistol = false, bool reload = false);                     // 0 = sofort nicht mehr verstecken
void setExtras(bool on);
Head head();
bool readMatrix(std::uintptr_t mp, Matrix& out);
void describe(FILE* f);

}  // namespace vp::skel
