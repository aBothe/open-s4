/* util/ReleaseSlot.hpp - 0x403040 (thiscall: ecx = the slot, a pointer cell; no stack argument; ret 0): operator delete
 * (0x5AFEF6) of the block the cell holds when it is not NULL, then the cell is set to NULL. No class owns it: the map
 * loader's global buffers (callers 0x4017D8, 0x40180E and 0x401844) each hold their block in a plain global dword. */
#ifndef S4R_UTIL_RELEASESLOT_HPP
#define S4R_UTIL_RELEASESLOT_HPP

#include "msvc6.h"

namespace util {

/* 0x403040 (thiscall, ecx = slot; ret 0): frees *slot when it is not NULL and clears it */
void ReleaseSlot(void **slot);

}

/* hook entry point (thiscall, the slot in ecx; the callee pops nothing) */
void CC_THISCALL S4R_ReleaseSlot(void **slot);

#endif
