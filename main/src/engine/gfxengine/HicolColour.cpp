/*
 * HicolColour.cpp - see HicolColour.hpp.
 */
#include "engine/gfxengine/HicolColour.hpp"
#include "engine/gfxengine/DeviceQueries.hpp"

namespace engine::gfxengine {

/* one channel: fild v; fmul k; fistp qword; the low word of the result (mov ax, word ptr [esp]). The fistp rounds with
 * the control word of the process, as the original does. */
// Origin (inferred): compiler-generated from ordinary C++: frame-based x87 with stack temporaries (fild, fmul, fadd,
// fstp dword), globals read directly, no MMX, no pushal.
// Float to int: fistp under the process control word 0x0C7F that WinMain sets (24-bit precision, RC chop), so the
// conversion truncates. The DLL imports no _ftol (checked).
// The channel product of 0x18C06B60 (ConvertRgbToHicol); listing below.
// Original 0x18C06B60-0x18C06BF5, 38 instructions:
//   18C06B60  fild dword ptr [esp + 4]             ; x87: int to float
//   18C06B64  mov eax, dword ptr [0x18c39024]
//   18C06B69  sub esp, 8
//   18C06B6C  cmp eax, 1
//   18C06B6F  fmul dword ptr [0x18c331a4]          ; x87: arithmetic
//   18C06B75  jne 0x18c06bb6
//   18C06B77  fistp qword ptr [esp]                ; x87: float to int, rounded by the control word
//   18C06B7B  mov ax, word ptr [esp]
//   18C06B80  shl eax, 5
//   18C06B83  fild dword ptr [esp + 0x10]          ; x87: int to float
//   18C06B87  fmul dword ptr [0x18c331a4]          ; x87: arithmetic
//   18C06B8D  fistp qword ptr [esp]                ; x87: float to int, rounded by the control word
//   18C06B91  mov cx, word ptr [esp]
//   18C06B96  add eax, ecx
//   18C06B98  shl eax, 5
//   18C06B9B  fild dword ptr [esp + 0x14]          ; x87: int to float
//   18C06B9F  fmul dword ptr [0x18c331a4]          ; x87: arithmetic
//   18C06BA5  fistp qword ptr [esp]                ; x87: float to int, rounded by the control word
//   18C06BA9  mov dx, word ptr [esp]
//   18C06BAE  add eax, edx
//   18C06BB0  add esp, 8
//   18C06BB3  ret 0xc
//   18C06BB6  fistp qword ptr [esp]                ; x87: float to int, rounded by the control word
//   18C06BBA  mov ax, word ptr [esp]
//   18C06BBF  shl eax, 6
//   18C06BC2  fild dword ptr [esp + 0x10]          ; x87: int to float
//   18C06BC6  fmul dword ptr [0x18c331a0]          ; x87: arithmetic
//   18C06BCC  fistp qword ptr [esp]                ; x87: float to int, rounded by the control word
//   18C06BD0  mov cx, word ptr [esp]
//   18C06BD5  add eax, ecx
//   18C06BD7  shl eax, 5
//   18C06BDA  fild dword ptr [esp + 0x14]          ; x87: int to float
//   18C06BDE  fmul dword ptr [0x18c331a4]          ; x87: arithmetic
//   18C06BE4  fistp qword ptr [esp]                ; x87: float to int, rounded by the control word
//   18C06BE8  mov dx, word ptr [esp]
//   18C06BED  add eax, edx
//   18C06BEF  add esp, 8
//   18C06BF2  ret 0xc
uint32_t HicolColour::ScaleChannel(int32_t v, float k)
{
    int64_t prod;
    __asm__ volatile("fildl  %[v]\n\t"
                     "fmuls  %[k]\n\t"
                     "fistpll %[prod]\n\t"
                     : [prod] "=m"(prod)
                     : [v] "m"(v), [k] "m"(k)
                     : "st", "memory");
    return static_cast<uint16_t>(static_cast<uint64_t>(prod));
}

uint16_t HicolColour::FromRgb(int32_t r, int32_t g, int32_t b)
{
    const float five = FiveBitScale();
    const float six = SixBitScale();
    const uint32_t wr = ScaleChannel(r, five);
    uint32_t value;
    if (DeviceQueries::ColourClass() == 1) {
        const uint32_t wg = ScaleChannel(g, five);
        const uint32_t wb = ScaleChannel(b, five);
        value = (((wr << 5) + wg) << 5) + wb;
    } else {
        const uint32_t wg = ScaleChannel(g, six);
        const uint32_t wb = ScaleChannel(b, five);
        value = (((wr << 6) + wg) << 5) + wb;
    }
    return static_cast<uint16_t>(value);
}

} /* namespace engine::gfxengine */
