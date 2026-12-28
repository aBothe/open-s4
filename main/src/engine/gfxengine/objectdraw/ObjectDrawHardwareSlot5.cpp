/*
 * ObjectDrawHardwareSlot5.cpp - GfxEngine.dll 0x18C0AB30, a hardware object draw (table position 5).
 *
 * GUESS: the names of the draw and of its values. What the listing does:
 *  - the source row is the unscaled global 0x18C76758 (NULL: result 0); the record is SecondRecord(info) (NULL: result 1).
 *  - header words 0 and 1 are the source columns and rows; words 2 and 3 are turned into the floats left and top
 *    (position >> 16) - word * OffsetScale, as in the software draws (x87: fild, fmul, fsubp, fstp dword).
 *  - four float tests return 1 before the call (the same four as the slot 4 draw).
 *  - otherwise the helper 0x18C0BCB0 draws the picture with the row, the stream (record + 12), word 5, 0x40, the sizes
 *    of the record, the float left and top, and the constant 0xFFFFFF in the tenth argument. shadeFactor is not read.
 *  - the result is 1.
 */
#include "engine/gfxengine/GfxConstants.hpp"
#include <stdint.h>
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareCachedPicture.hpp"
#include "msvc6.h"
#include "engine/gfxengine/objectdraw/ObjectDrawGlobals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot5.hpp"

namespace engine::gfxengine::objectdraw {
namespace {

/* fild position; fild offset; fmul scale; fsubp st(1): position - offset * scale, stored as a float (fstp dword) */
float OffsetFloat(int32_t position, int32_t offset, const float &scale)
{
    float result;
    __asm__ __volatile__("fildl  %[p]\n\t"
                         "fildl  %[o]\n\t"
                         "fmuls  %[s]\n\t"
                         ".byte 0xDE, 0xE9\n\t" /* fsubp st(1), st: st(1) = st(1) - st(0), pop */
                         "fstps  %[r]\n\t"
                         : [r] "=m"(result)
                         : [p] "m"(position), [o] "m"(offset), [s] "m"(scale)
                         : "st", "st(1)", "memory");
    return result;
}

/* fild a; fcomp b (float): the status word; C0 (0x100 in ah) is set when a < b */
uint16_t CompareIntWithFloat(int32_t a, float b)
{
    uint16_t status;
    __asm__ __volatile__("fildl  %[a]\n\t"
                         "fcomps %[b]\n\t"
                         "fnstsw %[s]\n\t"
                         : [s] "=m"(status)
                         : [a] "m"(a), [b] "m"(b)
                         : "st", "memory");
    return status;
}

/* fild a; fadd b (float); fild c; fcompp: the status word of c against a + b; C0 is set when c < a + b, C3 when equal */
uint16_t CompareSumWithInt(int32_t a, float b, int32_t c)
{
    uint16_t status;
    __asm__ __volatile__("fildl  %[a]\n\t"
                         "fadds  %[b]\n\t"
                         "fildl  %[c]\n\t"
                         "fcompp\n\t"
                         "fnstsw %[s]\n\t"
                         : [s] "=m"(status)
                         : [a] "m"(a), [b] "m"(b), [c] "m"(c)
                         : "st", "st(1)", "memory");
    return status;
}

/* fild a; fadd b (float); fcomp c (float): the status word of a + b against c; C0 is set when a + b < c */
uint16_t CompareSumWithFloat(int32_t a, float b, float c)
{
    uint16_t status;
    __asm__ __volatile__("fildl  %[a]\n\t"
                         "fadds  %[b]\n\t"
                         "fcomps %[c]\n\t"
                         "fnstsw %[s]\n\t"
                         : [s] "=m"(status)
                         : [a] "m"(a), [b] "m"(b), [c] "m"(c)
                         : "st", "memory");
    return status;
}

/* the float bits of a value that is passed on as a dword argument */
uint32_t FloatBits(float value)
{
    uint32_t bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    return bits;
}

} /* namespace */

uint8_t CC_CDECL ObjectDrawHardwareSlot5::Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth)
{
    (void)shadeFactor;
    (void)unusedFifth;
    (void)unusedSixth;
    uint16_t *const row = ObjectDrawGlobals::RawSourceRow();
    if (row == NULL)
        return 0;
    const uint8_t *record = ObjectDrawGlobals::SecondRecord(info);
    if (record == NULL)
        return 1;

    const uint16_t *words = (const uint16_t *)record;
    const int32_t srcCols = words[0];
    const int32_t srcRows = words[1];
    const float &scale = ObjectDrawGlobals::OffsetScale();
    const float left = OffsetFloat(x >> 16, words[2], scale);
    const float top = OffsetFloat(y >> 16, words[3], scale);

    /* the four tests of the listing (fcomp / fcompp followed by test ah, 1 / 0x41 and a jump to the result 1) */
    if (CompareIntWithFloat(ObjectDrawGlobals::ClipRight(), left) & 0x100)     /* ClipRight < left */
        return 1;
    if (CompareIntWithFloat(ObjectDrawGlobals::ClipBottom(), top) & 0x100)     /* ClipBottom < top */
        return 1;
    const int32_t *sizes = ObjectDrawGlobals::Sizes();
    if ((CompareSumWithInt(sizes[srcCols], left, ObjectDrawGlobals::ClipLeft()) & 0x4100) == 0)  /* ClipLeft > left + width */
        return 1;
    const float &zero = constants::kZero;                           /* 0.0 */
    if (CompareSumWithFloat(sizes[srcRows], top, zero) & 0x100)                /* top + height < 0.0 */
        return 1;

    engine::gfxengine::objectdraw::ObjectDrawHardwareCachedPicture::Run((uint32_t)(uintptr_t)row, (uint32_t)(uintptr_t)(record + 12),
                                         words[5], 0x40, (uint32_t)srcCols, (uint32_t)srcRows, FloatBits(left),
                                         FloatBits(top), 0, 0xFFFFFFu, 0, 0);
    return 1;
}

} /* namespace engine::gfxengine::objectdraw */
