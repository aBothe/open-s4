/*
 * ObjectDrawSlot4.hpp - the software object draw at GfxEngine.dll 0x18C1E790 (slot 4 of the ObjectProcs table).
 * See ObjectDrawSlot4.cpp for the stream format and the states.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT4_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT4_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

class ObjectDrawSlot4 {
public:
    /* 0x18C1E790 (cdecl, result in al: 1, or 0 when the source row is missing) */
    static uint8_t CC_CDECL Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth);

    /* one state per label of the listing (the names are GUESSES from what the label does) */
    enum class State {
        ResetCols,    /* 18C1E9B5 / 18C1EC87: cols = 0, then RowStart */
        RowStart,     /* 18C1E9B7 / 18C1EC89: dst, acc and ofs of the row */
        Accumulate,   /* 18C1E9C9 / 18C1ECA1: ofs += step */
        NoCols,       /* 18C1E981 / 18C1EC53 */
        SeekColumn,   /* 18C1E9A3 / 18C1EC75 */
        SeekControl,  /* 18C1E994 / 18C1EC66 */
        SeekSave,     /* 18C1E9AD / 18C1EC7F */
        NextRow,      /* 18C1E9D1 / 18C1ECA3 */
        RowFinish,    /* 18C1E9F1 / 18C1ECF9 */
        RowEnd,       /* 18C1EA17 / 18C1ED25 */
        Place,        /* 18C1EA5B / 18C1ED69 */
        Column,       /* 18C1EA72 / 18C1ED8C */
        Draw,         /* 18C1EA86 / 18C1ED93 (the write loop) */
        SkipColumn,   /* 18C1EADF / 18C1EE55 */
        SkipCount,    /* 18C1EACB / 18C1EE41 */
        RunSkip,      /* 18C1EAEF / 18C1EE65 */
        Fill,         /* 18C1EB1C: control byte 1 in the unclipped draw */
        FillClipped,  /* 18C1EE92: control byte 1 in the clipped draw */
        FillCount,    /* 18C1EEB7 */
        FillPixels,   /* 18C1EEC6 */
        Done          /* 18C1EB99 / 18C1EF59 (the end of the stream: result 1) */
    };

    /* the state of one draw: the registers of the listing (ebx = cols, ecx = acc, edx = ofs, edi = dst, esi = in) and
     * the spill globals 0x18CB7Dxx, which are members here. clipped selects the 18C1EBA3 variant. */
    struct Blit {
        bool clipped;
        uint16_t *rowBuf;          /* the scaled source row: rowBuf[colour] is the pixel of a colour byte */
        int32_t srcCols;           /* header word 0: the source columns of the record */
        int32_t step;              /* 16.16 step per source column */
        int32_t fracStart;         /* the accumulator a row starts with */
        int32_t pitch;             /* bytes per surface row */
        int32_t rowBytes;          /* the visible bytes of a row */
        int32_t clipMin;           /* first visible byte of the surface */
        int32_t clipMax;           /* first byte behind the visible surface */
        int32_t yRow;              /* the output row */
        int32_t cols;              /* source columns left in the row */
        int32_t acc;              /* high word: output pixels, low word: fraction (16.16) */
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
