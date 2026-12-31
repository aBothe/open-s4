/*
 * ChopArithmetic.hpp - one x87 step of the original at the game's precision.
 *
 * The drawing code of GfxEngine.dll runs under x87 control word 0x0C7F (24-bit precision, round toward zero) and MXCSR 0x7FA0
 * (round toward zero). An x87 step on single-precision operands then gives the exact result cut to 24 bits. The C++ port
 * computes the exact result in double (exact for a product or a sum of two floats, and for an int and a float) and casts it
 * to float: the cast truncates under MXCSR 0x7FA0. A chain is one such step per operation, in the original's order. A load
 * (fild, fld) is exact and needs no step; an fistp is __builtin_llrint, which follows MXCSR (it truncates here).
 *
 * The routines reached from GfxStaticInit::Run do not use these: the original ran them under 0x027F (53 bits, nearest).
 */
#pragma once

namespace engine::gfxengine {

/* fmul: a * b cut to single precision */
inline float ChopMultiply(double a, double b) { return static_cast<float>(a * b); }

/* fadd: a + b cut to single precision */
inline float ChopAdd(double a, double b) { return static_cast<float>(a + b); }

/* fsub: a - b cut to single precision */
inline float ChopSubtract(double a, double b) { return static_cast<float>(a - b); }

/* fdiv: a / b cut to single precision */
inline float ChopDivide(double a, double b) { return static_cast<float>(a / b); }

} /* namespace engine::gfxengine */
