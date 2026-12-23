/*
 * DisplayModeDesc.hpp - the fields of the DDSURFACEDESC(2) that the display mode enumeration callbacks read.
 */
#ifndef S4R_ENGINE_GFXENGINE_DISPLAYMODEDESC_HPP
#define S4R_ENGINE_GFXENGINE_DISPLAYMODEDESC_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine::gfxengine {

struct DisplayModeDesc {
    uint8_t reserved00[0x08];
    uint32_t height;          /* +0x08 dwHeight */
    uint32_t width;           /* +0x0C dwWidth */
    uint8_t reserved10[0x54 - 0x10];
    uint32_t bitCount;        /* +0x54 ddpfPixelFormat.dwRGBBitCount */
};
static_assert(offsetof(DisplayModeDesc, height) == 0x08, "DisplayModeDesc::height");
static_assert(offsetof(DisplayModeDesc, width) == 0x0C, "DisplayModeDesc::width");
static_assert(offsetof(DisplayModeDesc, bitCount) == 0x54, "DisplayModeDesc::bitCount");

} // namespace engine::gfxengine

#endif
