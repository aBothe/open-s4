/*
 * ObjectDrawHardwareSlot1.hpp - the hardware object draw at GfxEngine.dll 0x18C09F30 (table position 1, the second
 * entry of the seven object draws). It draws the record's first stream through the cached-picture helper
 * (ObjectDrawHardwareCachedPicture::Run, 0x18C0BCB0), and a second stream selected by the record's flag the same way.
 * See ObjectDrawHardwareSlot1.cpp.
 *
 * GUESS: the class name (slot 1 of the seven object draws, hardware variant).
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWARESLOT1_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWARESLOT1_HPP

#include <stdint.h>
#include "msvc6.h"
#include "engine/gfxengine/objectdraw/ObjectDrawProc.hpp"

namespace engine::gfxengine::objectdraw {

class ObjectDrawHardwareSlot1 {
public:
    /* 0x18C09F30 (cdecl): draws the record at info. Returns 0 when the record has no row buffer, else 1. */
    static uint8_t CC_CDECL Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth);

private:
    /* the record that the draw reads and writes (the info argument); the offsets are the original's */
    struct Record {
        uint32_t stream;            /* +0: the first draw's header (cleared by the draw) */
        uint32_t row;               /* +4: the row buffer, passed to the helper as its first argument */
        uint8_t unknown8[14];       /* +8: not read by this draw */
        uint8_t flag;               /* +0x16: index of the second draw's data (cleared by the draw) */
        uint8_t unknown17[0x2C8 - 0x17];
        uint8_t helperFlag;         /* +0x2C8: the fourth argument of the helper (GUESS: a per-object flag) */
    };

    static void DrawFirst(Record *rec, uint32_t stream, uint32_t shade, int32_t x, int32_t y);
    static void DrawSecond(Record *rec, uint32_t shade, int32_t x, int32_t y);
    /* the call of 0x18C0BCB0 with the twelve arguments of the listing (shadeFactor is the last pushed) */
    static void Invoke(uint32_t row, uint32_t stream, uint32_t shade, float sx, float sy, uint32_t helperFlag,
                       uint32_t a, uint32_t b, uint32_t scaled);
};

} /* namespace engine::gfxengine::objectdraw */

#endif
