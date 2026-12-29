// Menue: Panel mit Tabs und Schiebereglern. Nur drawRect/drawText (statisch), Rest per GetProcAddress.
#pragma once
#include "common.h"

namespace vp::menu {
struct Info { bool active = false, inCar = false; unsigned weapon = 0; };
bool isOpen();
void toggle();
void key(DWORD vk, bool firstPress);   // Tastatur-Thread
void draw(const Info& info);           // Script-Thread, jedes Bild
}  // namespace vp::menu
