/* PointPairCursor.hpp - reads the int16 pairs of a point list one value at a time (guess: x, then y, of the next point).
 * The pairs start at offset 0 of the object (4 bytes each, filled by 0x4252F0); the cursor sits at 0x7D00 (index of the
 * pair) and 0x7D04 (1 when the next value is the second of the pair). The rest of the object is not known here. */
#ifndef EDITOR_INFO_POINTPAIRCURSOR_HPP
#define EDITOR_INFO_POINTPAIRCURSOR_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace info {

class PointPairCursor {
public:
    /* 0x425550 (thiscall, no arguments; ret; eax = 0): starts again at the first pair, first value. */
    int32_t Rewind();

    /* 0x425560 (thiscall, no arguments; ret; returns the value in eax, sign-extended from int16). */
    int32_t NextValue();

private:
    uint32_t &PairIndex();
    uint32_t &SecondValueNext();
    int16_t *Pair(uint32_t index);
};

int32_t CC_THISCALL S4R_PointPairCursor_Rewind(PointPairCursor *self);     /* 0x425550 hook entry */
int32_t CC_THISCALL S4R_PointPairCursor_NextValue(PointPairCursor *self);  /* 0x425560 hook entry */

} // namespace info
} // namespace editor

#endif
