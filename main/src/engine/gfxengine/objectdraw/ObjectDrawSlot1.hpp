/*
 * ObjectDrawSlot1.hpp - the software object draw at GfxEngine.dll 0x18C1D060: a record holds a stream of run-length
 * coded pixel rows; the draw scales it by the zoom and blits it into the surface (see ObjectDrawSlot1.cpp).
 *
 * GUESS: the class name (slot 1 of the seven object draws).
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT1_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT1_HPP

#include <stdint.h>
#include "msvc6.h"
#include "engine/gfxengine/objectdraw/ObjectDrawProc.hpp"

namespace engine::gfxengine::objectdraw {

class ObjectDrawSlot1 {
public:
    /* 0x18C1D060 (cdecl): draws the record at info. Returns 0 when the record has no row buffer, else 1. */
    static uint8_t CC_CDECL Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth);

private:
    /* the record that the draw reads and writes (the info argument); the offsets are the original's */
    struct Record {
        uint32_t stream;     /* +0: the first draw's header (cleared by the draw) */
        uint32_t row;        /* +4: 256-pixel row; PixelShade::Scale replaces it with the scaled row */
        uint8_t unknown8[14]; /* +8: not read by this draw */
        uint8_t flag;        /* +0x16: index of the second draw's data (cleared by the draw) */
    };

    /* the inputs of one blit of the run-length rows */
    struct Job {
        int32_t sy;        /* the first output row */
        int32_t rowLen;    /* the header's index A: source pixels per source row */
        int32_t height;    /* H: the table value of the header's B (halved for a half-size draw) */
        int32_t width;     /* W: the table value of the header's A (halved for a half-size draw) */
        int32_t sx;        /* the first output column */
        int32_t step;      /* the horizontal and vertical step, 16.16 */
        uint32_t stream;   /* the first code of the rows */
        uint32_t palette;  /* the 256 pixels the codes index */
    };

    /* the state of the row loop: one entry per place of the original's code */
    enum class Step {
        RowStart, RowKeep, Adds, SkipRow, Code, SkipCount, SkipEnd, OutRow, Partial, Emit,
        LeftSkip, Left01, LeftWin, Code2, Pixel, Trans, Shadow, Done
    };

    static void DrawFirst(uint32_t stream, int32_t x, int32_t y, const Record *rec);
    static void DrawSecond(int32_t x, int32_t y, Record *rec);
    /* kClip: the clipped variant (per-row window and the extra edge tests) */
    template <bool kClip>
    static void RunRows(const Job &job);
};

} /* namespace engine::gfxengine::objectdraw */

#endif
