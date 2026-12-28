/*
 * ObjectDrawHardwareSlot2.hpp - the hardware object draw at GfxEngine.dll 0x18C0A3E0 (table position 2 of the object
 * draws, GfxHardwareState::ObjectProcs()[2]). See ObjectDrawHardwareSlot2.cpp for the branches and the arguments it
 * passes to the blit 0x18C0B5C0 and the cached-picture helper 0x18C0BCB0.
 *
 * The names of the object block and of its fields are GUESSES; the offsets are the ones the listing uses.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWARESLOT2_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWARESLOT2_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

class ObjectDrawHardwareSlot2 {
public:
    /* 0x18C0A3E0 (cdecl, six stack arguments, result in al: 1, or 0 when the object has no main record or the
     * sizes of the header are out of range). the fifth and sixth arguments are not read. */
    static uint8_t CC_CDECL Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth);

    /* the object block the draw reads (the info argument). Addresses are stored as dwords, as the listing reads them. */
    struct Info {
        uint32_t stream;            /* 0x00: the main stream record (pointer; cleared by the draw) */
        uint32_t record;            /* 0x04: the main record (copied and palette rows taken from it; NULL: result 0) */
        uint8_t unknown08[0x0C - 0x08];
        uint32_t overlayStream;     /* 0x0C: the overlay record (pointer; cleared by the draw when it is drawn) */
        uint32_t overlayRow;        /* 0x10: the 16-bit source row of the overlay blit */
        uint8_t tableA;             /* 0x14: index of a table record (cleared by the draw when nonzero) */
        uint8_t tableB;             /* 0x15: index of a table record (cleared by the draw when nonzero) */
        uint8_t tableC;             /* 0x16: index of a table record (cleared by the draw when nonzero) */
        uint8_t unknown17[0x58 - 0x17];
        uint32_t second;            /* 0x58: the second record pointer; the header is read from the larger of it and stream */
        uint32_t recordFlagWord;    /* 0x5C: the record flag is this dword >> 8; the draw clears the dword */
        uint8_t unknown60[0x70 - 0x60];
        int32_t anchorX;            /* 0x70: x of the object's anchor (GUESS) */
        int32_t anchorY;            /* 0x74: y of the object's anchor (GUESS) */
        uint8_t unknown78[0x2CB - 0x78];
        uint8_t paletteIndex;       /* 0x2CB: row of the palette copies */
    };
};

static_assert(offsetof(ObjectDrawHardwareSlot2::Info, stream) == 0x00, "stream");
static_assert(offsetof(ObjectDrawHardwareSlot2::Info, record) == 0x04, "record");
static_assert(offsetof(ObjectDrawHardwareSlot2::Info, overlayStream) == 0x0C, "overlayStream");
static_assert(offsetof(ObjectDrawHardwareSlot2::Info, overlayRow) == 0x10, "overlayRow");
static_assert(offsetof(ObjectDrawHardwareSlot2::Info, tableA) == 0x14, "tableA");
static_assert(offsetof(ObjectDrawHardwareSlot2::Info, tableB) == 0x15, "tableB");
static_assert(offsetof(ObjectDrawHardwareSlot2::Info, tableC) == 0x16, "tableC");
static_assert(offsetof(ObjectDrawHardwareSlot2::Info, second) == 0x58, "second");
static_assert(offsetof(ObjectDrawHardwareSlot2::Info, recordFlagWord) == 0x5C, "recordFlagWord");
static_assert(offsetof(ObjectDrawHardwareSlot2::Info, anchorX) == 0x70, "anchorX");
static_assert(offsetof(ObjectDrawHardwareSlot2::Info, anchorY) == 0x74, "anchorY");
static_assert(offsetof(ObjectDrawHardwareSlot2::Info, paletteIndex) == 0x2CB, "paletteIndex");

} /* namespace engine::gfxengine::objectdraw */

#endif
