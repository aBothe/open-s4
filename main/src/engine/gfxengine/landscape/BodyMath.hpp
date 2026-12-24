/*
 * BodyMath.hpp - small operations of the original's instructions, used by several landscape draw files.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_BODYMATH_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_BODYMATH_HPP

#include <stdint.h>

namespace engine::gfxengine::landscape {

/* 32-bit wrapping arithmetic, as the original's add, sub, shl and imul */
inline int32_t Add32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }
inline int32_t Sub32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a - (uint32_t)b); }
inline int32_t Shl32(int32_t a, unsigned n) { return (int32_t)((uint32_t)a << n); }
inline int32_t Imul(int32_t a, int32_t b) { return (int32_t)((uint32_t)a * (uint32_t)b); }

/* a write to the low byte of a register (mov al/cl/dl): the upper 24 bits are kept */
inline int32_t SetLow8(int32_t reg, uint8_t v) { return (int32_t)(((uint32_t)reg & 0xFFFFFF00u) | v); }

/* the original's `and eax,0x80000007` with its fix-up for a negative result: v modulo 8 in -7..7 */
inline int32_t Mod8Fixup(int32_t v)
{
    uint32_t t = (uint32_t)v & 0x80000007u;
    if ((int32_t)t < 0)
        t = ((t - 1u) | 0xFFFFFFF8u) + 1u;
    return (int32_t)t;
}

/* a product as the x87 keeps it under the game's control word 0x0C7F (set in WinMain): cut off to single precision, toward
 * zero. exact must hold the exact product, which it does for two values of single precision */
// C++ stand-in for the x87 single-precision cut that the original gets from the control word 0x0C7F (24-bit
// precision, RC chop). The original has no such function; the x87 ranges of the landscape body functions apply.
inline double ChopToFloat(double exact)
{
    uint64_t bits;
    __builtin_memcpy(&bits, &exact, sizeof bits);
    bits &= ~((uint64_t(1) << 29) - 1); /* a double has 29 mantissa bits more than a float */
    __builtin_memcpy(&exact, &bits, sizeof bits);
    return exact;
}

/* a byte of a map cell record: the record's address is a 32-bit pointer in the original */
inline uint8_t TileByte(int32_t record, int offset)
{
    return ((const uint8_t *)(uintptr_t)(uint32_t)record)[offset];
}

/* the vtable of an object of the original */
inline void **VTableOf(void *obj) { return *(void ***)obj; }

} // namespace engine::gfxengine::landscape

#endif
