/*
 * ObjectDrawHardwareSlot4.cpp - GfxEngine.dll 0x18C0A2C0, a hardware object draw (table position 4).
 *
 * GUESS: the names of the draw and of its values. What the listing does:
 *  - the source row is the global 0x18C66540 (NULL: result 0); the record is Record(info) (NULL: result 1).
 *  - header words 0 and 1 are the source columns and rows (sizes index); words 2 and 3 are offsets, turned into
 *    floats as (position >> 16) - word * OffsetScale (x87: fild, fmul, fsubp, fstp dword). They are the left and top.
 *  - four float tests return 1 before the call: left > ClipRight; top > ClipBottom; ClipLeft > left + width;
 *    top + height < 0.0 (the width and height are Sizes()[word0] and Sizes()[word1]).
 *  - otherwise the helper 0x18C0BCB0 draws the picture with the row, the stream (record + 12), word 5, 0x20, the sizes
 *    of the record, the float left and top, and shadeFactor replicated into the three colour bytes (shadeFactor * 0x10101).
 *  - the result is 1.
 */
#include "engine/gfxengine/GfxConstants.hpp"
#include <stdint.h>
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareCachedPicture.hpp"
#include "msvc6.h"
#include "engine/gfxengine/objectdraw/ObjectDrawGlobals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot4.hpp"

namespace engine::gfxengine::objectdraw {
namespace {

/* fild position; fild offset; fmul scale; fsubp st(1), st: position - offset * scale, stored as a float (fstp dword).
 * Each FPU step is rounded to float (24 bits, truncation): the product, then the difference. */
float OffsetFloat(int32_t position, int32_t offset, const float &scale)
{
    const float product = static_cast<float>(static_cast<double>(offset) * static_cast<double>(scale));
    return static_cast<float>(static_cast<double>(position) - static_cast<double>(product));
}

/* fild a; fcomp b (float); fnstsw; test C0 (0x100): a < b, or unordered */
bool IsBelow(int32_t a, float b)
{
    return !(static_cast<double>(a) >= static_cast<double>(b));
}

/* fild a; fadd b (float); fild c; fcompp: c is compared with a + b. The listing passes on C0 or C3 (c <= a + b, or
 * unordered), which is "not a + b < c". */
bool SumNotBelowInt(int32_t a, float b, int32_t c)
{
    const float sum = static_cast<float>(static_cast<double>(a) + static_cast<double>(b));
    return !(static_cast<double>(sum) < static_cast<double>(c));
}

/* fild a; fadd b (float); fcomp c (float): true when a + b < c, or unordered (the listing's C0 test) */
bool SumBelowFloat(int32_t a, float b, float c)
{
    const float sum = static_cast<float>(static_cast<double>(a) + static_cast<double>(b));
    return !(static_cast<double>(sum) >= static_cast<double>(c));
}

/* the float bits of a value that is passed on as a dword argument */
uint32_t FloatBits(float value)
{
    uint32_t bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    return bits;
}

} /* namespace */

uint8_t CC_CDECL ObjectDrawHardwareSlot4::Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth)
{
    (void)unusedFifth;
    (void)unusedSixth;
    uint16_t *const row = ObjectDrawGlobals::SourceRow();
    if (row == NULL)
        return 0;
    const uint8_t *record = ObjectDrawGlobals::Record(info);
    if (record == NULL)
        return 1;

    const uint16_t *words = (const uint16_t *)record;
    const int32_t srcCols = words[0];
    const int32_t srcRows = words[1];
    const float &scale = ObjectDrawGlobals::OffsetScale();
    const float left = OffsetFloat(x >> 16, words[2], scale);
    const float top = OffsetFloat(y >> 16, words[3], scale);

    /* the four tests of the listing (fcomp / fcompp followed by test ah, 1 / 0x41 and a jump to the result 1) */
    if (IsBelow(ObjectDrawGlobals::ClipRight(), left))     /* ClipRight < left */
        return 1;
    if (IsBelow(ObjectDrawGlobals::ClipBottom(), top))     /* ClipBottom < top */
        return 1;
    const int32_t *sizes = ObjectDrawGlobals::Sizes();
    if (!SumNotBelowInt(sizes[srcCols], left, ObjectDrawGlobals::ClipLeft()))  /* ClipLeft > left + width */
        return 1;
    const float &zero = constants::kZero;                           /* 0.0 */
    if (SumBelowFloat(sizes[srcRows], top, zero))                /* top + height < 0.0 */
        return 1;

    engine::gfxengine::objectdraw::ObjectDrawHardwareCachedPicture::Run((uint32_t)(uintptr_t)row, (uint32_t)(uintptr_t)(record + 12),
                                         words[5], 0x20, (uint32_t)srcCols, (uint32_t)srcRows, FloatBits(left),
                                         FloatBits(top), 0, shadeFactor * 0x10101u, 0, 0);
    return 1;
}

} /* namespace engine::gfxengine::objectdraw */
