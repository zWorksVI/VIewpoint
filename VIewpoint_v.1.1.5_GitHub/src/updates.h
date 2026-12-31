// VIewpoint - GPL-3.0
#pragma once

namespace vp::updates {
inline constexpr char version[]="v.1.1.5";
enum class State { Idle, Checking, Current, Available, Unavailable };
struct Result {
    State state=State::Idle;
    char tag[24]{};
    unsigned long error=0;
};

// Called only by the game script, including the menu.
void poll(bool enabled);
const Result& status();
bool noticePending();
void markNotified();
} // namespace vp::updates
