/*
 * HeightLiftTable.cpp - 0x18C06D30 and 0x18C06D70 of GfxEngine.dll.
 */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/HeightLiftTable.hpp"
#include "engine/gfxengine/CameraViewState.hpp"

namespace engine::gfxengine {

// Origin (inferred): compiler-generated: a few x87 operations on stack arguments and globals, plain ret (no MMX, no
// pushal).
// Float to int: fistp under the process control word 0x0C7F that WinMain sets (24-bit precision, RC chop), so the
// conversion truncates. The DLL imports no _ftol (checked).
// Original 0x18C06D30 and 0x18C06D70 (the two lift tables); listings below.
// Original 0x18C06D30-0x18C06D6C, 16 instructions:
//   18C06D30  sub esp, 0xc
//   18C06D33  mov dword ptr [esp], 0
//   18C06D3B  mov eax, 0x18c74c5c
//   18C06D40  fild dword ptr [esp]                 ; x87: int to float
//   18C06D44  add eax, 4
//   18C06D47  fmul dword ptr [0x18c39060]          ; x87: arithmetic
//   18C06D4D  fistp qword ptr [esp + 4]            ; x87: float to int, rounded by the control word
//   18C06D51  mov ecx, dword ptr [esp + 4]
//   18C06D55  mov dword ptr [eax - 4], ecx
//   18C06D58  mov ecx, dword ptr [esp]
//   18C06D5C  inc ecx
//   18C06D5D  cmp eax, 0x18c7545c
//   18C06D62  mov dword ptr [esp], ecx
//   18C06D66  jl 0x18c06d40
//   18C06D68  add esp, 0xc
//   18C06D6B  ret
// Original 0x18C06D70-0x18C06DAC, 16 instructions:
//   18C06D70  sub esp, 0xc
//   18C06D73  mov dword ptr [esp], 0
//   18C06D7B  mov eax, 0x18c7423c
//   18C06D80  fild dword ptr [esp]                 ; x87: int to float
//   18C06D84  add eax, 4
//   18C06D87  fmul dword ptr [0x18c39064]          ; x87: arithmetic
//   18C06D8D  fistp qword ptr [esp + 4]            ; x87: float to int, rounded by the control word
//   18C06D91  mov ecx, dword ptr [esp + 4]
//   18C06D95  mov dword ptr [eax - 4], ecx
//   18C06D98  mov ecx, dword ptr [esp]
//   18C06D9C  inc ecx
//   18C06D9D  cmp eax, 0x18c74a3c
//   18C06DA2  mov dword ptr [esp], ecx
//   18C06DA6  jl 0x18c06d80
//   18C06DA8  add esp, 0xc
//   18C06DAB  ret
void HeightLiftTable::Fill(int32_t *table, const float &scale)
{
    for (int32_t i = 0; i < kEntries; ++i) {
        int64_t lift;
        /* fild; fmul dword; fistp qword, as the original: fistp rounds as the current control word says */
        __asm__ volatile("fildl  %[i]\n\t"
                         "fmuls  %[scale]\n\t"
                         "fistpll %[lift]\n\t"
                         : [lift] "=m"(lift)
                         : [i] "m"(i), [scale] "m"(scale)
                         : "st");
        table[i] = static_cast<int32_t>(lift);
    }
}

void HeightLiftTable::FillMain() { Fill(Main(), CameraViewState::TriangleScale()); }

void HeightLiftTable::FillCamera() { Fill(Camera(), CameraViewState::CameraTriangleScale()); }

} /* namespace engine::gfxengine */
