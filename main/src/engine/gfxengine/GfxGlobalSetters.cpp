/*
 * GfxGlobalSetters.cpp - 0x18C08C10, 0x18C09F10, 0x18C0D120 and 0x18C0C5A0 (rebuilt).
 */
#include "s4.h"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxGlobalSetters.hpp"

namespace engine::gfxengine {

namespace {
/* the float scale that all three products use (0x18C31138) */
float Scale()
{
    return GAME_VAR(float, 0x18C31138);
}
} /* namespace */

uint32_t GfxGlobalSetters::ProductLow32(float a, float b)
{
    int64_t result;
    __asm__ volatile("flds %[a]\n\t"
                     "fmuls %[b]\n\t"
                     "fistpll %[r]"
                     : [r] "=m"(result)
                     : [a] "m"(a), [b] "m"(b)
                     : "st");
    return uint32_t(result);
}

void GfxGlobalSetters::Scaled40B80()
{
    GAME_VAR(uint32_t, 0x18C40B80) = ProductLow32(GAME_VAR(float, 0x18C335F8), Scale());
}

void GfxGlobalSetters::Scaled40EA4()
{
    GAME_VAR(uint32_t, 0x18C40EA4) = ProductLow32(GAME_VAR(float, 0x18C33660), Scale());
}

void GfxGlobalSetters::Scaled65EC4()
{
    GAME_VAR(uint32_t, 0x18C65EC4) = ProductLow32(GAME_VAR(float, 0x18C336D0), Scale());
}

uint32_t GfxGlobalSetters::Store665AC(uint32_t value)
{
    GAME_VAR(uint32_t, 0x18C665AC) = value;
    return 1;
}

void CC_CDECL S4R_GfxGlobalSetters_Scaled40B80()
{
    GfxGlobalSetters::Scaled40B80();
}

void CC_CDECL S4R_GfxGlobalSetters_Scaled40EA4()
{
    GfxGlobalSetters::Scaled40EA4();
}

void CC_CDECL S4R_GfxGlobalSetters_Scaled65EC4()
{
    GfxGlobalSetters::Scaled65EC4();
}

uint32_t CC_STDCALL S4R_GfxGlobalSetters_Store665AC(uint32_t value, uint32_t unused1, uint32_t unused2)
{
    (void)unused1;
    (void)unused2;
    return GfxGlobalSetters::Store665AC(value);
}

} // namespace engine::gfxengine
