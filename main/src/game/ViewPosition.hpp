/* game/ViewPosition.hpp - ViewPosition: the fields of a CStateGame view object that the projection 0x4CA970 reads */
#ifndef S4R_VIEWPOSITION_HPP
#define S4R_VIEWPOSITION_HPP

#include <stdint.h>
#include <stddef.h>

namespace game {

struct ViewPosition {
    uint8_t pad00[0x34];
    int32_t x;     /* +0x34 */
    int32_t y;     /* +0x38 */
    int32_t scale; /* +0x3C: 16.16; the divisors are scale >> 16 and scale >> 17 */
};
static_assert(offsetof(ViewPosition, x) == 0x34, "ViewPosition::x");
static_assert(offsetof(ViewPosition, scale) == 0x3C, "ViewPosition::scale");

} /* namespace game */

#endif
