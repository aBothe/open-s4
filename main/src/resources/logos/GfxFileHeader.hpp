/* resources/logos/GfxFileHeader.hpp - the 20 bytes each file of a compiled logo set starts with */
#ifndef S4R_GFX_FILE_HEADER_HPP
#define S4R_GFX_FILE_HEADER_HPP

#include "msvc6.h"

namespace resources::logos {

struct GfxFileHeader {
    static constexpr uint16_t kImages = 0x8000;       /* .gfx */
    static constexpr uint16_t kIndex = 0x8003;        /* .gil, .pi2, .pi4 */
    static constexpr uint16_t kPaletteData = 0x8001;  /* .p24, .p25, .p26, .p44, .p45, .p46 */

    uint16_t type;
    uint16_t reserved[7];
    uint32_t version; /* always 1; the meaning is a guess */
};

static_assert(sizeof(GfxFileHeader) == 0x14, "GfxFileHeader");

}

#endif
