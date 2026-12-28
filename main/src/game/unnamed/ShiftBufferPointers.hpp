/* game/unnamed/ShiftBufferPointers.hpp - moves three buffer end pointers of an object on (no class is known; the name describes the
 * fields). The original 0x49B660 (thiscall, no stack arguments; plain ret; eax is the old value of this + 0x1D0).
 * The three copy loops in the listing run from a pointer to the same pointer, so they copy nothing:
 *   this + 0x1B0 = this + 0x1AC;  this + 0x1C0 = this + 0x1BC;  old = this + 0x1D0;  this + 0x1D0 = this + 0x1CC;  return old. */
#ifndef S4R_GAME_UNNAMED_SHIFTBUFFERPOINTERS_HPP
#define S4R_GAME_UNNAMED_SHIFTBUFFERPOINTERS_HPP

#include "msvc6.h"

namespace game::unnamed {

uint32_t ShiftBufferPointers(void *self);

} /* namespace game::unnamed */

/* hook entry (thiscall, no stack arguments; plain ret; returns eax as above) */
uint32_t CC_THISCALL S4R_ShiftBufferPointers_49B660(void *self); /* 0x49B660 */

#endif
