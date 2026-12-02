// stand in for core/keystrokes.cpp: the harness has no window, so no key is ever pressed
#include "core/input.h"

namespace input {

void NoteKey(uint32_t, uintptr_t, intptr_t) {}

bool TakeKeystroke(Keystroke&) { return false; }

}  // namespace input
