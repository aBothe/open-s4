/*
 * LandscapeColourRamps.cpp - 0x18C27D30 (rebuilt). The original's fistp rounds with the current x87 control word, so
 * the instruction is used directly (llrintf may follow MXCSR instead).
 */
#include "s4.h"
#include "engine/gfxengine/LandscapeColourRamps.hpp"

namespace engine::gfxengine {

namespace {

// Origin (inferred): compiler-generated from ordinary C++: frame-based x87 with stack temporaries (fild, fmul, fadd,
// fstp dword), globals read directly, no MMX, no pushal.
// Float to int: fistp under the process control word 0x0C7F that WinMain sets (24-bit precision, RC chop), so the
// conversion truncates. The DLL imports no _ftol (checked).
// Part of 0x18C27D30 (the colour ramp fill); range below.
// Original 0x18C27D30-0x18C27ECB, 98 instructions: range only, listing not repeated here.
inline uint32_t Round(float value)
{
    long long result;
    __asm__ volatile("fistpll %0" : "=m"(result) : "t"(value) : "st");
    return static_cast<uint32_t>(result);
}

/* the colour of three rounded channels; the original ors 0xFFFFFF00 into red before the shifts (alpha 0xFF) */
inline uint32_t Pack(float red, float green, float blue)
{
    uint32_t colour = (Round(red) | 0xFFFFFF00u) << 8;
    colour = (colour | Round(green)) << 8;
    return colour | Round(blue);
}

} /* namespace */

void LandscapeColourRamps::Fill()
{
    float red = 71.0f;
    float green = 48.0f;
    float blue = 23.0f;
    for (int i = 14; i >= 8; i--) {
        ramp44[i] = Pack(red * 0.00390625f * 255.0f, green * 0.00390625f * 255.0f, blue * 0.00390625f * 255.0f);
        blue -= 8.875f;
        if (blue < 0.0f)
            blue = 0.0f;
        green -= 8.875f;
        if (green < 0.0f)
            green = 0.0f;
        red -= 8.875f;
        if (red < 0.0f)
            red = 0.0f;
    }
    ramp44[7] = 0xFF000000u; /* +0x60 down to +0x40 */
    for (int i = 6; i >= 0; i--)
        ramp44[i] = 0xFF000000u;
    ramp04[15] = 0xFF000000u;
    for (int i = 14; i >= 8; i--)
        ramp04[i] = 0xFFFFFFFFu;
    ramp04[7] = 0xFFFFFFFFu;
    ramp04[6] = 0xFFA5A5A5u;
    ramp04[5] = 0xFF666666u;
    ramp04[4] = 0xFF3F3F3Fu;
    ramp04[3] = 0xFF232323u;
    ramp04[2] = 0xFF161616u;
    ramp04[1] = 0xFF0A0A0Au;
    ramp04[0] = 0xFF000000u;
    colour00 = Pack(0.28f * 255.0f, 0.144f * 255.0f, 0.288f * 255.0f);
}

void CC_THISCALL S4R_LandscapeColourRamps_Fill(LandscapeColourRamps *self)
{
    self->Fill();
}

/* 0x18C15C70 (rebuilt): thiscall, three stack arguments. The callers of 0x18C12xxx set ecx to 0x18C76B98 (this) before
 * each call and read ecx only after writing it; the original keeps ecx, the rebuilt call may use it. */
uint32_t LandscapeColourRamps::Lookup(uint32_t flag, uint32_t lowBits, uint32_t nextBits) const
{
    const uint32_t index = nextBits + 8u * ((flag << 7) + lowBits);
    const uint8_t *table = reinterpret_cast<const uint8_t *>(this) + kLookupTable;
    return *reinterpret_cast<const uint32_t *>(table + 8u * index) & 0xFFu;
}

} // namespace engine::gfxengine
