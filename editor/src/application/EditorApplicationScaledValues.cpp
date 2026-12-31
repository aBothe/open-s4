/* EditorApplicationScaledValues.cpp - StoreScaledValueFirst (0x4050C0) and StoreScaledValueSecond (0x4054A0) */
#include "application/EditorApplicationFunctions.hpp"

#include "application/EditorApplicationGlobals.hpp"

namespace editor::application {

namespace {

/* the original: fld factor; fmul multiplier; call _ftol (truncation toward zero). The product of two 24-bit floats is
 * exact in the x87 register, so the float product and the conversion give the same value. */
int32_t TruncatedProduct(float factor, float multiplier)
{
    return static_cast<int32_t>(factor * multiplier);
}

} // namespace

/* 0x4050C0 (cdecl, no arguments; ret; returns eax, the value stored in 0x46378C)
 * Guess: a scaled display length; the meaning of the constants is unknown. */
int32_t StoreScaledValueFirst()
{
    const int32_t value = TruncatedProduct(ScaleFactorConstant(), ScaleMultiplierConstant());
    ScaledValueFirst() = value;
    return value;
}

/* 0x4054A0 (cdecl, no arguments; ret; returns eax, the value stored in 0x46ACA4)
 * Same as StoreScaledValueFirst with the second constant (0x4455A4) as the factor. */
int32_t StoreScaledValueSecond()
{
    const int32_t value = TruncatedProduct(ScaleFactorSecondConstant(), ScaleMultiplierConstant());
    ScaledValueSecond() = value;
    return value;
}

} // namespace editor::application
