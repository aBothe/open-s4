/* engine/Rectangle.hpp - Rectangle: a screen rectangle as GuiEngine gives it, right and bottom being its last pixel (not one
 * past it, as in the Windows RECT). The name of the type is the rebuild's own. */
#ifndef S4R_ENGINE_RECTANGLE_HPP
#define S4R_ENGINE_RECTANGLE_HPP

#include <stdint.h>

namespace engine {

struct Rectangle {
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;

    int32_t Width() const { return right - left + 1; }
    int32_t Height() const { return bottom - top + 1; }
};
static_assert(sizeof(Rectangle) == 0x10, "Rectangle size");

} /* namespace engine */

#endif
