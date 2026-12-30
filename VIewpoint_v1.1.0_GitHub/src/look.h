// Blickeingabe im Fahrzeug: Mausbewegung (systemweiter Low-Level-Haken, stoert die Raw-Input-
// Anmeldung des Spiels nicht) und rechter Stick (ViceHook getPadState).
#pragma once
#include "common.h"

namespace vp::look {
void start();
void stop();
void listen(bool on);
void takeMouse(long& dx, long& dy);   // seit dem letzten Aufruf
void pollPad();                       // Script-Thread
void pad(float& x, float& y);         // -1..1
bool aimHeld();   // Zieltaste (rechte Maustaste / linker Trigger) in diesem Moment gedrueckt
long mouseEvents();
}  // namespace vp::look
