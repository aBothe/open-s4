/*
 * DdBltFx.cpp - see DdBltFx.hpp.
 */
#include <string.h>
#include "s4.h"
#include "engine/gfxengine/DdBltFx.hpp"

namespace engine::gfxengine {

namespace {

/* the factors of 0x18C331A4 (31 / 255) and 0x18C331A0 (63 / 255) */
constexpr float kTo5Bits = 31.0f / 255.0f;
constexpr float kTo6Bits = 63.0f / 255.0f;

} /* namespace */

DdBltFx *DdBltFx::Construct()
{
    memset(this, 0, sizeof(*this));
    size = sizeof(*this);
    return this;
}

uint32_t DdBltFx::ScaleChannel(int32_t value, float factor)
{
    int64_t result;
    __asm__ volatile("fildl %[v]\n\t"
                     "fmuls %[f]\n\t"
                     "fistpll %[r]"
                     : [r] "=m"(result)
                     : [v] "m"(value), [f] "m"(factor)
                     : "st");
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

void DdBltFx::EnsureConstructed(uint8_t &guard, uint32_t exitStub)
{
    const uint8_t value = guard;
    if ((value & 1) != 0)
        return;
    guard = uint8_t(value | 1);
    Construct();
    /* 0x18C2FF3E, cdecl: the atexit of the original */
    ((int(CC_CDECL *)(void *))0x18C2FF3E)((void *)(uintptr_t)exitStub);
}

} /* namespace engine::gfxengine */
