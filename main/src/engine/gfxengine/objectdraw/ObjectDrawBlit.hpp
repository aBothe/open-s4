/*
 * ObjectDrawBlit.hpp - the run-length pixel writer that the software object draws of GfxEngine.dll share (the
 * loops of GfxEngine.dll 0x18C1EF70, ObjectDrawSlot2). One ObjectDrawBlit is one pass over one record: the state of the
 * listing's register loops (ebx = cols, ecx = acc, edx = ofs, edi = dst, esi = in) and the spill globals 0x18CB7Dxx,
 * which are members here. See ObjectDrawBlit.cpp for the states.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWBLIT_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWBLIT_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

class ObjectDrawBlit {
public:
    /* one state per label of the listing (the names are GUESSES from what the label does) */
    enum class State {
        ResetCols,    /* cols = 0, then RowStart */
        RowStart,     /* dst, acc and ofs of the row */
        Accumulate,   /* ofs += step */
        NoCols,
        SeekColumn,
        SeekControl,
        SeekSave,
        NextRow,
        RowFinish,
        RowEnd,
        Place,        /* dst += ofs * 2, then the clip tests of the new pixel */
        Column,       /* the next stream byte */
        Draw,         /* the write loop */
        SkipColumn,
        SkipCount,
        RunSkip,      /* control byte 0: skip the count */
        DitherSkip,   /* a colour column the dither mask drops: skip one column without reading the stream */
        Fill,         /* control byte 1 in the unclipped draw */
        FillClipped,  /* control byte 1 in the clipped draw */
        FillCount,
        FillPixels,
        Done          /* the end of the stream */
    };

    /* the pass parameters. clipped selects the clipped listing variants, dither the variant that drops colour columns */
    bool clipped;
    bool dither;
    int32_t ditherMask;        /* GfxEngine 0x18C337BC: a colour column is dropped when (mask & cols) != 0 */
    uint16_t *rowBuf;          /* the scaled source row: rowBuf[colour] is the pixel of a colour byte */
    int32_t srcCols;           /* the source columns of the record */
    int32_t step;              /* 16.16 step per source column */
    int32_t fracStart;         /* the accumulator a row starts with */
    int32_t pitch;             /* bytes per surface row */
    int32_t rowBytes;          /* the visible bytes of a row */
    int32_t clipMin;           /* the first byte a pixel may be written at (the Place test) */
    int32_t clipMax;           /* the first byte behind the pixels that are drawn (Place -> Done) */
    int32_t yLimit;            /* a clipped pixel left of clipMin + rowBytes is drawn only when yRow > yLimit */
    int32_t yRow;              /* the output row */
    int32_t cols;              /* source columns left in the row */
    int32_t acc;               /* high word: output pixels, low word: fraction (16.16) */
    int32_t ofs;               /* pixels the row is moved by */
    uint32_t dst;              /* the destination pixel */
    const uint8_t *in;         /* the stream */
    uint8_t colour;            /* the colour byte Draw writes */
    int32_t fillCount;         /* the columns of a clipped fill */
    uint32_t rowBase;          /* the first byte of the row above the first row (clipped passes move it per row) */
    int32_t rowMin;            /* clipped passes: the visible span of the current row */
    int32_t rowMax;

    /* saved values (listing 0x18CB7E28..0x18CB7E3C) */
    uint32_t savedDst;
    const uint8_t *savedIn;
    int32_t savedRowOfs;
    int32_t savedCols;
    int32_t savedAccOfs;
    int32_t savedAcc;

    /* draws the record: the states from ResetCols until Done */
    void Execute();
    /* the pixels one source column group moves the output by, and acc keeps the fraction */
    uint32_t Advance(int32_t n);
};

} /* namespace engine::gfxengine::objectdraw */

#endif
