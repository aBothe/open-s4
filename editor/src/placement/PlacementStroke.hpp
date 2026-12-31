/* PlacementStroke.hpp - 0x4182F0 (cdecl, nine stack arguments, so the caller pops 0x24; returns eax), the placement of the
 * selected tool on the map, for the tool keys listed here:
 *   1, 2:                  0x41AB45 (a building is placed for key 1 without control; otherwise records are removed along the pairs)
 *   0x3EA, 0x3EB, 0x3EC, 0x3EE: 0x41AC40 (one entry is added without control and for 0x3EE; otherwise entries are removed along the pairs)
 *   0x3E9, 0x3EF:          0x41ACE4 (one entry is added for 0x3E9 without control; otherwise entries are removed along the pairs)
 * Key 0x3ED is not among them: the compare chain at 0x4186CD to 0x418715 does not send it to any path (it falls through
 * to the compare with 0x1A0 at 0x418727). The setup that every listed key runs (0x4182F0 to 0x4186CD) is part of this function.
 * Keys not listed are not ported: the function returns 0 for them and the caller must not pass them.
 *
 * Arguments (listing offsets from the prologue, see the .cpp): mapX (arg1), mapY (arg2), toolKey (arg3, ebx), stateByteB
 * (arg4, the brush radius), stateDword (arg5: a walk stops at a (0, 0) pair only when it is not zero), stateByteA (arg6,
 * the footprint count), controlFlag (arg7), leftButtonFlag (arg8: 1 for a button down, 0 for a move), shiftFlag (arg9,
 * not read by the listed keys). Every path of the listed keys returns -1. */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace placement {

/* 0x4182F0 (cdecl, nine arguments, the caller pops 0x24; returns -1 for the listed keys, 0 for the others) */
int32_t CC_CDECL PlaceStroke(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                             int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag);

} // namespace placement
} // namespace editor
