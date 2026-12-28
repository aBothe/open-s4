/*
 * ObjectDrawSlot2.hpp - the software object draw at GfxEngine.dll 0x18C1EF70 (slot 2 of the ObjectProcs table).
 * See ObjectDrawSlot2.cpp for the five record draws it makes and their order.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT2_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT2_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

class ObjectDrawSlot2 {
public:
    /* 0x18C1EF70 (cdecl, result in al: 1, or 0 when the object has no main record) */
    static uint8_t CC_CDECL Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth);

    /* the object the draw reads (GfxEngine's info record). The draw clears the stream fields it consumes. The field
     * names are GUESSES. The offsets are those the listing uses. */
    struct DrawObject {
        uint8_t *stream;             /* 0x00: the stream of the main record (the draw clears it) */
        const uint8_t *record;       /* 0x04: the main record (its first 384 bytes are the PixelShade source) */
        uint32_t unknown08;          /* 0x08 */
        uint8_t *overlayStream;      /* 0x0C: the stream of the overlay record (the draw clears it) */
        uint16_t *overlayRow;        /* 0x10: the source row of the overlay (scaled in place) */
        uint8_t tableA;              /* 0x14: index into the table records (cleared by the draw) */
        uint8_t tableB;              /* 0x15: index into the table records (cleared by the draw) */
        uint8_t tableC;              /* 0x16: index into the table records (cleared by the draw) */
        uint8_t unknown17[0x5C - 0x17];
        uint32_t shade;              /* 0x5C: the low word is the shade factor (the draw clears the dword) */
        uint8_t unknown60[0x2CB - 0x60];
        uint8_t paletteIndex;        /* 0x2CB: row of the palette copies */
    };

    /* a record header: 12 bytes, the words are the source columns, the source rows and the two offsets */
    struct Header {
        uint16_t cols;
        uint16_t rows;
        uint16_t xOffset;
        uint16_t yOffset;
    };

    /* a record placed on the surface: the sizes come from the size table, the position from the offsets */
    struct Place {
        int32_t cols;
        int32_t rows;
        int32_t left;
        int32_t top;
        int32_t width;
        int32_t height;
    };
};

static_assert(offsetof(ObjectDrawSlot2::DrawObject, stream) == 0x00, "stream");
static_assert(offsetof(ObjectDrawSlot2::DrawObject, record) == 0x04, "record");
static_assert(offsetof(ObjectDrawSlot2::DrawObject, overlayStream) == 0x0C, "overlayStream");
static_assert(offsetof(ObjectDrawSlot2::DrawObject, overlayRow) == 0x10, "overlayRow");
static_assert(offsetof(ObjectDrawSlot2::DrawObject, tableA) == 0x14, "tableA");
static_assert(offsetof(ObjectDrawSlot2::DrawObject, tableB) == 0x15, "tableB");
static_assert(offsetof(ObjectDrawSlot2::DrawObject, tableC) == 0x16, "tableC");
static_assert(offsetof(ObjectDrawSlot2::DrawObject, shade) == 0x5C, "shade");
static_assert(offsetof(ObjectDrawSlot2::DrawObject, paletteIndex) == 0x2CB, "paletteIndex");

} /* namespace engine::gfxengine::objectdraw */

#endif
