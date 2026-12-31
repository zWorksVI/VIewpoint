#pragma once
#include "common.h"
namespace vp::controls {
void load();
void reset();
void capture(int slot);
const char* label(int slot);
bool keyboard(DWORD key, bool first);
bool poll();
bool usingPad();
}
