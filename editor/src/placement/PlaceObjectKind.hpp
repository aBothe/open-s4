/* PlaceObjectKind.hpp - 0x4182F0 (cdecl, nine stack arguments, the caller pops 0x24; returns -1) for the ground keys that
 * place an object of a kind drawn at random, with the setup, the pair loop and the shared tail:
 *   0xEC (switch J, 0x418E0B): kind 0x32, 0x78, 0x79, 0x7A, 0x34 or 0x35 for NextBelow(10) = 0..9 (0,1 | 2,3 | 4,5 | 6,7 | 8 | 9)
 *   0xEE (switch 0x418CC5):    kind 0xA6 + NextBelow(3)
 *   0xF0 (0x418C49):           kind 0x5D, 0x63, 0x64 or 0x65 for NextBelow(4) = 0, 1, 2 or 3
 *   0xF1 (0x418C89):           kind 0x6B + NextBelow(4)
 *   0xF2 (switch K, 0x418E92): kind 0x4C + NextBelow(10)
 *   0xF3 (0x418BFE):           kind 0xB8 + NextBelow(5) for 0..3; 0xBC for 4
 *   0xEA (0x418949):           kind of switch B for NextBelow(41) (0x01..0x10, 0x4C..0x4F; 0x50 for 40)
 *   0xEB (0x4189F0):           kind 0x38 + NextBelow(20) for 0..18; 0x4B for 19
 *   0xEF (0x418AAB):           kind 0x2B + NextBelow(7)
 * The kind is then placed at the point (RemoveOrAddObjectOfKind, 0x418CF5 to 0x418D35 and 0x418E5B to 0x418E8D): with the
 * control or the shift flag the object is removed (and with shift its entries too), otherwise AddObject with testOnly 0.
 * Keys not listed return 0 at once and do nothing. The key 0xED (switch I at 0x418D3A) is not here: it stays on the original,
 * because the draws 13 to 25 take the default branch (0x418DD4) and store no kind: the no-control, no-shift path then reads
 * the stack slot 0x18 (listing 0x418DF2), which no code of this key path wrote before it.
 */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace placement {

int32_t CC_CDECL PlaceObjectKind(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                                 int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag);

} // namespace placement
} // namespace editor
