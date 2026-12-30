/* resources/logos/GfxImageHeader.hpp - the 12 bytes before each image of a compiled .gfx file */
#ifndef S4R_GFX_IMAGE_HEADER_HPP
#define S4R_GFX_IMAGE_HEADER_HPP

#include "msvc6.h"

namespace resources::logos {

struct GfxImageHeader {
    uint16_t width;
    uint16_t height;
    int16_t  offsetX; /* 1 - width / 2 */
    int16_t  offsetY; /* 1 - height / 2 */
    uint16_t reserved;
    uint16_t number;  /* counts up from 0x170D */
};

static_assert(sizeof(GfxImageHeader) == 0xC, "GfxImageHeader");

}

#endif
