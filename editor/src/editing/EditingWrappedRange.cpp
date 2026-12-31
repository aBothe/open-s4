/* EditingWrappedRange.cpp - 0x428640 (cdecl). Arguments (the original's registers): origin = eax (first), secondOrigin = esi
 * (second), size = ecx (third), position = edi (fourth), offset = edx (fifth). Branches as the listing (signed comparisons). */
#include "editing/EditingWrappedRange.hpp"

namespace editor {
namespace editing {

int32_t CC_CDECL S4R_WrappedRangeContains(int32_t origin, int32_t secondOrigin, int32_t size, int32_t position, int32_t offset) {
    /* outside of the outer bounds: offset above origin + size, or below size - origin */
    if (offset > origin + size)
        return 0;
    if (offset < size - origin)
        return 0;

    if (offset < size) {
        /* the position must not lie below secondOrigin - origin; then it must not lie above origin - size + secondOrigin + offset */
        if (position < secondOrigin - origin)
            return 0;
        return position <= origin - size + secondOrigin + offset ? 1 : 0;
    }

    if (offset == size) {
        if (position < secondOrigin - origin)
            return 0;
        return position <= origin + secondOrigin ? 1 : 0;
    }

    /* offset above size */
    if (position < secondOrigin - origin - size + offset)
        return 0;
    return position > origin + secondOrigin ? 0 : 1;
}

} // namespace editing
} // namespace editor
