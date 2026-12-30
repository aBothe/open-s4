/* resources/logos/PngHeader.hpp - what PngReader knows of a PNG file after its information chunks */
#ifndef S4R_PNG_HEADER_HPP
#define S4R_PNG_HEADER_HPP

#include "msvc6.h"

namespace resources::logos {

struct PngHeader {
    static constexpr uint8_t kColorGray = 0;
    static constexpr uint8_t kColorRgb = 2;
    static constexpr uint8_t kColorPalette = 3;
    static constexpr uint8_t kColorGrayAlpha = 4;
    static constexpr uint8_t kColorRgbAlpha = 6;
    static constexpr uint32_t kPaletteCapacity = 256;

    uint32_t width;
    uint32_t height;
    uint8_t  bitDepth;
    uint8_t  colorType;
    uint8_t  interlace;    /* 0: none, 1: Adam7 */
    uint8_t  channels;
    uint8_t  pixelDepth;   /* bits a pixel: bitDepth * channels */
    uint32_t paletteCount; /* entries of the PLTE chunk; only the first 256 are stored */
    uint8_t  palette[kPaletteCapacity][3]; /* red, green, blue */

    uint32_t RowBytes() const { return (width * pixelDepth + 7) >> 3; }
};

}

#endif
