/* HexSpiral.cpp - 0x4286C0 and 0x428960; see HexSpiral.hpp. The six states 1 to 6 are the sides of the ring; a side of
 * a ring of radius 1 has one cell only, so it moves to the next state at once. */
#include "views/HexSpiral.hpp"

#include "Original.hpp"

namespace editor {
namespace views {

int32_t CC_CDECL S4R_NextSpiralOffset(int32_t *x, int32_t *y, int32_t startRadius) {
    int32_t &radius = OriginalGlobal<int32_t>(0x4612E0);
    int32_t &state = OriginalGlobal<int32_t>(0x4612E4);
    int32_t &column = OriginalGlobal<int32_t>(0x4906E4);
    int32_t &row = OriginalGlobal<int32_t>(0x4906E8);

    if (startRadius != 0) {
        radius = startRadius;
        column = 0;
        row = startRadius - 1;
        state = 3;
        *x = 0;
        *y = 0;
        return 0;
    }
    switch (static_cast<uint32_t>(state)) {
    case 7:
        if (radius != 1) {
            *y = row;
            ++row;
            *x = row + radius - 1;
            if (row == 0)
                state = 0;
            return 0;
        }
        state = 0;
        [[fallthrough]];
    case 0:
        *x = radius;
        *y = 0;
        --column;
        ++state;
        return 0;
    case 1:
        if (radius != 1) {
            ++row;
            *y = row;
            *x = column - 1;
            if (row + 1 >= radius)
                ++state;
            return 0;
        }
        state = 2;
        [[fallthrough]];
    case 2:
        --column;
        *x = column;
        *y = radius;
        if (column != 0)
            return 0;
        ++state;
        ++radius;
        ++row;
        return 1;
    case 3:
        if (radius != 1) {
            *y = row;
            --row;
            *x = row - radius + column + 1;
            if (row == 0)
                ++state;
            return 0;
        }
        state = 4;
        [[fallthrough]];
    case 4:
        *x = -radius;
        *y = 0;
        ++state;
        return 0;
    case 5:
        if (radius != 1) {
            --row;
            *y = row;
            *x = column - radius;
            if (row - 1 == -radius)
                ++state;
            return 0;
        }
        state = 6;
        [[fallthrough]];
    case 6:
        *x = column - radius;
        ++column;
        *y = -radius;
        if (column == radius + 1) {
            ++state;
            column = radius + 2;
        }
        return 0;
    default:
        return 0;
    }
}

void CC_CDECL S4R_NextRingOffset(int32_t *x, int32_t *y, int32_t startRadius) {
    int32_t &radius = OriginalGlobal<int32_t>(0x4612E8);
    int32_t &row = OriginalGlobal<int32_t>(0x48F584);
    int32_t &column = OriginalGlobal<int32_t>(0x4906EC);
    int32_t &state = OriginalGlobal<int32_t>(0x4906F0);
    uint8_t &initialized = OriginalGlobal<uint8_t>(0x48FE00);

    /* a static local of the original, set from the radius on the first call */
    if ((initialized & 1) == 0) {
        initialized |= 1;
        row = radius + 1;
    }
    if (startRadius != 0) {
        radius = startRadius;
        row = startRadius + 1;
        state = 0;
        column = 0;
        *x = 0;
        *y = 0;
        return;
    }
    switch (static_cast<uint32_t>(state)) {
    case 7:
        if (radius != 1) {
            *y = column;
            ++column;
            *x = column + radius - 1;
            if (column == 0) {
                state = 0;
                ++radius;
            }
            return;
        }
        state = 0;
        radius = 2;
        *x = 2;
        *y = 0;
        ++state;
        return;
    case 0:
        *x = radius;
        *y = 0;
        ++state;
        return;
    case 1:
        if (radius != 1) {
            ++column;
            *y = column;
            *x = row - 1;
            if (column + 1 >= radius)
                ++state;
            return;
        }
        state = 2;
        [[fallthrough]];
    case 2:
        --row;
        *x = row;
        *y = radius;
        if (row == 0)
            ++state;
        return;
    case 3:
        if (radius != 1) {
            *y = column;
            --column;
            *x = column - radius + row + 1;
            if (column == 0)
                ++state;
            return;
        }
        state = 4;
        [[fallthrough]];
    case 4:
        *x = -radius;
        *y = 0;
        ++state;
        return;
    case 5:
        if (radius != 1) {
            --column;
            *y = column;
            *x = row - radius;
            if (column - 1 == -radius)
                ++state;
            return;
        }
        state = 6;
        [[fallthrough]];
    case 6:
        *x = row - radius;
        ++row;
        *y = -radius;
        if (row == radius + 1) {
            ++state;
            row = radius + 2;
        }
        return;
    default:
        return;
    }
}

} // namespace views
} // namespace editor
