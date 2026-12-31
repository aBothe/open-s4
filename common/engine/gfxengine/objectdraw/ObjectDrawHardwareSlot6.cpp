/*
 * ObjectDrawHardwareSlot6.cpp - GfxEngine.dll 0x18C09110, a hardware object draw (table position 6).
 *
 * GUESS: the names of the draw and of its values. What the listing does:
 *  - the source row is SourceRowOf(info) (NULL: result 0); the record is RecordOf(recordSlot, info) (NULL: result 1).
 *  - header words 0 and 1 are the source columns and rows; words 2 and 3 are offsets, scaled with ScaleRound (fistp
 *    qword). left = (x - ScaleRound(word2)) >> 16 and top = (y - ScaleRound(word3)) >> 16, both integers.
 *  - four integer tests return 1 before the call: left > ClipRight; top > ClipBottom;
 *    left + (Sizes()[word0] >> 1) < ClipLeft; top + (Sizes()[word1] >> 1) < 0 (the halves are the listing's sar 1).
 *  - otherwise the helper 0x18C0BCB0 draws the picture with the row, the stream (record + 12), word 5, 0x20, the sizes
 *    of the record, the left and top as float bits, and shadeFactor replicated into the three colour bytes (shadeFactor * 0x10101), and 8.
 *  - the result is 1.
 */
#include <stdint.h>
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareCachedPicture.hpp"
#include "msvc6.h"
#include "engine/gfxengine/objectdraw/ObjectDrawGlobals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot6.hpp"

namespace engine::gfxengine::objectdraw {
namespace {

/* 32-bit add as the listing does it (wraps, no trap) */
int32_t Add32(int32_t a, int32_t b)
{
    return (int32_t)((uint32_t)a + (uint32_t)b);
}

/* fild value; fmuls scale; fistp qword: the product is rounded to float (24 bits, truncation: the FPU's mode), then to an
 * integer by fistp (the current mode); the low dword is the result */
int32_t ScaleRound(int32_t value, const float &scale)
{
    const float product = static_cast<float>(static_cast<double>(value) * static_cast<double>(scale));
    const int64_t rounded = __builtin_llrint(static_cast<double>(product));
    return static_cast<int32_t>(rounded);
}

/* fild of an integer, fstp dword: the float bits that the listing passes on */
uint32_t FloatBitsOf(int32_t value)
{
    return __builtin_bit_cast(uint32_t, static_cast<float>(value));
}

} /* namespace */

uint8_t CC_CDECL ObjectDrawHardwareSlot6::Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t recordSlot, uint32_t unusedSixth)
{
    (void)unusedSixth;
    uint16_t *const row = ObjectDrawGlobals::SourceRowOf(info);
    if (row == NULL)
        return 0;
    const uint8_t *record = ObjectDrawGlobals::RecordOf(recordSlot, info);
    if (record == NULL)
        return 1;

    const uint16_t *words = (const uint16_t *)record;
    const int32_t srcCols = words[0];
    const int32_t srcRows = words[1];
    const float &scale = ObjectDrawGlobals::OffsetScale();
    const int32_t left = Add32(x, -ScaleRound(words[2], scale)) >> 16;
    const int32_t top = Add32(y, -ScaleRound(words[3], scale)) >> 16;

    /* the four tests of the listing: signed compares, and the sizes halved by sar 1 */
    if (left > ObjectDrawGlobals::ClipRight())
        return 1;
    if (top > ObjectDrawGlobals::ClipBottom())
        return 1;
    const int32_t *sizes = ObjectDrawGlobals::Sizes();
    if (Add32(left, sizes[srcCols] >> 1) < ObjectDrawGlobals::ClipLeft())
        return 1;
    if (Add32(top, sizes[srcRows] >> 1) < 0)
        return 1;

    engine::gfxengine::objectdraw::ObjectDrawHardwareCachedPicture::Run((uint32_t)(uintptr_t)row, (uint32_t)(uintptr_t)(record + 12),
                                         words[5], 0x20, (uint32_t)srcCols, (uint32_t)srcRows,
                                         FloatBitsOf(left), FloatBitsOf(top), 0, shadeFactor * 0x10101u, 0, 8);
    return 1;
}

} /* namespace engine::gfxengine::objectdraw */
