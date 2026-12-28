/*
 * ObjectDrawHardwareSlot0.hpp - the hardware object draw at GfxEngine.dll 0x18C08C50 (table position 0 of the object
 * draws at 0x18C7673C). See ObjectDrawHardwareSlot0.cpp for the branches.
 *
 * It copies the record's 0x180-byte block and two palette blocks into the scratch blocks, computes the two float
 * offsets of the stream header, and (when the extents allow it) hands the picture to ObjectDrawCacheEntry::Run
 * (0x18C0AC40). Then it appends the three queues (flags +0x16, +0x14, +0x15) like the software draw does.
 * The names are GUESSES.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWARESLOT0_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWARESLOT0_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

class ObjectDrawHardwareSlot0 {
public:
    /* 0x18C08C50 (cdecl, result in al: 1, or 0 when the info block has no data). the fifth and sixth arguments are not read. */
    static uint8_t CC_CDECL Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth);

private:
    /* the info block the caller passes; only these fields are read or written */
    struct Info {
        uint32_t stream;        /* +0x00: the RLE stream of the object; taken and cleared by a draw */
        uint32_t data;          /* +0x04: the data block: 0x180 bytes are copied, and palette rows are taken from it */
        uint8_t reserved08[0x0C];
        uint8_t listBFlag;      /* +0x14: nonzero = a list B entry (the record index) */
        uint8_t listCFlag;      /* +0x15: nonzero = a list C entry */
        uint8_t listAFlag;      /* +0x16: nonzero = a list A entry */
        uint8_t reserved17[0x2CB - 0x17];
        uint8_t palette;        /* +0x2CB: the palette index of the draw */
    };

    /* (pos - units * ScaleFactor) as a float: fild, fild, fmul, fsubp, fstp (the listing's float offsets) */
    static float Offset(int32_t pos, int32_t units);
    /* (extent + offset) < bound, compared with the x87 flags of the listing (int bound) */
    static bool SumBelowInt(int32_t extent, float offset, int32_t bound);
    /* (extent + offset) < bound, compared with the x87 flags of the listing (float bound) */
    static bool SumBelowFloat(int32_t extent, float offset, float bound);
    /* fld; fistp qword: the low dword of the value rounded by the FPU control word */
    static int32_t RoundLow(float value);

    /* the three queues written after a draw: list A (flag +0x16), list B (+0x14), list C (+0x15) */
    static void QueueA(Info *s, int32_t x, int32_t y);
    static void QueueB(Info *s, int32_t x, int32_t y);
    static void QueueC(Info *s, int32_t x, int32_t y);
};

} /* namespace engine::gfxengine::objectdraw */

#endif
