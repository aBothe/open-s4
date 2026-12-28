/*
 * ObjectDrawSlot6.hpp - the software object draw at GfxEngine.dll 0x18C16B70 (slot 6 of the ObjectProcs table).
 * See ObjectDrawSlot6.cpp for the stream format and the states.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT6_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT6_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

class ObjectDrawSlot6 {
public:
    /* 0x18C16B70 (cdecl, result in al: 1, or 0 when the source row is missing) */
    static uint8_t CC_CDECL Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t recordSlot, uint32_t unusedSixth);

    /* one state per label of the listing (the names are GUESSES from what the label does) */
    enum class State {
        ResetCols,    /* 18C16DA0 / 18C17072: cols = 0, then RowStart */
        RowStart,     /* 18C16DA2 / 18C17074: dst, acc and ofs of the row */
        Accumulate,   /* 18C16DB4 / 18C1708C: ofs += step */
        NoCols,       /* 18C16D6C / 18C1703E */
        SeekColumn,   /* 18C16D8E / 18C17060 */
        SeekControl,  /* 18C16D7F / 18C17051 */
        SeekSave,     /* 18C16D98 / 18C1706A */
        NextRow,      /* 18C16DBC / 18C1708E */
        RowFinish,    /* 18C16DDC / 18C170E4 */
        RowEnd,       /* 18C16E02 / 18C17110 */
        Place,        /* 18C16E46 / 18C17154 */
        Column,       /* 18C16E5D / 18C17177 */
        Draw,         /* 18C16E71 / 18C1717E (the write loop) */
        SkipColumn,   /* 18C16ECA / 18C17240 */
        SkipCount,    /* 18C16EB6 / 18C1722C */
        RunSkip,      /* 18C16EDA / 18C17250 */
        Fill,         /* 18C16F07: control byte 1 in the unclipped draw */
        FillClipped,  /* 18C1727D: control byte 1 in the clipped draw */
        FillCount,    /* 18C172A2 */
        FillPixels,   /* 18C172B1 */
        Done          /* 18C16F84 / 18C17344 (the end of the stream: result 1) */
    };

    /* the state of one draw: the registers of the listing (ebx = cols, ecx = acc, edx = ofs, edi = dst, esi = in) and
     * the spill globals 0x18CB7Dxx, which are members here. clipped selects the 18C16F8E variant. */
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
