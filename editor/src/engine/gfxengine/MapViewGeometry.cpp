/*
 * MapViewGeometry.cpp - 0x18C068D0 (rebuilt): the cell scale of the map view.
 */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"

namespace engine::gfxengine {

// Origin (inferred): compiler-generated: a few x87 operations on stack arguments and globals, plain ret (no MMX, no
// pushal).
// Float to int: fistp under the process control word 0x0C7F that WinMain sets (24-bit precision, RC chop), so the
// conversion truncates. The DLL imports no _ftol (checked).
// Original 0x18C068D0: fld 1.65 (0x18C333F0), fmul the scale (0x18C31138), fistp qword; listing below.
// Original 0x18C068D0-0x18C0690F, 19 instructions:
//   18C068D0  sub esp, 8
//   18C068D3  fld dword ptr [0x18c333f0]           ; x87: float move
//   18C068D9  fmul dword ptr [0x18c31138]          ; x87: arithmetic
//   18C068DF  fistp qword ptr [esp]                ; x87: float to int, rounded by the control word
//   18C068E3  mov eax, dword ptr [esp]
//   18C068E7  mov dword ptr [0x18c40938], eax
//   18C068EC  add esp, 8
//   18C068EF  ret
//   18C068F0  mov ecx, dword ptr [esp + 0xc]
//   18C068F4  mov eax, dword ptr [esp + 4]
//   18C068F8  mov edx, dword ptr [esp + 8]
//   18C068FC  sub ecx, eax
//   18C068FE  mov eax, dword ptr [esp + 0x10]
//   18C06902  sub eax, edx
//   18C06904  mov edx, ecx
//   18C06906  imul eax, eax
//   18C06909  imul edx, ecx
//   18C0690C  add eax, edx
//   18C0690E  ret
uint32_t MapViewGeometry::UpdateCellScreenScale()
{
    /* fld [0x18C333F0] (1.65); fmul [0x18C31138]; fistp qword: the product is not rounded to a float first, so the
     * x87 product is taken as the original takes it */
    int64_t scaled;
    __asm__ volatile("flds %[a]\n\t"
                     "fmuls %[b]\n\t"
                     "fistpll %[r]"
                     : [r] "=m"(scaled)
                     : [a] "m"(MapViewGeometry::ScreenScaleFactor()), [b] "m"(ScaleBase())
                     : "st");
    const uint32_t low = uint32_t(scaled);
    CellScreenScale() = int32_t(low);
    return low;
}

uint32_t CC_CDECL S4R_MapViewGeometry_UpdateCellScreenScale()
{
    return MapViewGeometry::UpdateCellScreenScale();
}

} // namespace engine::gfxengine
