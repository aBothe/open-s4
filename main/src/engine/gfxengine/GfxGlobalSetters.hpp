/*
 * GfxGlobalSetters.hpp - small setters of GfxEngine.dll globals (image base 0x18C00000) that have no owning class yet.
 *
 * GUESS: the class name groups the four setters of this batch; their globals have no owner in the sources yet, so each
 * member is named after its address (the same rule as GfxTable40ED8). Scaled* store an int32 of a product of two floats.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXGLOBALSETTERS_HPP
#define S4R_ENGINE_GFXENGINE_GFXGLOBALSETTERS_HPP

#include "msvc6.h"

namespace engine::gfxengine {

class GfxGlobalSetters {
public:
    /* 0x18C08C10 (cdecl, ret 0): 0x18C40B80 = (int32)(float[0x18C335F8] * float[0x18C31138]) */
    static void Scaled40B80();
    /* 0x18C09F10 (cdecl, ret 0): 0x18C40EA4 = (int32)(float[0x18C33660] * float[0x18C31138]) */
    static void Scaled40EA4();
    /* 0x18C0D120 (cdecl, ret 0): 0x18C65EC4 = (int32)(float[0x18C336D0] * float[0x18C31138]) */
    static void Scaled65EC4();
    /* 0x18C0C5A0 (stdcall, ret 0xc): stores the first argument in 0x18C665AC and returns 1 */
    static uint32_t Store665AC(uint32_t value);

private:
    /* the int32 of the product as fld; fmul; fistp qword leaves it (round to nearest), its low dword */
    static uint32_t ProductLow32(float a, float b);
};

/* hook entries (the original conventions), installed by GfxEngineHooks.cpp */
void CC_CDECL S4R_GfxGlobalSetters_Scaled40B80();
void CC_CDECL S4R_GfxGlobalSetters_Scaled40EA4();
void CC_CDECL S4R_GfxGlobalSetters_Scaled65EC4();
uint32_t CC_STDCALL S4R_GfxGlobalSetters_Store665AC(uint32_t value, uint32_t unused1, uint32_t unused2);

} // namespace engine::gfxengine

#endif
