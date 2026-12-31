/* BlitRequest.hpp - the fourteen stack arguments of the six scaled 16-bit copies of S4Editor.exe (virtual slots 0 and 1
 * of the three record kinds that 0x428E50 makes). Passed by value, so the thunks keep ret 0x38. */
#ifndef S4E_VIEWS_BLITREQUEST_HPP
#define S4E_VIEWS_BLITREQUEST_HPP

#include <stdint.h>

namespace editor {
namespace views {

struct BlitRequest {
    const uint8_t *source;
    uint8_t *destination;
    int32_t sourcePitch;      /* in pixels */
    int32_t sourceWidth;
    int32_t sourceHeight;
    int32_t destinationPitch; /* in pixels */
    int32_t destinationWidth;
    int32_t destinationHeight;
    int32_t destinationX;
    int32_t destinationY;
    int32_t clipLeft;
    int32_t clipTop;
    int32_t clipRight;
    int32_t clipBottom;
};

static_assert(sizeof(BlitRequest) == 0x38, "BlitRequest size");

} // namespace views
} // namespace editor

#endif
