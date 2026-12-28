/*
 * ObjectDrawSlot5.hpp - the software object draw at GfxEngine.dll 0x18C22550 (slot 5 of the ObjectProcs table).
 * See ObjectDrawSlot5.cpp for what differs from the slot 4 draw (ObjectDrawSlot4) and for the stream format.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT5_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT5_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

class ObjectDrawSlot5 {
public:
    /* 0x18C22550 (cdecl, result in al: 1, or 0 when the raw source row is missing) */
    static uint8_t CC_CDECL Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth);

    /* one state per label of the listing (the names are GUESSES from what the label does); the addresses are the
     * clipped / unclipped copy of the label in 18C22550 (the same body as the slot 4 draw, shifted by the header) */
    enum class State {
        ResetCols,    /* 18C22754 / 18C22A26: cols = 0, then RowStart */
        RowStart,     /* 18C22756 / 18C22A28: dst, acc and ofs of the row */
        Accumulate,   /* 18C22768 / 18C22A3A: ofs += step */
        NoCols,       /* 18C22720 / 18C229F2 */
        SeekColumn,   /* 18C22742 / 18C22A14 */
        SeekControl,  /* 18C22733 / 18C22A05 */
        SeekSave,     /* 18C2274C / 18C22A1E */
        NextRow,      /* 18C22770 / 18C22A42 */
        RowFinish,    /* 18C2278A / 18C22A98 */
        RowEnd,       /* 18C227B6 / 18C22AC4 */
        Place,        /* 18C227FA / 18C22B08 */
        Column,       /* 18C22811 / 18C22B2B */
        Draw,         /* 18C22825 / 18C22B43 (the write loop) */
        SkipColumn,   /* 18C2287E / 18C22BF4 */
        SkipCount,    /* 18C2286A / 18C22BE0 */
        RunSkip,      /* 18C2288E / 18C22C04 */
        Fill,         /* 18C228BB: control byte 1 in the unclipped draw */
        FillClipped,  /* 18C22C31: control byte 1 in the clipped draw */
        FillCount,    /* 18C22C56 */
        FillPixels,   /* 18C22C65 */
        Done          /* 18C22938 / 18C22CF8 (the end of the stream: result 1) */
    };

    /* the state of one draw: the registers of the listing (ebx = cols, ecx = acc, edx = ofs, edi = dst, esi = in) and
     * the spill globals 0x18CB7Dxx, which are members here. clipped selects the second body of the listing. */
    struct Blit {
        bool clipped;
        uint16_t *rowBuf;          /* the source row: rowBuf[colour] is the pixel of a colour byte */
        int32_t srcCols;           /* header word 0: the source columns of the record */
        int32_t step;              /* 16.16 step per source column */
        int32_t fracStart;         /* the accumulator a row starts with */
        int32_t pitch;             /* bytes per surface row */
        int32_t rowBytes;          /* the visible bytes of a row */
        int32_t clipMin;           /* first visible byte of the surface */
        int32_t clipMax;           /* first byte behind the visible surface */
        int32_t yRow;              /* the output row */
        int32_t cols;              /* source columns left in the row */
        int32_t acc;               /* high word: output pixels, low word: fraction (16.16) */
        int32_t ofs;               /* pixels the row is moved by */
        uint32_t dst;              /* the destination pixel */
        const uint8_t *in;         /* the stream */
        uint8_t colour;            /* the colour byte Draw writes */
        int32_t fillCount;         /* the columns of a clipped fill */

        /* saved values (listing 0x18CB7E28..0x18CB7E3C) */
        uint32_t savedDst;
        const uint8_t *savedIn;
        int32_t savedRowOfs;
        int32_t savedCols;
        int32_t savedAccOfs;
        int32_t savedAcc;
        /* clipped draw only: the first byte of the row, and its visible span */
        uint32_t rowBase;
        int32_t rowMin;
        int32_t rowMax;

        void Execute();
        uint32_t Advance(int32_t n);
    };
};

} /* namespace engine::gfxengine::objectdraw */

#endif
