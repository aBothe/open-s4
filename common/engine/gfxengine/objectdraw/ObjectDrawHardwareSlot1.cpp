/*
 * ObjectDrawHardwareSlot1.cpp - the hardware object draw of GfxEngine.dll at 0x18C09F30 (see ObjectDrawHardwareSlot1.hpp).
 * Listing: scratchpad lst\18c09f30.asm (nops removed). Names are GUESSES.
 *
 * What it does:
 *   The record's row (+4) must be set, else the draw returns 0. The first stream (+0) is cleared and, when it was set,
 *   drawn: the header (u16 A, u16 B, u16 X, u16 Y, u8 flags, the word at +10, the codes from +12) gives a position
 *   sx = x - X * scale and sy = y - Y * scale (floats, x and y are the arguments shifted right by 16, the scale is the
 *   global 0x18C39060). A half-size draw (flags 0x10) halves the step (0x18C76318) and the scale first, and halves the
 *   table sizes A and B; both are restored at the end. When the window test passes, 0x18C0BCB0 gets the draw.
 *   Then the second stream: when the record's flag (+0x16) is set and the second palette 0x18C76758 is set, the flag is
 *   cleared, the stream is 0x18C7631C[flag], and the same test and call run with the unscaled values and the table
 *   sizes unshifted.
 */
#include <stdint.h>
#include <string.h>
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareCachedPicture.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawGlobals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot1Globals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot1.hpp"

namespace engine::gfxengine::objectdraw {
namespace {

typedef ObjectDrawHardwareSlot1Globals G;

inline uint8_t Load8(uint32_t address) { return *reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(address)); }
inline uint16_t Load16(uint32_t address) { return *reinterpret_cast<const uint16_t *>(static_cast<uintptr_t>(address)); }

/* fild offset; fmul scale; fisubr origin: origin - offset * scale. Each FPU step is rounded to float32 (24 bits, truncation):
 * the product, then the difference (fstp), as the listing computes the x and y positions. */
inline float OffsetPosition(int32_t origin, int32_t offset, float scale)
{
    const float product = static_cast<float>(static_cast<double>(offset) * static_cast<double>(scale));
    return static_cast<float>(static_cast<double>(origin) - static_cast<double>(product));
}

/* fild a; fadd b; ficomp limit: the sum is rounded to float32; true when a + b < limit, or unordered (the listing's C0 test) */
inline bool SumBelowInt(int32_t a, float b, int32_t limit)
{
    const float sum = static_cast<float>(static_cast<double>(a) + static_cast<double>(b));
    return !(static_cast<double>(sum) >= static_cast<double>(limit));
}

/* fild a; fadd b; fcomp limit (a float32): the sum is rounded to float32; true when a + b < limit, or unordered */
inline bool SumBelowFloat(int32_t a, float b, float limit)
{
    const float sum = static_cast<float>(static_cast<double>(a) + static_cast<double>(b));
    return !(static_cast<double>(sum) >= static_cast<double>(limit));
}

/* the head test of both draws: the position against the clip rectangle, the far edges of the sizes. The clip compares
 * are exact in double (an int32 and a float32 both fit). */
inline bool Visible(int32_t width, int32_t height, float sx, float sy)
{
    if ((double)ObjectDrawGlobals::ClipRight() < (double)sx)
        return false;
    if ((double)ObjectDrawGlobals::ClipBottom() < (double)sy)
        return false;
    if (SumBelowInt(width, sx, ObjectDrawGlobals::ClipLeft()))
        return false;
    if (SumBelowFloat(height, sy, G::HeightFloor()))
        return false;
    return true;
}

} /* namespace */

void ObjectDrawHardwareSlot1::Invoke(uint32_t row, uint32_t stream, uint32_t shade, float sx, float sy,
                                     uint32_t helperFlag, uint32_t a, uint32_t b, uint32_t scaled)
{
    uint32_t sxBits, syBits;
    memcpy(&sxBits, &sx, 4);
    memcpy(&syBits, &sy, 4);
    /* the listing's pushes, last to first: row, stream+12, the word at +10, helperFlag, a, b, sx, sy (read back from
     * the argument slots that the positions were stored in), 0, shade * 0x10101 (built with shl/add), scaled, 0 */
    engine::gfxengine::objectdraw::ObjectDrawHardwareCachedPicture::Run(row, stream + 12u, Load16(stream + 10u), helperFlag, a, b, sxBits, syBits, 0u,
                                   shade * 0x10101u, scaled, 0u);
}

void ObjectDrawHardwareSlot1::DrawFirst(Record *rec, uint32_t stream, uint32_t shade, int32_t x, int32_t y)
{
    const uint16_t a = Load16(stream);
    const uint16_t b = Load16(stream + 2u);
    const uint16_t offsetX = Load16(stream + 4u);
    const uint16_t offsetY = Load16(stream + 6u);
    const bool scaled = (Load8(stream + 8u) & 0x10) != 0;

    /* a half-size draw halves the step and the scale; the listing restores both on every path after the checks */
    int32_t *step = ObjectDrawGlobals::Step();
    const int32_t savedStep = *step;
    const float savedScale = ObjectDrawGlobals::OffsetScale();
    if (scaled) {
        *step = savedStep >> 1;
        ObjectDrawGlobals::OffsetScale() = savedScale * G::HalfFactor();
    }

    const float scale = ObjectDrawGlobals::OffsetScale();
    const float sx = OffsetPosition(x >> 16, offsetX, scale);
    const float sy = OffsetPosition(y >> 16, offsetY, scale);
    int32_t width = ObjectDrawGlobals::Sizes()[a];
    int32_t height = ObjectDrawGlobals::Sizes()[b];
    if (scaled) {
        width >>= 1;
        height >>= 1;
    }

    if (Visible(width, height, sx, sy))
        Invoke(rec->row, stream, shade, sx, sy, rec->helperFlag, a, b, scaled ? 1u : 0u);

    *step = savedStep;
    ObjectDrawGlobals::OffsetScale() = savedScale;
}

void ObjectDrawHardwareSlot1::DrawSecond(Record *rec, uint32_t shade, int32_t x, int32_t y)
{
    if (rec->flag == 0)
        return;
    const uint32_t palette = (uint32_t)(uintptr_t)ObjectDrawGlobals::RawSourceRow();
    if (palette == 0)
        return;
    const uint32_t stream = (uint32_t)reinterpret_cast<uintptr_t>(ObjectDrawGlobals::SecondRecord(rec->flag));
    rec->flag = 0;

    const uint16_t a = Load16(stream);
    const uint16_t b = Load16(stream + 2u);
    const uint16_t offsetX = Load16(stream + 4u);
    const uint16_t offsetY = Load16(stream + 6u);

    const float scale = ObjectDrawGlobals::OffsetScale();
    const float sx = OffsetPosition(x >> 16, offsetX, scale);
    const float sy = OffsetPosition(y >> 16, offsetY, scale);
    const int32_t width = ObjectDrawGlobals::Sizes()[a];
    const int32_t height = ObjectDrawGlobals::Sizes()[b];

    if (Visible(width, height, sx, sy))
        Invoke(palette, stream, shade, sx, sy, rec->helperFlag, a, b, 0u);
}

uint8_t CC_CDECL ObjectDrawHardwareSlot1::Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth)
{
    (void)unusedFifth;
    (void)unusedSixth;
    Record *rec = reinterpret_cast<Record *>(static_cast<uintptr_t>(info));
    if (rec->row == 0)
        return 0;

    const uint32_t stream = rec->stream;
    rec->stream = 0;
    if (stream != 0)
        DrawFirst(rec, stream, shadeFactor, x, y);
    DrawSecond(rec, shadeFactor, x, y);
    return 1;
}

} /* namespace engine::gfxengine::objectdraw */
