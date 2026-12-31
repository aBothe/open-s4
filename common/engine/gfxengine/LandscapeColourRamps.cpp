/*
 * LandscapeColourRamps.cpp - 0x18C27D30 (rebuilt). Fill is reached from GfxStaticInit::Run, which runs the original's
 * initializers under x87 0x027F (53 bits, round to nearest) and MXCSR nearest: the steps stay double, the fistp is llrint.
 */
#include "engine/GfxEngineHost.hpp"
#include "engine/gfxengine/LandscapeColourRamps.hpp"

namespace engine::gfxengine {

namespace {

// Origin (inferred): compiler-generated from ordinary C++: frame-based x87 with stack temporaries (fild, fmul, fadd,
// fstp dword), globals read directly, no MMX, no pushal.
// Float to int: fistp under the editor's control word (53-bit precision, round to nearest; GfxStaticInit runs Fill under it).
// Part of 0x18C27D30 (the colour ramp fill); range below.
// Original 0x18C27D30-0x18C27ECB, 98 instructions: range only, listing not repeated here.
/* fistpll (x87 st0, round to nearest under the process's control word): the float widens exactly to double */
inline uint32_t Round(double value)
{
    return static_cast<uint32_t>(__builtin_llrint(value));
}

/* the colour of three rounded channels; the original ors 0xFFFFFF00 into red before the shifts (alpha 0xFF) */
inline uint32_t Pack(double red, double green, double blue)
{
    uint32_t colour = (Round(red) | 0xFFFFFF00u) << 8;
    colour = (colour | Round(green)) << 8;
    return colour | Round(blue);
}

} /* namespace */

void LandscapeColourRamps::Fill()
{
    /* every step is a double (53 bits): the products of a float and 255 need more than 24 bits */
    double red = 71.0;
    double green = 48.0;
    double blue = 23.0;
    for (int i = 14; i >= 8; i--) {
        ramp44[i] = Pack(red * 0.00390625 * 255.0, green * 0.00390625 * 255.0, blue * 0.00390625 * 255.0);
        blue -= 8.875;
        if (blue < 0.0)
            blue = 0.0;
        green -= 8.875;
        if (green < 0.0)
            green = 0.0;
        red -= 8.875;
        if (red < 0.0)
            red = 0.0;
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
    colour00 = Pack(static_cast<double>(0.28f) * 255.0, static_cast<double>(0.144f) * 255.0, static_cast<double>(0.288f) * 255.0);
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
    return (&shadeTable.entry[0][8][0][0])[index].diffuse & 0xFFu;
}

} // namespace engine::gfxengine
