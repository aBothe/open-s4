/*
 * ObjectDrawSlot3.hpp - the software object draw at GfxEngine.dll 0x18C17350 (six arguments, cdecl).
 * (listing 18C191F1..18C1D054) are in 17350groups/ObjectDrawSlot3_Groups.cpp. See 17350groups/NOTES.md for the
 * additions made to this copy.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT3_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT3_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

class ObjectDrawSlot3 {
public:
    struct GroupFrame;
    /* 0x18C17350 (cdecl, result in al) */
    static uint8_t CC_CDECL Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t queue, uint32_t queueCount);

    /* where the listing continues after the mode draw (the code it jumps to is not in this draw's range):
     *   Groups     = 18C191F1 (the group of info+0x20, the next part of the draw)
     *   Group220   = 18C19952 (the group of info+0x220; the mode-0 checks jump there and skip the info+0x20 group)
     *   SecondDraw = 18C1C8AC (the second draw from 0x18C76758; every group before it is skipped) */
    enum class ModeExit { Groups, Group220, SecondDraw };

    /* 0x18C17B42..0x18C191F0 (listing): the record draws that use the mode word info+0x5C (the info+0 record).
     * Writes only the surface; the 0x18CB7Dxx spill globals are Blit members. */
    static ModeExit DrawModeRecords(uint32_t info, int32_t x, int32_t y, const uint16_t *row,
                                    GroupFrame &frame);

    /* the blitter state of one record draw (the registers and 0x18CB7Dxx spill globals of the listing) */
    struct Blit {
        bool clipped;              /* the C form (per-pixel window rowMin..rowMax) or the U form (none) */
        bool dither;               /* the 0x18C337BC variant: a column whose cols AND mask is set advances, no pixel */
        uint16_t *rowBuf;          /* the scaled source row: rowBuf[colour] is the pixel of a colour byte */
        int32_t srcCols;           /* header word 0 (index into the size table) */
        int32_t step;              /* 16.16 step per source column */
        int32_t fracStart;         /* the accumulator a row starts with */
        int32_t pitch;             /* bytes per surface row */
        int32_t rowBytes;          /* the visible bytes of a row */
        int32_t clipMin;           /* first visible byte of the surface */
        int32_t clipMax;           /* first byte behind the visible surface */
        int32_t yRowLimit;         /* the C form draws a row when yRow > this (the mode draw sets it) */
        int32_t yRow;              /* the output row */
        int32_t cols;              /* source columns left in the row */
        int32_t acc;               /* high word: output pixels, low word: fraction (16.16) */
        int32_t ofs;               /* pixels the row is moved by */
        uint32_t dst;              /* the destination pixel */
        const uint8_t *in;         /* the stream */
        uint8_t colour;            /* the colour byte Draw writes */
        int32_t fillCount;         /* the columns of a clipped fill */
        uint32_t savedDst;
        const uint8_t *savedIn;
        int32_t savedRowOfs;
        int32_t savedCols;
        int32_t savedAccOfs;
        int32_t savedAcc;
        uint32_t rowBase;          /* the first byte of the row above */
        int32_t rowMin;            /* the visible span of the row (C form) */
        int32_t rowMax;

        void Execute();
        uint32_t Advance(int32_t n);
    };

    /* ADDED for the record groups (17350groups): the stack state the groups read, as the mode draw leaves it.
     * Every field is the value of the listing's stack slot at the point the groups are entered. */
    struct GroupFrame {
        uint32_t info;             /* ebp+0x14: the object block (pointer) */
        uint32_t shadeFactor;            /* ebp+8: the scale factor of PixelShade::Scale (slot value at entry) */
        int32_t x;                 /* ebp+0xC */
        int32_t y;                 /* ebp+0x10 */
        uint32_t row;              /* ebp-4: the scaled source row of the base draw */
        uint32_t queue;            /* ebp+0x18 at entry: the queue entry pointer (written at fixed offsets) */
        uint32_t queueCount;       /* ebp+0x1C at entry: pointer to the queue counter (signed compare with 0x1FF) */
        int32_t w0;                /* ebp-0x34: size index of the base record's width */
        int32_t w1;                /* ebp-0x2C: size index of the base record's height */
        int32_t left;              /* ebp-0x30: left in pixels */
        int32_t top;               /* ebp-0xC: top in pixels */
        int32_t left16;            /* ebp-0x10: left in 16.16 */
        int32_t top16;             /* ebp-0x14: top in 16.16 */
    };

    /* where the record groups start: Info20 = listing 18C191F1 (the +0x20 group, then the rest in order),
     * Info220 = listing 18C19952 (skips the +0x20 group and its queue write), Second = listing 18C1C8AC (the second
     * draw only). Every later group runs in order after the one it starts with. */
    enum class GroupStage { Info20, Info220, Second };

    /* the record groups 18C191F1..18C1D054; the caller returns 1 after it, as the listing does */
    static void DrawGroups(GroupStage from, const GroupFrame &frame);
};

} /* namespace engine::gfxengine::objectdraw */

#endif
