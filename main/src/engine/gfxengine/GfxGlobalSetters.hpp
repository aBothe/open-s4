/*
 * GfxGlobalSetters.hpp - small setters of GfxEngine.dll globals (image base 0x18C00000) that have no owning class yet.
 *
 * GUESS: the class name groups the four setters of this batch; their globals have no owner in the sources yet, so each
 * member is named after its address (the same rule as GfxTable40ED8). Scaled* store an int32 of a product of two floats.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXGLOBALSETTERS_HPP
#define S4R_ENGINE_GFXENGINE_GFXGLOBALSETTERS_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

class GfxGlobalSetters {
public:
    /* 0x18C01930 (cdecl, ret 0): 0x18C3AF40 = (int32)(float[0x18C310D0] * float[0x18C31138]) */
    static void Scaled3AF40();
    /* 0x18C08C10 (cdecl, ret 0): 0x18C40B80 = (int32)(float[0x18C335F8] * float[0x18C31138]) */
    static void Scaled40B80();
    /* 0x18C09F10 (cdecl, ret 0): 0x18C40EA4 = (int32)(float[0x18C33660] * float[0x18C31138]) */
    static void Scaled40EA4();
    /* 0x18C0D120 (cdecl, ret 0): 0x18C65EC4 = (int32)(float[0x18C336D0] * float[0x18C31138]) */
    static void Scaled65EC4();
    /* 0x18C11B60 (cdecl, ret 0): 0x18C6D14C = (int32)(float[0x18C33738] * float[0x18C31138]) */
    static void Scaled6D14C();
    /* 0x18C15C50 (cdecl, ret 0): 0x18C7545C = (int32)(float[0x18C337B8] * float[0x18C31138]) */
    static void Scaled7545C();
    /* 0x18C255F0 (cdecl, ret 0): 0x18CA07F4 = (int32)(float[0x18C33974] * float[0x18C31138]); returns that value in eax */
    static uint32_t ScaledCA07F4();
    /* 0x18C0C5A0 (stdcall, ret 0xc): stores the first argument in 0x18C665AC and returns 1 */
    static uint32_t Store665AC(uint32_t value);

    /* the int32 globals the setters store (named after their addresses; the meaning is not known yet) */
    static uint32_t &Global3AF40() { static uint32_t value = {}; return value; }
    static uint32_t &Global40B80() { static uint32_t value = {}; return value; }
    static uint32_t &Global40EA4() { static uint32_t value = {}; return value; }
    static uint32_t &Global65EC4() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_guiFill) + 0x164)); }
    static uint32_t &Global6D14C() { return GAME_VAR(uint32_t, GFX_ADDR(S4R_scaled6D14C)); }
    static uint32_t &Global7545C() { return GAME_VAR(uint32_t, GFX_ADDR(S4R_scaled7545C)); }
    static uint32_t &GlobalCA07F4() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_scrollState) + 0x10)); }
    /* the float constants the setters multiply with the scale (named after their addresses) */
    static const float &Factor310D0() { return constants::kScale165; }
    static const float &Factor335F8() { return constants::kScale165; }
    static const float &Factor33660() { return constants::kScale165; }
    static const float &Factor336D0() { return constants::kScale165; }
    static const float &Factor33738() { return constants::kScale165; }
    static const float &Factor337B8() { return constants::kScale165; }

private:
    /* the int32 of the product as fld; fmul; fistp qword leaves it (round to nearest), its low dword */
    static uint32_t ProductLow32(float a, float b);
};

/* hook entries (the original conventions), installed by GfxEngineHooks.cpp */
void CC_CDECL S4R_GfxGlobalSetters_Scaled3AF40();
void CC_CDECL S4R_GfxGlobalSetters_Scaled40B80();
void CC_CDECL S4R_GfxGlobalSetters_Scaled40EA4();
void CC_CDECL S4R_GfxGlobalSetters_Scaled65EC4();
void CC_CDECL S4R_GfxGlobalSetters_Scaled6D14C();
void CC_CDECL S4R_GfxGlobalSetters_Scaled7545C();
uint32_t CC_CDECL S4R_GfxGlobalSetters_ScaledCA07F4();
uint32_t CC_STDCALL S4R_GfxGlobalSetters_Store665AC(uint32_t value, uint32_t unused1, uint32_t unused2);

} // namespace engine::gfxengine

#endif
