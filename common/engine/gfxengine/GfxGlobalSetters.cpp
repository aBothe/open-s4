/*
 * GfxGlobalSetters.cpp - 0x18C08C10, 0x18C09F10, 0x18C0D120, 0x18C11B60, 0x18C15C50 and 0x18C0C5A0 (rebuilt).
 */
#include <math.h>
#include "engine/GfxEngineHost.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxGlobalSetters.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"
#include "engine/gfxengine/GfxCursorState.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"

namespace engine::gfxengine {

namespace {
/* the float scale that all three products use (0x18C31138) */
float Scale()
{
    return MapViewGeometry::ScaleBase();
}
} /* namespace */

// Origin (inferred): compiler-generated: a few x87 operations on stack arguments and globals, plain ret (no MMX, no
// pushal).
// Float to int: fistp under the control word of GfxStaticInit::Run (0x027F: 53-bit precision, round to nearest), since
// these setters are reached from Run only; the product stays double and llrint rounds to nearest under Run's MXCSR.
// The DLL imports no _ftol (checked).
// The product of the float argument and the constant 0x18C31138. Listing for 0x18C08C10; the same shape is at
// 0x18C09F10, 0x18C0D120, 0x18C11B60, 0x18C15C50 and 0x18C0C5A0 (not listed here).
// Original 0x18C08C10-0x18C08C50, 28 instructions:
//   18C08C10  sub esp, 8
//   18C08C13  fld dword ptr [0x18c335f8]           ; x87: float move
//   18C08C19  fmul dword ptr [0x18c31138]          ; x87: arithmetic
//   18C08C1F  fistp qword ptr [esp]                ; x87: float to int, rounded by the control word
//   18C08C23  mov eax, dword ptr [esp]
//   18C08C27  mov dword ptr [0x18c40b80], eax
//   18C08C2C  add esp, 8
//   18C08C2F  ret
//   18C08C30  jmp 0x18c08c40
//   18C08C35  nop
//   18C08C36  nop
//   18C08C37  nop
//   18C08C38  nop
//   18C08C39  nop
//   18C08C3A  nop
//   18C08C3B  nop
//   18C08C3C  nop
//   18C08C3D  nop
//   18C08C3E  nop
//   18C08C3F  nop
//   18C08C40  mov ecx, 0x18c40ed8
//   18C08C45  jmp 0x18c04ef0
//   18C08C4A  nop
//   18C08C4B  nop
//   18C08C4C  nop
//   18C08C4D  nop
//   18C08C4E  nop
//   18C08C4F  nop
uint32_t GfxGlobalSetters::ProductLow32(float a, float b)
{
    /* flds a; fmuls b; fistpll: the exact product of two floats, rounded to nearest by fistp (llrint) */
    const double product = static_cast<double>(a) * static_cast<double>(b);
    const int64_t result = llrint(product);
    return uint32_t(result);
}

void GfxGlobalSetters::Scaled3AF40()
{
    Global3AF40() = ProductLow32(Factor310D0(), Scale());
}

void GfxGlobalSetters::Scaled40B80()
{
    Global40B80() = ProductLow32(Factor335F8(), Scale());
}

void GfxGlobalSetters::Scaled40EA4()
{
    Global40EA4() = ProductLow32(Factor33660(), Scale());
}

void GfxGlobalSetters::Scaled65EC4()
{
    Global65EC4() = ProductLow32(Factor336D0(), Scale());
}

void GfxGlobalSetters::Scaled6D14C()
{
    Global6D14C() = ProductLow32(Factor33738(), Scale());
}

void GfxGlobalSetters::Scaled7545C()
{
    Global7545C() = ProductLow32(Factor337B8(), Scale());
}

uint32_t GfxGlobalSetters::ScaledCA07F4()
{
    const uint32_t value = ProductLow32(landscape::ColumnFactor(), Scale());
    GlobalCA07F4() = value;
    return value;
}

uint32_t GfxGlobalSetters::Store665AC(uint32_t value)
{
    GfxCursorState::Instance() = value;
    return 1;
}

void CC_CDECL S4R_GfxGlobalSetters_Scaled3AF40()
{
    GfxGlobalSetters::Scaled3AF40();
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

void CC_CDECL S4R_GfxGlobalSetters_Scaled6D14C()
{
    GfxGlobalSetters::Scaled6D14C();
}

void CC_CDECL S4R_GfxGlobalSetters_Scaled7545C()
{
    GfxGlobalSetters::Scaled7545C();
}

uint32_t CC_CDECL S4R_GfxGlobalSetters_ScaledCA07F4()
{
    return GfxGlobalSetters::ScaledCA07F4();
}

uint32_t CC_STDCALL S4R_GfxGlobalSetters_Store665AC(uint32_t value, uint32_t unused1, uint32_t unused2)
{
    (void)unused1;
    (void)unused2;
    return GfxGlobalSetters::Store665AC(value);
}

} // namespace engine::gfxengine
