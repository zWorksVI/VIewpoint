// Skelett der eigenen Figur: Kopf messen, Kopf in die Brust verkleinern, Weltmatrix.
#pragma once
#include "common.h"
#include "natives.h"

namespace vp::skel {

struct Head {
    V3 local;                 // Kopfknochen im Raum der Figur (vor dem Verkleinern gemessen)
    std::uintptr_t matrix = 0; // Zeiger auf die Weltmatrix der Figur
    double t = 0;              // Zeitpunkt der Messung
};
struct Matrix { Basis b; V3 pos; };

bool installHook();
void removeHook();
bool hooked();
void resolve(Ped ped, bool allowNewMask);   // Script-Thread
void hideFor(DWORD ms, bool buttons = false, bool aiming = false);                     // 0 = sofort nicht mehr verstecken
void setExtras(bool on);
Head head();
bool readMatrix(std::uintptr_t mp, Matrix& out);
void describe(FILE* f);

}  // namespace vp::skel
