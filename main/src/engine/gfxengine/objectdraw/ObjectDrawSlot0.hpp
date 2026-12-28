/*
 * ObjectDrawSlot0.hpp - the software object draw at GfxEngine.dll 0x18C160A0 (proc slot 0 of GfxHardwareState::ObjectProcs).
 * See ObjectDrawSlot0.cpp for the stream format.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT0_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT0_HPP

#include "game/cheats/PlayerManacoptersFlag.hpp"
#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

class ObjectDrawSlot0 {
public:
    /* 0x18C160A0 (cdecl, result in al: 1, or 0 when the info block has no data). the fifth and sixth arguments are not read. */
    static uint8_t CC_CDECL Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth);

#if S4R_PLAYER_MANACOPTERS
    /* queues the selection mark that the info block names at +0x16 (if any) and clears it; for draws that queue none */
    static void QueueSelectionMark(void *info, int32_t x, int32_t y)
    {
        QueueA(static_cast<Info *>(info), x, y); /* the mark */
        QueueB(static_cast<Info *>(info), x, y); /* the health in its middle */
    }
#endif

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

    /* the state that the row blitters share: the scaled row, the stream after the header and the origin */
    struct Blit {
        const uint16_t *row;    /* the scaled row (256 pixels) */
        const uint8_t *stream;  /* the rows, behind the 8-byte header */
        int32_t xs;
        int32_t ys;
        int32_t units;          /* b0: source units per row (also the extent index of the horizontal extent) */
        int32_t t0;             /* extent table[b0] */
        int32_t t1;             /* extent table[b1] */
        int32_t step;           /* the horizontal step (PixelStep) */
        uint32_t acc0;          /* InitialAccumulator */
    };

    /* the blitters: the clipped one is used when the origin is left of the surface or the row runs past its right edge */
    static void BlitUnclipped(const Blit &b);
    static void BlitClipped(const Blit &b);

    /* the three queues written after a draw: list A (flag +0x16), list B (+0x14), list C (+0x15) */
    static void QueueA(Info *s, int32_t x, int32_t y);
    static void QueueB(Info *s, int32_t x, int32_t y);
    static void QueueC(Info *s, int32_t x, int32_t y);

    /* fild; fmul dword; fistp qword: the low dword of value * ScaleFactor, rounded by the FPU control word */
    static int32_t ScaleRound(int32_t value);
    /* add cx, ax: the low 16 bits of acc are added to, the high 16 bits stay */
    static uint32_t AddLow16(uint32_t acc, uint32_t value);
    /* the pixels a run advances: (acc + 0x10000 + value) >> 16, as an unsigned shift */
    static int32_t PixelsOf(uint32_t acc, uint32_t value);
    /* the sign flag after an add or sub (jl/js) */
    static bool Negative(uint32_t value);
};

} /* namespace engine::gfxengine::objectdraw */

#endif
