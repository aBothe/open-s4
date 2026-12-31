/* BlitRequest.hpp - the fourteen stack arguments of the six scaled 16-bit copies of S4Editor.exe (the virtual slots of
 * the three record kinds that 0x428E50 makes). Passed by value: the members keep the original's ret 0x38. */
#pragma once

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
