/*
 * SoftwareTriangle_ColourConstants.cpp - the colour constants of the software triangle, GfxEngine.dll 0x18C2E810.
 *
 * Original (cdecl, one stack argument; pushal/popal around the body, so every register is kept):
 *   if (format == 0x555) copy the qwords [0x18CB8030], [0x18CB8038], [0x18CB8040], [0x18CB8048]
 *                        to [0x18CB8010], [0x18CB8018], [0x18CB8020], [0x18CB8028];
 *   if (format == 0x565) copy the qwords [0x18CB8050], [0x18CB8058], [0x18CB8060], [0x18CB8068] to the same four places;
 *   call 0x18C2FE1C (the x87 control word, not rebuilt: it is pushal-wrapped and keeps every register).
 * The copies are fld qword / fstp qword pairs; a copy of the 64 bits gives the same value (the constants are not NaNs).
 */
#include "msvc6.h"
#include "engine/gfxengine/landscape/SoftwareTriangle.hpp"

namespace engine::gfxengine::landscape {

/* 0x18C2E810 (rebuilt): cdecl, one stack argument */
void SoftwareTriangle::SetColourConstants(uint32_t format)
{
    if (format == 0x555) {
        SoftwareTriangle::MaskLow() = SoftwareTriangle::Format555Low();
        SoftwareTriangle::Multiplier() = SoftwareTriangle::Format555Multiplier();
        SoftwareTriangle::MaskHigh() = SoftwareTriangle::Format555High();
        SoftwareTriangle::ShiftCount() = SoftwareTriangle::Format555Shift();
    }
    if (format == 0x565) {
        SoftwareTriangle::MaskLow() = SoftwareTriangle::Format565Low();
        SoftwareTriangle::Multiplier() = SoftwareTriangle::Format565Multiplier();
        SoftwareTriangle::MaskHigh() = SoftwareTriangle::Format565High();
        SoftwareTriangle::ShiftCount() = SoftwareTriangle::Format565Shift();
    }
    /* the original 0x18C2FE1C: not rebuilt, pushal-wrapped (keeps every register) */
    ((void(CC_CDECL *)())0x18C2FE1C)();
    S4R_NO_TAIL_JUMP();
}

} // namespace engine::gfxengine::landscape
