/*
 * DdBltFx.cpp - see DdBltFx.hpp.
 */
#include <math.h>
#include <string.h>
#include "engine/GfxEngineHost.hpp"
#include "engine/gfxengine/DdBltFx.hpp"

namespace engine::gfxengine {

namespace {

/* the factors of 0x18C331A4 (31 / 255) and 0x18C331A0 (63 / 255) */
constexpr float kTo5Bits = 31.0f / 255.0f;
constexpr float kTo6Bits = 63.0f / 255.0f;
/* the factor of 0x18C331A8 (15 / 255) */
constexpr float kTo4Bits = 15.0f / 255.0f;

} /* namespace */

DdBltFx *DdBltFx::Construct()
{
    memset(this, 0, sizeof(*this));
    size = sizeof(*this);
    return this;
}

// Origin (inferred): compiler-generated from ordinary C++: frame-based x87 with stack temporaries (fild, fmul, fadd,
// fstp dword), globals read directly, no MMX, no pushal.
// Float to int: fistp under the process control word 0x0C7F that WinMain sets (24-bit precision, RC chop), so the
// conversion truncates. The DLL imports no _ftol (checked).
// The channel product of 0x18C03350 (SetFillColor, 555 format); listing below.
// Original 0x18C03350-0x18C0340B, 46 instructions:
//   18C03350  fild dword ptr [esp + 4]             ; x87: int to float
//   18C03354  mov al, byte ptr [esp + 0x10]
//   18C03358  sub esp, 8
//   18C0335B  test al, al
//   18C0335D  fmul dword ptr [0x18c331a4]          ; x87: arithmetic
//   18C03363  je 0x18c033b8
//   18C03365  fistp qword ptr [esp]                ; x87: float to int, rounded by the control word
//   18C03369  mov ax, word ptr [esp]
//   18C0336E  and eax, 0xffff
//   18C03373  shl eax, 5
//   18C03376  fild dword ptr [esp + 0x10]          ; x87: int to float
//   18C0337A  fmul dword ptr [0x18c331a4]          ; x87: arithmetic
//   18C03380  fistp qword ptr [esp]                ; x87: float to int, rounded by the control word
//   18C03384  mov dx, word ptr [esp]
//   18C03389  and edx, 0xffff
//   18C0338F  add eax, edx
//   18C03391  shl eax, 5
//   18C03394  fild dword ptr [esp + 0x14]          ; x87: int to float
//   18C03398  fmul dword ptr [0x18c331a4]          ; x87: arithmetic
//   18C0339E  fistp qword ptr [esp]                ; x87: float to int, rounded by the control word
//   18C033A2  mov dx, word ptr [esp]
//   18C033A7  and edx, 0xffff
//   18C033AD  add eax, edx
//   18C033AF  mov dword ptr [ecx + 0x50], eax
//   18C033B2  add esp, 8
//   18C033B5  ret 0x10
//   18C033B8  fistp qword ptr [esp]                ; x87: float to int, rounded by the control word
//   18C033BC  mov ax, word ptr [esp]
//   18C033C1  and eax, 0xffff
//   18C033C6  shl eax, 6
//   18C033C9  fild dword ptr [esp + 0x10]          ; x87: int to float
//   18C033CD  fmul dword ptr [0x18c331a0]          ; x87: arithmetic
//   18C033D3  fistp qword ptr [esp]                ; x87: float to int, rounded by the control word
//   18C033D7  mov dx, word ptr [esp]
//   18C033DC  and edx, 0xffff
//   18C033E2  add eax, edx
//   18C033E4  shl eax, 5
//   18C033E7  fild dword ptr [esp + 0x14]          ; x87: int to float
//   18C033EB  fmul dword ptr [0x18c331a4]          ; x87: arithmetic
//   18C033F1  fistp qword ptr [esp]                ; x87: float to int, rounded by the control word
//   18C033F5  mov dx, word ptr [esp]
//   18C033FA  and edx, 0xffff
//   18C03400  add eax, edx
//   18C03402  mov dword ptr [ecx + 0x50], eax
//   18C03405  add esp, 8
//   18C03408  ret 0x10
uint32_t DdBltFx::ScaleChannel(int32_t value, float factor)
{
    /* fildl v; fmuls f (one 24-bit step: the product is cut to single precision, toward zero, under the game's MXCSR
     * 0x7FA0); fistpll (llrint follows MXCSR, so it truncates) */
    const float product = static_cast<float>(static_cast<double>(value) * static_cast<double>(factor));
    const int64_t result = __builtin_llrint(static_cast<double>(product));
    return uint32_t(result) & 0xFFFF;
}

uint32_t DdBltFx::SetFillColor(int32_t red, int32_t green, int32_t blue, uint8_t is555)
{
    uint32_t packed = ScaleChannel(red, kTo5Bits);
    if (is555)
        packed = (packed << 5) + ScaleChannel(green, kTo5Bits);
    else
        packed = (packed << 6) + ScaleChannel(green, kTo6Bits);
    packed = (packed << 5) + ScaleChannel(blue, kTo5Bits);
    fillColor = packed;
    return packed;
}

uint32_t DdBltFx::SetFillColor4444(int32_t red, int32_t green, int32_t blue, int32_t alpha)
{
    /* the original shifts the alpha nibble up three times: alpha ends in bits 12..15, blue in 0..3 */
    uint32_t packed = ScaleChannel(alpha, kTo4Bits);
    packed = (packed << 4) + ScaleChannel(red, kTo4Bits);
    packed = (packed << 4) + ScaleChannel(green, kTo4Bits);
    packed = (packed << 4) + ScaleChannel(blue, kTo4Bits);
    fillColor = packed;
    return packed;
}

uint32_t CC_THISCALL S4R_DdBltFx_SetFillColor4444(DdBltFx *self, int32_t red, int32_t green, int32_t blue, int32_t alpha)
{
    return self->SetFillColor4444(red, green, blue, alpha);
}

void DdBltFx::EnsureConstructed(uint8_t &guard)
{
    const uint8_t value = guard;
    if ((value & 1) != 0)
        return;
    guard = uint8_t(value | 1);
    Construct(); /* the original also registers an empty function with atexit */
}

} /* namespace engine::gfxengine */
