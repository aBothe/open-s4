/*
 * SoftwareTriangle.cpp - the software triangle routine of GfxEngine.dll at 0x18C2E8CB.
 *
 * Convention (from its prologue, its single "ret" at 0x18C2E90E and its callers): cdecl with five stack arguments that
 * the caller pops (add esp,0x14). The body is wrapped in pushal/popal, so every register and eax is preserved: the
 * routine returns void. Stack arguments as seen by the body after pushal (esp+0x24 .. esp+0x34):
 *   arg1, arg2, arg3 (esp+0x24, +0x28, +0x2C): the three vertex pointers of the triangle (the clip list starts with them);
 *   arg4 (esp+0x30): the texel base pointer, stored to 0x18CA1538;
 *   arg5 (esp+0x34): the shift count of the fixed-point texture addresses, stored to TexelShift (0x18C3A73C).
 *
 * Original callees ported here as functions of the anonymous namespace (their addresses are in each comment):
 *   0x18C2E90F  clip: pass X (against Grid::s_width, the lower bound 0x18C3A700) then pass Y (against Grid::s_height)
 *   0x18C2EAA5 / 0x18C2EC94  clip intersection for the X / the Y pass (ClipIntersect)
 *   0x18C2EE83  edge setup: vertex scaling, the per-row edge tables (EdgeSetup)
 *   0x18C2F491  the triangle's gradients, from the three original vertices (TriangleGradient)
 *   0x18C2F639  the span rasteriser: MMX, 16-bit pixels, rows of the framebuffer (Rasterize)
 *
 * Floating point. The entry "fninit; fldcw [0x18CB7D9E]" loads the control word built by 0x18C2FE1C: precision control 00
 * (single, 24-bit), rounding to nearest, all exceptions masked. Each x87 result is therefore one float rounded once. RF()
 * forces that rounding for every operation, since the compiler may keep an intermediate in a wider register (FLT_EVAL_METHOD).
 * Where the original keeps two operations on the stack, each one is written as its own statement, in the stack order. The
 * one residual difference: an x87 operation rounds once from its exact result, and a double-precision intermediate in a
 * wider format can round twice (only in rare ties for divisions). The fistp instructions round to nearest-even (llrintf);
 * out of range they store the integer indefinite (0x80000000 for dword, 0x8000 for word), as the hardware does.
 *
 * Checked against the original on the hunt map (software landscape mode): the same pixels and vertices per triangle.
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"

#include <math.h>
#include <stdint.h>
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/Grid.hpp"
#include "engine/gfxengine/landscape/SoftwareTriangle.hpp"

namespace engine::gfxengine::landscape {

namespace {

/* "fninit; fldcw [0x18CB7D9E]" of the original: round to nearest while the routine runs. The port's float code is SSE, so
 * MXCSR has to be set as well as the x87 control word (llrintf); both are put back on return. */
class NearestRounding {
public:
    // Origin (inferred): hand-written asm: pushal, fninit and fldcw in the original routine 0x18C2E8CB (its MXCSR part is not in the original)
    // Float to int: none
    NearestRounding()
    {
        const uint32_t csr = 0x1F80u;                       /* all exceptions masked, round to nearest */
        const uint16_t cw = 0x007Fu;                        /* the same for the x87, single precision */
        savedCsr_ = __builtin_ia32_stmxcsr();              /* stmxcsr: MXCSR, read as the builtin */
        __asm__ volatile("fnstcw %0" : "=m"(savedCw_));
        __builtin_ia32_ldmxcsr(csr);                       /* ldmxcsr: MXCSR, set as the builtin */
        __asm__ volatile("fldcw %0" : : "m"(cw));
    }
    // Origin (inferred): hand-written asm: fldcw restore and popal in the original routine 0x18C2E8CB
    // Float to int: none
    ~NearestRounding()
    {
        __builtin_ia32_ldmxcsr(savedCsr_);                 /* ldmxcsr: MXCSR, restored as the builtin */
        __asm__ volatile("fldcw %0" : : "m"(savedCw_));
    }

private:
    uint32_t savedCsr_;
    uint16_t savedCw_;
};

/* one x87 result: rounded to single precision once */
inline float RF(float value)
{
    volatile float rounded = value;
    return rounded;
}

/* fistp dword: round to nearest-even; NaN, or out of the int32 range, gives the integer indefinite 0x80000000 */
inline int32_t FistDword(float value)
{
    if (!(value > -2147483904.0f && value < 2147483648.0f))
        return INT32_MIN;
    long long rounded = llrintf(value);
    if (rounded < -2147483648LL || rounded > 2147483647LL)
        return INT32_MIN;
    return (int32_t)rounded;
}

/* fistp word: round to nearest-even; out of the int16 range gives the integer indefinite 0x8000 */
inline int16_t FistWord(float value)
{
    if (!(value > -32769.0f && value < 32768.0f))
        return INT16_MIN;
    long long rounded = llrintf(value);
    if (rounded < -32768LL || rounded > 32767LL)
        return INT16_MIN;
    return (int16_t)rounded;
}

/* the table at 0x18C3AB3C of the original holds float(i) for i in -255..255 (checked against the image) */
inline float TableF(int32_t index)
{
    return static_cast<float>(index);
}

inline uint32_t Address(const void *pointer) { return (uint32_t)(uintptr_t)pointer; }

/* the typed reads and writes at a raw address of the software triangle's vertices, edge tables and frame cursors */
float &Float32At(uintptr_t address)
{
    return GAME_VAR(float, address);
}

uint32_t &Uint32At(uintptr_t address)
{
    return GAME_VAR(uint32_t, address);
}

uint16_t &Uint16At(uintptr_t address)
{
    return GAME_VAR(uint16_t, address);
}

uint8_t &Uint8At(uintptr_t address)
{
    return GAME_VAR(uint8_t, address);
}

uint64_t &Uint64At(uintptr_t address)
{
    return GAME_VAR(uint64_t, address);
}

/* ---- MMX: lane-exact helpers on the 64-bit register image. Words are 16-bit, lane 0 is the low word. ---- */

inline uint16_t Wd(uint64_t value, int lane) { return (uint16_t)(value >> (16 * lane)); }
inline int16_t Sw(uint64_t value, int lane) { return (int16_t)Wd(value, lane); }

/* pmulhw: signed high halves of the lane products */
inline uint64_t Pmulhw(uint64_t left, uint64_t right)
{
    uint64_t result = 0;
    for (int i = 0; i < 4; ++i) {
        int32_t product = (int32_t)Sw(left, i) * (int32_t)Sw(right, i);
        result |= (uint64_t)(uint16_t)(product >> 16) << (16 * i);
    }
    return result;
}

/* paddw: wrapping lane add */
inline uint64_t Paddw(uint64_t left, uint64_t right)
{
    uint64_t result = 0;
    for (int i = 0; i < 4; ++i)
        result |= (uint64_t)(uint16_t)(Wd(left, i) + Wd(right, i)) << (16 * i);
    return result;
}

/* paddsw: signed saturating lane add */
inline uint64_t Paddsw(uint64_t left, uint64_t right)
{
    uint64_t result = 0;
    for (int i = 0; i < 4; ++i) {
        int32_t sum = (int32_t)Sw(left, i) + (int32_t)Sw(right, i);
        if (sum > 32767) sum = 32767;
        if (sum < -32768) sum = -32768;
        result |= (uint64_t)(uint16_t)(int16_t)sum << (16 * i);
    }
    return result;
}

/* psraw: arithmetic shift of each signed word */
inline uint64_t Psraw(uint64_t value, int count)
{
    uint64_t result = 0;
    for (int i = 0; i < 4; ++i)
        result |= (uint64_t)(uint16_t)(int16_t)(Sw(value, i) >> count) << (16 * i);
    return result;
}

/* packuswb dst, src: the four signed words of dst (bytes 0..3), then the four of src (bytes 4..7), saturated to 0..255 */
inline uint64_t Packuswb(uint64_t destination, uint64_t source)
{
    uint64_t result = 0;
    for (int i = 0; i < 4; ++i) {
        int32_t word = Sw(destination, i);
        uint64_t byte = word < 0 ? 0u : (word > 255 ? 255u : (uint64_t)word);
        result |= byte << (8 * i);
    }
    for (int i = 0; i < 4; ++i) {
        int32_t word = Sw(source, i);
        uint64_t byte = word < 0 ? 0u : (word > 255 ? 255u : (uint64_t)word);
        result |= byte << (8 * (4 + i));
    }
    return result;
}

/* pmaddwd: two dwords, each the sum of two signed word products (wrapping) */
inline uint64_t Pmaddwd(uint64_t left, uint64_t right)
{
    /* each product fits in int32; the sum wraps as the 32-bit add does (done unsigned: no signed overflow) */
    uint32_t lowDword = (uint32_t)((int32_t)Sw(left, 0) * (int32_t)Sw(right, 0)) + (uint32_t)((int32_t)Sw(left, 1) * (int32_t)Sw(right, 1));
    uint32_t highDword = (uint32_t)((int32_t)Sw(left, 2) * (int32_t)Sw(right, 2)) + (uint32_t)((int32_t)Sw(left, 3) * (int32_t)Sw(right, 3));
    return (uint64_t)lowDword | ((uint64_t)highDword << 32);
}

/* psrld: each dword shifted right logically by the count (the low 64 bits of the operand; 32 or more clears it) */
inline uint64_t Psrld(uint64_t value, uint64_t count)
{
    if (count > 31)
        return 0;
    uint32_t shift = (uint32_t)count;
    uint32_t low = (uint32_t)value >> shift;
    uint32_t high = (uint32_t)(value >> 32) >> shift;
    return (uint64_t)low | ((uint64_t)high << 32);
}

/* punpcklwd dst, m32: words dst.w0, src.w0, dst.w1, src.w1 (the memory operand is 32 bits) */
inline uint64_t Punpcklwd(uint64_t destination, uint32_t source)
{
    uint64_t result = 0;
    result |= (uint64_t)Wd(destination, 0);
    result |= (uint64_t)(source & 0xFFFFu) << 16;
    result |= (uint64_t)Wd(destination, 1) << 32;
    result |= (uint64_t)(source >> 16) << 48;
    return result;
}

/* punpckldq dst, m32: dwords dst.d0, src */
inline uint64_t Punpckldq(uint64_t destination, uint32_t source)
{
    return (destination & 0xFFFFFFFFull) | ((uint64_t)source << 32);
}

/* the pixel conversion of a dword group (two steps): psraw 6, packuswb, the masks of SetColourConstants, psrld, the pair merge */
inline uint32_t PostDword(uint64_t firstStep, uint64_t secondStep)
{
    uint64_t firstShifted = Psraw(firstStep, 6);
    uint64_t secondShifted = Psraw(secondStep, 6);
    uint64_t packed = Packuswb(firstShifted, secondShifted);     /* packuswb mm0,mm1 */
    uint64_t highMasked = packed;                                /* movq mm1,mm0 */
    uint64_t accumulator = packed & SoftwareTriangle::s_maskLow;   /* pand mm0,[8010] */
    accumulator = Pmaddwd(accumulator, SoftwareTriangle::s_multiplier);   /* pmaddwd mm0,[8018] */
    highMasked = highMasked & SoftwareTriangle::s_maskHigh;      /* pand mm1,[8020] */
    accumulator = accumulator | highMasked;                      /* por mm0,mm1 */
    accumulator = Psrld(accumulator, SoftwareTriangle::s_shiftCount);     /* psrld mm0,[8028] */
    uint64_t shiftedCopy = accumulator >> 16;                    /* movq mm1,mm0; psrlq mm1,16 */
    accumulator = accumulator | shiftedCopy;                     /* por mm0,mm1 */
    return (uint32_t)accumulator;                                /* movd [edi],mm0 */
}

/* the pixel conversion of a word group (one step): as the dword group, but only the low word is stored */
inline uint16_t PostWord(uint64_t step)
{
    uint64_t shifted = Psraw(step, 6);
    uint64_t packed = Packuswb(shifted, shifted);                /* packuswb mm0,mm0 */
    uint64_t highMasked = packed;
    uint64_t accumulator = packed & SoftwareTriangle::s_maskLow;
    accumulator = Pmaddwd(accumulator, SoftwareTriangle::s_multiplier);
    highMasked = highMasked & SoftwareTriangle::s_maskHigh;
    accumulator = accumulator | highMasked;
    accumulator = Psrld(accumulator, SoftwareTriangle::s_shiftCount);
    return (uint16_t)(uint32_t)accumulator;                      /* movd ebp,mm0; mov word [edi],bp */
}

/*
 * 0x18C2EAA5 (yAxis false) and 0x18C2EC94 (yAxis true): the vertex where the edge A-B crosses the bound at boundAddr.
 * The new vertex comes from SoftwareTriangle::s_pool (0x20 bytes, the pointer advances); it is stored at [edi] and the new
 * edi (edi + 4) is returned. The clipped axis takes the bound value; the other two planar axes, and the two attributes at
 * +0x18 and +0x1C, are interpolated with t = (bound - A) / (B - A); the colour bytes at +0x10..+0x16 are the table values
 * interpolated and rounded.
 */
uint32_t ClipIntersect(uint32_t boundAddr, uint32_t vA, uint32_t vB, uint32_t outCursor, bool yAxis)
{
    const uint32_t clippedAxis = yAxis ? 4u : 0u;   /* the clipped axis (ec94: y; eaa5: x) */
    const uint32_t otherAxis = yAxis ? 0u : 4u;     /* the other planar axis */

    /* fld [bound]; fsub [A.ax] -> st1 = bound - A; fld [B.ax]; fsub [A.ax] -> st0 = B - A; fdivp st(1) -> t */
    float bound = Float32At(boundAddr);
    float startCoord = Float32At(vA + clippedAxis);
    float endCoord = Float32At(vB + clippedAxis);
    float boundDelta = RF(bound - startCoord);
    float edgeDelta = RF(endCoord - startCoord);
    float fraction = RF(boundDelta / edgeDelta);

    /* (B - A) * t + A, with the operands in the order of the original: fsub, fmul st(1), fadd */
    auto Lerp = [&](uint32_t offset) -> float {
        float startValue = Float32At(vA + offset);
        float endValue = Float32At(vB + offset);
        float delta = RF(endValue - startValue);
        float scaled = RF(delta * fraction);
        return RF(scaled + startValue);
    };

    /* the next free vertex of the pool; [edi] = the new vertex; edi += 4 */
    uint32_t newVertex = SoftwareTriangle::s_poolCursor;      /* mov esi,[0x18ca1200] */
    SoftwareTriangle::s_poolCursor = newVertex + 0x20u;       /* add [0x18ca1200],0x20 */
    Uint32At(outCursor) = newVertex;                /* mov [edi],esi */
    outCursor += 4u;

    Uint32At(newVertex + clippedAxis) = Uint32At(boundAddr);   /* the clipped axis = the bound bits */
    Float32At(newVertex + otherAxis) = Lerp(otherAxis);                      /* +4 (eaa5) or +0 (ec94) */
    Float32At(newVertex + 0x18) = Lerp(0x18u);
    Float32At(newVertex + 0x1C) = Lerp(0x1Cu);

    /* the colour bytes: I = fistp( (T[B.b] - T[A.b]) * t + T[A.b] ); packed as ((I12 << 8) | I11) << 8 | I10 */
    auto IB = [&](uint32_t byteOffset) -> int32_t {
        float startTexel = TableF((int32_t)Uint8At(vA + byteOffset));
        float endTexel = TableF((int32_t)Uint8At(vB + byteOffset));
        float delta = RF(endTexel - startTexel);
        float scaled = RF(delta * fraction);
        float blended = RF(scaled + startTexel);
        return FistDword(blended);
    };
    uint32_t packedLow = (uint32_t)IB(0x12);     /* 0x18CA1510/0x18CA1504 */
    packedLow <<= 8;
    packedLow |= (uint32_t)IB(0x11);             /* 0x18CA1514/0x18CA1508 */
    packedLow <<= 8;
    packedLow |= (uint32_t)IB(0x10);             /* 0x18CA1518/0x18CA150C */
    Uint32At(newVertex + 0x10) = packedLow;   /* mov [esi+0x10],ebx */

    uint32_t packedHigh = (uint32_t)IB(0x16);    /* 0x18CA1528/0x18CA151C */
    packedHigh <<= 8;
    packedHigh |= (uint32_t)IB(0x15);            /* 0x18CA152C/0x18CA1520 */
    packedHigh <<= 8;
    packedHigh |= (uint32_t)IB(0x14);            /* 0x18CA1530/0x18CA1524 */
    Uint32At(newVertex + 0x14) = packedHigh;  /* mov [esi+0x14],ebx */
    return outCursor;
}

/*
 * 0x18C2E90F: the clip of one polygon pass. list[0..count] is the input (list[count] is the closing copy, written by the
 * caller). Each edge (A = list[i], B = list[i+1]) emits A when it is inside (the bound test is unsigned, "ja" = outside)
 * and the crossings with the bounds. The intersection order and the sign tests reproduce the original branches. Returns
 * the output edi.
 */
uint32_t ClipPass(uint32_t list, uint32_t count, uint32_t outCursor, bool yAxis)
{
    const uint32_t clippedAxis = yAxis ? 4u : 0u;
    const uint32_t hiAddr = (uint32_t)(uintptr_t)(yAxis ? &Grid::s_height : &Grid::s_width);   /* the upper bound */
    const uint32_t loAddr = (uint32_t)(uintptr_t)&SoftwareTriangle::kClipLowerBound;

    uint32_t cursor = list;
    for (uint32_t remaining = count; remaining != 0; --remaining, cursor += 4u) {
        uint32_t startVertex = Uint32At(cursor);          /* ecx */
        uint32_t endVertex = Uint32At(cursor + 4u);       /* edx */
        uint32_t startCoord = Uint32At(startVertex + clippedAxis);   /* eax: A's clipped axis, raw bits */
        uint32_t endCoord = Uint32At(endVertex + clippedAxis);       /* ebx */
        uint32_t upperBound = Uint32At(hiAddr);

        if (startCoord <= upperBound) {                              /* 0x18C2E92A..0x18C2E937: ja not taken: A is inside */
            Uint32At(outCursor) = startVertex;             /* mov [edi],ecx */
            outCursor += 4u;
            if (endCoord > upperBound) {                             /* 0x18C2E93C: B outside */
                if ((int32_t)endCoord < (int32_t)upperBound)         /* 0x18C2E953: jl: B below the range */
                    outCursor = ClipIntersect(loAddr, startVertex, endVertex, outCursor, yAxis);
                else
                    outCursor = ClipIntersect(hiAddr, startVertex, endVertex, outCursor, yAxis);
            }
        } else if (endCoord <= upperBound) {                         /* 0x18C2E975: A outside, B inside */
            if ((int32_t)startCoord < 0)                             /* test eax,eax; jl */
                outCursor = ClipIntersect(loAddr, startVertex, endVertex, outCursor, yAxis);
            else
                outCursor = ClipIntersect(hiAddr, startVertex, endVertex, outCursor, yAxis);
        } else {                                                     /* both outside */
            if ((int32_t)endCoord < (int32_t)upperBound) {           /* 0x18C2E9AD: B below */
                if ((int32_t)startCoord >= 0) {                      /* jl skipped: A not below: HI, then LO */
                    outCursor = ClipIntersect(hiAddr, startVertex, endVertex, outCursor, yAxis);
                    outCursor = ClipIntersect(loAddr, startVertex, endVertex, outCursor, yAxis);
                }
            } else {                                                 /* 0x18C2E993: B above */
                if ((int32_t)startCoord < 0) {                       /* jge not taken: A below: LO, then HI */
                    outCursor = ClipIntersect(loAddr, startVertex, endVertex, outCursor, yAxis);
                    outCursor = ClipIntersect(hiAddr, startVertex, endVertex, outCursor, yAxis);
                }
            }
        }
    }
    return outCursor;
}

/*
 * 0x18C2E90F with its caller's sequence: pass X (input the three arguments, output in the clip list), then pass Y (input
 * the first output, output after it). The closing copies (list[count] = list[0]) are written before each pass. Returns
 * false when the polygon is empty (the original "je" to the epilogue).
 */
bool ClipPolygon(uint32_t *frame, uint32_t *outList, uint32_t *outCount)
{
    const uint32_t firstList = Address(SoftwareTriangle::s_clipList);

    SoftwareTriangle::s_poolCursor = Address(SoftwareTriangle::s_pool);   /* the pool restarts */
    frame[3] = frame[0];                            /* closing copy: mov [esi+3*4],edx (overwrites arg4's slot) */
    uint32_t firstEnd = ClipPass((uint32_t)(uintptr_t)frame, 3u, firstList, false);
    uint32_t firstCount = (firstEnd - firstList) >> 2;
    if (firstCount == 0) {
        *outList = firstList;
        *outCount = 0;
        return false;
    }

    Uint32At(firstList + firstCount * 4u) = Uint32At(firstList);   /* pass Y closing copy */
    uint32_t secondList = firstEnd + 4u;                                                /* add edi,4 */
    uint32_t secondEnd = ClipPass(firstList, firstCount, secondList, true);
    uint32_t secondCount = (secondEnd - secondList) >> 2;
    *outList = secondList;
    *outCount = secondCount;
    return secondCount != 0;
}

/*
 * 0x18C2F491: the gradients of the triangle, from its three original vertices tri[0..2] (before the scaling in
 * EdgeSetup). K = 128 / det with det = (x0-x2)(y1-y2) - (x1-x2)(y0-y2). Each colour channel gradient, as a word:
 *   channels 0x10..0x12 -> s_gradient[0..2] (scale K); channels 0x14..0x16 -> s_gradient[4..6] (scale K/2);
 * and the attributes at +0x18 and +0x1C, as dwords rotated by 16 (scale K*2^18/2 = 2^24/det): s_attrA and s_attrB.
 * Returns count (eax).
 */
uint32_t TriangleGradient(const uint32_t *tri, uint32_t count)
{
    const uint32_t firstVertex = tri[0], secondVertex = tri[1], thirdVertex = tri[2];

    /* fld y0; fsub y2; fld y1; fsub y2; fld x0; fsub x2; fmul st(1) ... */
    float deltaY02 = RF(Float32At(firstVertex + 4) - Float32At(thirdVertex + 4));   /* y0 - y2 */
    float deltaY12 = RF(Float32At(secondVertex + 4) - Float32At(thirdVertex + 4));   /* y1 - y2 */
    float deltaX02 = RF(Float32At(firstVertex) - Float32At(thirdVertex));           /* x0 - x2 */
    float productA = RF(deltaX02 * deltaY12);
    float deltaX12 = RF(Float32At(secondVertex) - Float32At(thirdVertex));           /* x1 - x2 */
    float productB = RF(deltaX12 * deltaY02);
    float determinant = RF(productA - productB);                              /* fsubp st(1) */
    float gradientScale = RF(SoftwareTriangle::GradientNumerator() / determinant);   /* fdivrp: 128 / det */

    /* one channel: (c(V0) - c(V2)) * a2 - (c(V1) - c(V2)) * a1, times k, as a word */
    auto Grad = [&](uint32_t offset, float scale) -> int16_t {
        float firstDiff = TableF((int32_t)Uint8At(firstVertex + offset) - (int32_t)Uint8At(thirdVertex + offset));
        float firstProduct = RF(firstDiff * deltaY12);
        float secondDiff = TableF((int32_t)Uint8At(secondVertex + offset) - (int32_t)Uint8At(thirdVertex + offset));
        float secondProduct = RF(secondDiff * deltaY02);
        float difference = RF(firstProduct - secondProduct);
        return FistWord(RF(difference * scale));
    };
    SoftwareTriangle::s_gradient[0x12 - 0x10] = Grad(0x12, gradientScale);
    SoftwareTriangle::s_gradient[0x11 - 0x10] = Grad(0x11, gradientScale);
    SoftwareTriangle::s_gradient[0x10 - 0x10] = Grad(0x10, gradientScale);
    float halfScale = RF(gradientScale * SoftwareTriangle::HalfConstant());   /* fmul [0.5] */
    SoftwareTriangle::s_gradient[0x16 - 0x10] = Grad(0x16, halfScale);
    SoftwareTriangle::s_gradient[0x15 - 0x10] = Grad(0x15, halfScale);
    SoftwareTriangle::s_gradient[0x14 - 0x10] = Grad(0x14, halfScale);
    float attributeScale = RF(halfScale * SoftwareTriangle::FixedScale());    /* fmul [2^18] */

    /* one attribute: (A(V0) - A(V2)) * a2 - (A(V1) - A(V2)) * a1, times K2, as a dword rotated by 16 */
    auto Attr = [&](uint32_t offset) -> uint32_t {
        float firstAttrDiff = RF(Float32At(firstVertex + offset) - Float32At(thirdVertex + offset));
        float firstAttrProduct = RF(firstAttrDiff * deltaY12);
        float secondAttrDiff = RF(Float32At(secondVertex + offset) - Float32At(thirdVertex + offset));
        float secondAttrProduct = RF(secondAttrDiff * deltaY02);
        float attrDifference = RF(firstAttrProduct - secondAttrProduct);
        uint32_t scaled = (uint32_t)FistDword(RF(attrDifference * attributeScale));
        return (scaled << 16) | (scaled >> 16);                       /* rol dword,0x10 */
    };
    SoftwareTriangle::s_attrA = Attr(0x18);
    SoftwareTriangle::s_attrB = Attr(0x1C);
    return count;
}

/*
 * One colour channel of one edge, for all of its rows: 0x18C2EE83's channel blocks, e.g. 0x18C2F0DA..0x18C2F172 (channel
 * 0x12, EdgeTable::colour12). slope = fistp( T[c(B) - c(A)] * inv * C ) with C = 2^23 (shift 7) or 2^22 (shift 6); the
 * accumulator starts at c(A) << shift, in 32.32 fixed point; each row stores the integer high part, then adds the slope.
 */
void EdgeChannel(uint32_t *column, uint32_t top, uint32_t bot, uint32_t ch, uint32_t shift, const float &scale, float inv,
                 int32_t rows)
{
    int32_t channelDiff = (int32_t)Uint8At(bot + ch) - (int32_t)Uint8At(top + ch);
    float channelFloat = TableF(channelDiff);
    float scaledByInverse = RF(channelFloat * inv);                          /* fmul st(2): inv is st2 */
    float slopeFloat = RF(scaledByInverse * scale);                          /* fmul [C] */
    int32_t slope = FistDword(slopeFloat);                                   /* fistp [0x18ca1598] */

    uint32_t startValue = (uint32_t)Uint8At(top + ch) << shift;    /* movzx; shl eax,shift */
    uint64_t accumulator = (uint64_t)startValue << 32;                       /* eax:edx = start:0 */
    uint64_t slopeFixed = ((uint64_t)(uint32_t)(slope >> 16) << 32) | ((uint32_t)slope << 16);
    for (int32_t r = 0; r < rows; ++r) {
        column[r] = (uint32_t)(accumulator >> 32);
        accumulator += slopeFixed;                                           /* add edx,ecx; adc eax,ebx */
    }
}

/*
 * 0x18C2EE83: for the clipped list (count entries, the closing copy after them), the gradients and the per-row tables of
 * every edge. Steps: the closing copy; 0x18C2F491; the scaling of each vertex in place (x += 2^27 bits, i.e. x * 2^16;
 * attributes +0x18 and +0x1C += 0xC000000, i.e. * 2^24); then each consecutive pair of the list is an edge. The edge
 * goes to the left table when it climbs (the second vertex is the top), else to the right table. Each row gets the integer
 * x; a left edge also gets the attributes and the colour channels.
 */
void EdgeSetup(uint32_t list, uint32_t count, const uint32_t *tri)
{
    Uint32At(list + count * 4u) = Uint32At(list);   /* mov [esi+eax*4],ebx */
    uint32_t vertexCount = TriangleGradient(tri, count);                /* call 0x18c2f491; eax = count */

    for (uint32_t i = 0; i < vertexCount; ++i) {                        /* 0x18C2EE91..0x18C2EEAB */
        uint32_t vertex = Uint32At(list + 4u * i);
        Uint32At(vertex) += 0x8000000u;
        Uint32At(vertex + 0x18) += 0xC000000u;
        Uint32At(vertex + 0x1C) += 0xC000000u;
    }

    SoftwareTriangle::s_minY = 0x7FFF;             /* minY */
    SoftwareTriangle::s_maxY = (int32_t)0xFFFF8001u;   /* maxY */

    for (uint32_t i = 0; i < vertexCount; ++i) {        /* the pair loop: esi = list + 4i; pairs (esi, esi + 4) */
        uint32_t previous = Uint32At(list + 4u * i);
        uint32_t next = Uint32At(list + 4u * i + 4u);
        int32_t nextY = (int32_t)Uint32At(next + 4);
        uint32_t top, bot, side;
        if (nextY > (int32_t)Uint32At(previous + 4)) {  /* jg: no swap, right table */
            top = previous;
            bot = next;
            side = 1;
        } else if (nextY == (int32_t)Uint32At(previous + 4)) {  /* je 0x18c2f484: a flat edge */
            continue;
        } else {                                       /* swap: left table */
            top = next;
            bot = previous;
            side = 0;
        }

        /* fld top.y; fistp Y0; fld bot.y; fistp Y1; min/max; rows = Y1 - Y0 */
        int32_t startRow = FistDword(Float32At(top + 4));
        int32_t endRow = FistDword(Float32At(bot + 4));
        if (endRow > SoftwareTriangle::s_maxY)
            SoftwareTriangle::s_maxY = endRow;
        if (startRow < SoftwareTriangle::s_minY)
            SoftwareTriangle::s_minY = startRow;
        int32_t rows = (int32_t)((uint32_t)endRow - (uint32_t)startRow);
        if (rows <= 0)
            continue;

        /* fld bot.y; fsub top.y; fdivr [1.0]: inv = 1 / dy */
        float edgeHeight = RF(Float32At(bot + 4) - Float32At(top + 4));
        float inverseHeight = RF(SoftwareTriangle::InverseNumerator() / edgeHeight);

        SoftwareTriangle::EdgeTable &table = SoftwareTriangle::s_edges[side];
        uint32_t *const rowX = table.x + startRow;           /* lea edi,[edi+edx*4] */
        SoftwareTriangle::s_rowBase = Address(rowX);

        /* t0 = ((Y0 + 0.5) - top.y) * inv; X0 = top.x + t0 * dx (dx = bot.x - top.x); stored in 16.16 after the 0x8000 bias */
        float startRowFloat = (float)startRow;                               /* fild: exact */
        float centreRow = RF(startRowFloat + SoftwareTriangle::PixelCentre());
        float offsetFromTop = RF(centreRow - Float32At(top + 4));
        float startFraction = RF(offsetFromTop * inverseHeight);
        float topX = Float32At(top);
        float bottomX = Float32At(bot);
        float deltaX = RF(bottomX - topX);
        float scaledDeltaX = RF(startFraction * deltaX);
        int32_t bias = side == 0 ? 0x8000 : -0x8000;                /* jl: left table */
        float startXFloat = RF(topX + scaledDeltaX);
        int32_t startX = FistDword(startXFloat);                    /* fistp [0x18ca1568] */
        uint32_t startX16 = (uint32_t)bias + (uint32_t)startX;      /* add eax,[0x18ca1568] */
        uint32_t accumulatorLow = startX16 << 16;                   /* mov edx,eax; shl edx,16 */
        uint32_t accumulatorHigh = (uint32_t)((int32_t)startX16 >> 16);   /* sar eax,16 */
        uint64_t accumulator = ((uint64_t)accumulatorHigh << 32) | accumulatorLow;

        float slopeFloat = RF(deltaX * inverseHeight);              /* fmul st(2): dx * inv */
        int32_t slope = FistDword(slopeFloat);                      /* fistp [0x18ca156c] */
        uint64_t slopeFixed = ((uint64_t)(uint32_t)(slope >> 16) << 32) | ((uint32_t)slope << 16);

        for (int32_t r = 0; r < rows; ++r) {                        /* the X rows: integer parts */
            rowX[r] = (uint32_t)(accumulator >> 32);
            accumulator += slopeFixed;
        }

        if (side != 0)                                             /* jge: right table: no attributes */
            continue;

        /* the attributes at +0x18 and +0x1C: start = top + t0 * d, slope = d * inv, d = bot - top */
        float topAttr18 = Float32At(top + 0x18);
        float bottomAttr18 = Float32At(bot + 0x18);
        float delta18 = RF(bottomAttr18 - topAttr18);
        float start18Float = RF(topAttr18 + RF(startFraction * delta18));
        int32_t start18 = FistDword(start18Float);                  /* [0x18ca1570] */
        int32_t slope18 = FistDword(RF(delta18 * inverseHeight));   /* [0x18ca1578] */

        float topAttr1C = Float32At(top + 0x1C);
        float bottomAttr1C = Float32At(bot + 0x1C);
        float delta1C = RF(bottomAttr1C - topAttr1C);
        float start1CFloat = RF(topAttr1C + RF(startFraction * delta1C));
        int32_t start1C = FistDword(start1CFloat);                  /* [0x18ca1574] */
        int32_t slope1C = FistDword(RF(delta1C * inverseHeight));   /* [0x18ca157c] */

        uint32_t accumulator18 = (uint32_t)start18, step18 = (uint32_t)slope18;
        uint32_t accumulator1C = (uint32_t)start1C, step1C = (uint32_t)slope1C;
        for (int32_t r = 0; r < rows; ++r) {                        /* 0x18C2F059..0x18C2F0D8 */
            table.u[startRow + r] = accumulator18;
            accumulator18 += step18;
            table.v[startRow + r] = accumulator1C;
            accumulator1C += step1C;
        }

        /* the colour channels: shift 7 and 2^23 for the bytes 0x10..0x12, shift 6 and 2^22 for 0x14..0x16 */
        const float &full = SoftwareTriangle::kColourScale;
        const float &half = SoftwareTriangle::kHalfColourScale;
        EdgeChannel(table.colour12 + startRow, top, bot, 0x12, 7u, full, inverseHeight, rows);
        EdgeChannel(table.colour11 + startRow, top, bot, 0x11, 7u, full, inverseHeight, rows);
        EdgeChannel(table.colour10 + startRow, top, bot, 0x10, 7u, full, inverseHeight, rows);
        EdgeChannel(table.colour16 + startRow, top, bot, 0x16, 6u, half, inverseHeight, rows);
        EdgeChannel(table.colour15 + startRow, top, bot, 0x15, 6u, half, inverseHeight, rows);
        EdgeChannel(table.colour14 + startRow, top, bot, 0x14, 6u, half, inverseHeight, rows);
    }
}

/*
 * 0x18C2F639: the span rasteriser. For each row minY..maxY-1 the span runs from the left table's x to the right table's x
 * (both inclusive). The texel pointer ebx (from arg4 and the row's u and v integer parts) advances by the carry of the
 * fraction adds and the two entries of s_texelStep (written here from the slopes). Each step fetches the texel
 * byte, takes the LUT qword at (eax*8) where eax = (LUT high part, low byte = texel), multiplies the colour accumulator by
 * it and adds the second accumulator. Two steps make one dword of two 16-bit pixels; a span starting at an odd word takes
 * one word pixel first, and the tail is the k-pixel case of the original's jump table at 0x18CB8078.
 */
void Rasterize()
{
    const int32_t minY = SoftwareTriangle::s_minY;
    const int32_t rows = SoftwareTriangle::s_maxY - minY;
    if (rows <= 0)
        return;                                                   /* jle 0x18c2fde9: emms; ret */

    const uint32_t texelShift = SoftwareTriangle::s_texelShift & 31u;      /* shl r,cl uses cl & 31 */
    const uint32_t pitch = Grid::s_pitch;

    /* the texel increments: [1] = slope18 + (slope1c << s); [0] = that + (1 << s) */
    uint32_t texelStepBase = (uint32_t)(int32_t)(int16_t)SoftwareTriangle::s_attrA
                    + (((uint32_t)(int32_t)(int16_t)SoftwareTriangle::s_attrB) << texelShift);
    SoftwareTriangle::s_texelStep[1] = texelStepBase;
    SoftwareTriangle::s_texelStep[0] = texelStepBase + (1u << texelShift);

    uint32_t framebufferRow = Grid::s_target + (uint32_t)minY * pitch;   /* imul ebx; add edi,eax */
    const SoftwareTriangle::EdgeTable &leftEdges = SoftwareTriangle::s_edges[0];
    const SoftwareTriangle::EdgeTable &rightEdges = SoftwareTriangle::s_edges[1];

    for (int32_t r = 0; r < rows; ++r, framebufferRow += pitch) {
        const int32_t y = minY + r;                                            /* esi */
        const uint32_t left = leftEdges.x[y];
        const uint32_t right = rightEdges.x[y];                                /* the right table, +0xB400 */
        if ((int32_t)right < (int32_t)left)                                   /* jl: empty span */
            continue;

        const uint32_t width = right - left;
        uint32_t pixelCursor = framebufferRow + left * 2u;                    /* lea edi,[edi+eax*2] */
        const uint32_t spanEnd = pixelCursor + width * 2u + 2u;               /* lea eax,[edi+ecx*2+2]: one past */

        /* the texel pointer: arg4 + u_int + (v_int << s) */
        uint32_t texelPointer = SoftwareTriangle::s_texelBase
                       + (uint32_t)(int32_t)(int16_t)(leftEdges.u[y] >> 16)
                       + (((uint32_t)(int32_t)(int16_t)(leftEdges.v[y] >> 16)) << texelShift);

        /* the colour accumulators: mm4 = (c10.w0, c11.w0, c12.w0, c12.w1), mm5 = (c14.w0, c15.w0, c16.w0, c16.w1) */
        uint64_t saturatingAccumulator = (uint64_t)leftEdges.colour10[y];       /* movd */
        saturatingAccumulator = Punpcklwd(saturatingAccumulator, leftEdges.colour11[y]);
        saturatingAccumulator = Punpckldq(saturatingAccumulator, leftEdges.colour12[y]);
        uint64_t wrappingAccumulator = (uint64_t)leftEdges.colour14[y];
        wrappingAccumulator = Punpcklwd(wrappingAccumulator, leftEdges.colour15[y]);
        wrappingAccumulator = Punpckldq(wrappingAccumulator, leftEdges.colour16[y]);
        const uint64_t saturatingStep = SoftwareTriangle::GradientQword(0);
        const uint64_t wrappingStep = SoftwareTriangle::GradientQword(1);

        /* the fraction accumulators: ecx = u frac (<<16), esi = v frac (<<16); eax = LUT high part */
        uint32_t uFraction = leftEdges.u[y] << 16;
        uint32_t vFraction = leftEdges.v[y] << 16;
        uint32_t lutHigh = (uint32_t)(TemplateWordSigned() >> 3);

        /* one step: returns the pixel's four lanes; advances the accumulators and the texel pointer */
        auto Step = [&]() -> uint64_t {
            uint64_t colourIn = saturatingAccumulator;                          /* movq mm,mm4 */
            lutHigh = (lutHigh & 0xFFFFFF00u) | (uint32_t)Uint8At(texelPointer);   /* mov al,[ebx] */
            const uint32_t previousVFraction = vFraction;
            vFraction += SoftwareTriangle::s_attrB;     /* add esi,[0x18ca1594] */
            const uint32_t vCarryMask = (vFraction < previousVFraction) ? 0xFFFFFFFFu : 0u;   /* sbb ebp,ebp */
            const uint32_t previousUFraction = uFraction;
            uFraction += SoftwareTriangle::s_attrA;     /* add ecx,[0x18ca1590] */
            const uint32_t uCarry = (uFraction < previousUFraction) ? 1u : 0u;
            uint64_t products = Pmulhw(colourIn, Uint64At((uint32_t)(lutHigh << 3)));  /* pmulhw mm,[eax*8] */
            texelPointer = texelPointer + SoftwareTriangle::s_texelStep[1 + (int32_t)vCarryMask] + uCarry;  /* adc ebx,[ebp*4+0x18cb8074] */
            products = Paddw(products, wrappingAccumulator);                    /* paddw mm,mm5 */
            saturatingAccumulator = Paddsw(saturatingAccumulator, saturatingStep);   /* paddsw mm4,mm6 */
            wrappingAccumulator = Paddw(wrappingAccumulator, wrappingStep);     /* paddw mm5,mm7 */
            return products;
        };

        /* a leading word pixel when the span starts at an odd word: test edi,2; je */
        if (pixelCursor & 2u) {
            uint64_t stepPixels = Step();
            Uint16At(pixelCursor) = PostWord(stepPixels);             /* mov word [edi],bp */
            pixelCursor += 2u;
        }

        /* the 8-pixel blocks: edi is biased by 0x10 (the stores are at edi-0x10 .. edi-4) */
        uint32_t blockCursor = pixelCursor + 0x10u;
        while ((int32_t)blockCursor <= (int32_t)spanEnd) {
            uint64_t firstStep = Step();
            uint64_t secondStep = Step();
            Uint32At(blockCursor - 0x10u) = PostDword(firstStep, secondStep);   /* movd [edi-0x10] */
            firstStep = Step();
            secondStep = Step();
            Uint32At(blockCursor - 0x0Cu) = PostDword(firstStep, secondStep);   /* movd [edi-0xc] */
            firstStep = Step();
            secondStep = Step();
            Uint32At(blockCursor - 0x08u) = PostDword(firstStep, secondStep);   /* movd [edi-8] */
            firstStep = Step();
            secondStep = Step();
            Uint32At(blockCursor - 0x04u) = PostDword(firstStep, secondStep);   /* movd [edi-4] */
            blockCursor += 0x10u;
        }

        /* the tail: k = (E - edi) / 2 pixels left, in the order of the jump table at 0x18CB8078: k/2 dword groups, then a word
         * group when k is odd */
        uint32_t tailCursor = blockCursor - 0x10u;
        uint32_t tailPixels = (spanEnd - tailCursor) >> 1;
        for (uint32_t group = 0; group < tailPixels / 2u; ++group) {
            uint64_t firstStep = Step();
            uint64_t secondStep = Step();
            Uint32At(tailCursor) = PostDword(firstStep, secondStep);            /* movd [edi],mm0; add edi,4 */
            tailCursor += 4u;
        }
        if (tailPixels & 1u) {
            uint64_t stepPixels = Step();
            Uint16At(tailCursor) = PostWord(stepPixels);              /* mov word [edi],bp; add edi,2 */
        }
    }
}

} // namespace

/*
 * 0x18C2E8CB: the software triangle routine. Called once per triangle by the software path of the landscape draw.
 * cdecl, five stack arguments (the caller pops them), returns nothing (the registers are restored by popal).
 */
void SoftwareTriangle::Draw(uint32_t vertex1, uint32_t vertex2, uint32_t vertex3, uint32_t texels, uint32_t shift)
{
    const NearestRounding rounding;                      /* fninit; fldcw [0x18CB7D9E] */
    uint32_t frame[5] = {vertex1, vertex2, vertex3, texels, shift};

    SoftwareTriangle::s_texelBase = frame[3];           /* mov ebp,[esp+0x30]; mov [0x18ca1538],ebp */

    uint32_t list = 0, count = 0;
    if (!ClipPolygon(frame, &list, &count))              /* call 0x18c2e90f; je epilogue */
        return;

    EdgeSetup(list, count, frame);                       /* lea ebp,[esp+0x24]; call 0x18c2ee83 */

    SoftwareTriangle::s_texelShift = frame[4];           /* mov ebp,[esp+0x34]; mov [0x18c3a73c],ebp */

    Rasterize();                                         /* call 0x18c2f639 */

    /* fldcw [0x18CB7D9C] and popal: NearestRounding restores the caller's state */
}

/* hook entry of 0x18C2E8CB */
void CC_CDECL S4R_SoftwareTriangle_Draw(uint32_t vertex1, uint32_t vertex2, uint32_t vertex3, uint32_t texels, uint32_t shift)
{
    SoftwareTriangle::Draw(vertex1, vertex2, vertex3, texels, shift);
}

} // namespace engine::gfxengine::landscape
