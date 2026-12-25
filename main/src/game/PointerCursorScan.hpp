/* game/PointerCursorScan.hpp - 0x410A70 (PointerCursorScan.cpp): thiscall, no stack arguments, ret 0.
 * Owner class: unknown (guess: a cursor over a range of object pointers). self[0] is a control block whose dword at +8 is the
 * end of the range; self[1] is the cursor (the address of the current element slot). The loop advances the cursor until the
 * predicate (slot 3 of the element's vtable, thiscall with one argument 1, returns al) is true or the range ends. */
#ifndef S4R_GAME_POINTERCURSORSCAN_HPP
#define S4R_GAME_POINTERCURSORSCAN_HPP

#include "s4.h"

void CC_THISCALL S4R_ScanUntilPredicate_410A70(uint32_t *self); /* 0x410A70; ret 0 */

#endif
