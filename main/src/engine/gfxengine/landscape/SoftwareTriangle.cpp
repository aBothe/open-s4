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
        __asm__ volatile("stmxcsr %0" : "=m"(savedCsr_));
        __asm__ volatile("fnstcw %0" : "=m"(savedCw_));
        __asm__ volatile("ldmxcsr %0" : : "m"(csr));
        __asm__ volatile("fldcw %0" : : "m"(cw));
    }
    // Origin (inferred): hand-written asm: fldcw restore and popal in the original routine 0x18C2E8CB
    // Float to int: none
    ~NearestRounding()
    {
        __asm__ volatile("ldmxcsr %0" : : "m"(savedCsr_));
        __asm__ volatile("fldcw %0" : : "m"(savedCw_));
    }

private:
    uint32_t savedCsr_;
    uint16_t savedCw_;
};

/* one x87 result: rounded to single precision once */
inline float RF(float v)
{
    volatile float r = v;
    return r;
}

/* fistp dword: round to nearest-even; NaN, or out of the int32 range, gives the integer indefinite 0x80000000 */
inline int32_t FistDword(float v)
{
    if (!(v > -2147483904.0f && v < 2147483648.0f))
        return INT32_MIN;
    long long r = llrintf(v);
    if (r < -2147483648LL || r > 2147483647LL)
        return INT32_MIN;
    return (int32_t)r;
}

/* fistp word: round to nearest-even; out of the int16 range gives the integer indefinite 0x8000 */
inline int16_t FistWord(float v)
{
    if (!(v > -32769.0f && v < 32768.0f))
        return INT16_MIN;
    long long r = llrintf(v);
    if (r < -32768LL || r > 32767LL)
        return INT16_MIN;
    return (int16_t)r;
}

/* the static table at 0x18C3AB3C: a float per index, float(i) for i in -255..255 (read from the image; index may be negative) */
inline float TableF(int32_t index)
{
    return GAME_VAR(float, (uint32_t)(0x18C3AB3Cu + (uint32_t)index * 4u));
}

/* ---- MMX: lane-exact helpers on the 64-bit register image. Words are 16-bit, lane 0 is the low word. ---- */

inline uint16_t Wd(uint64_t v, int i) { return (uint16_t)(v >> (16 * i)); }
inline int16_t Sw(uint64_t v, int i) { return (int16_t)Wd(v, i); }

/* pmulhw: signed high halves of the lane products */
inline uint64_t Pmulhw(uint64_t a, uint64_t b)
{
    uint64_t r = 0;
    for (int i = 0; i < 4; ++i) {
        int32_t p = (int32_t)Sw(a, i) * (int32_t)Sw(b, i);
        r |= (uint64_t)(uint16_t)(p >> 16) << (16 * i);
    }
    return r;
}

/* paddw: wrapping lane add */
inline uint64_t Paddw(uint64_t a, uint64_t b)
{
    uint64_t r = 0;
    for (int i = 0; i < 4; ++i)
        r |= (uint64_t)(uint16_t)(Wd(a, i) + Wd(b, i)) << (16 * i);
    return r;
}

/* paddsw: signed saturating lane add */
inline uint64_t Paddsw(uint64_t a, uint64_t b)
{
    uint64_t r = 0;
    for (int i = 0; i < 4; ++i) {
        int32_t s = (int32_t)Sw(a, i) + (int32_t)Sw(b, i);
        if (s > 32767) s = 32767;
        if (s < -32768) s = -32768;
        r |= (uint64_t)(uint16_t)(int16_t)s << (16 * i);
    }
    return r;
}

/* psraw: arithmetic shift of each signed word */
inline uint64_t Psraw(uint64_t a, int n)
{
    uint64_t r = 0;
    for (int i = 0; i < 4; ++i)
        r |= (uint64_t)(uint16_t)(int16_t)(Sw(a, i) >> n) << (16 * i);
    return r;
}

/* packuswb dst, src: the four signed words of dst (bytes 0..3), then the four of src (bytes 4..7), saturated to 0..255 */
inline uint64_t Packuswb(uint64_t dst, uint64_t src)
{
    uint64_t r = 0;
    for (int i = 0; i < 4; ++i) {
        int32_t x = Sw(dst, i);
        uint64_t b = x < 0 ? 0u : (x > 255 ? 255u : (uint64_t)x);
        r |= b << (8 * i);
    }
    for (int i = 0; i < 4; ++i) {
        int32_t x = Sw(src, i);
        uint64_t b = x < 0 ? 0u : (x > 255 ? 255u : (uint64_t)x);
        r |= b << (8 * (4 + i));
    }
    return r;
}

/* pmaddwd: two dwords, each the sum of two signed word products (wrapping) */
inline uint64_t Pmaddwd(uint64_t a, uint64_t b)
{
    /* each product fits in int32; the sum wraps as the 32-bit add does (done unsigned: no signed overflow) */
    uint32_t d0 = (uint32_t)((int32_t)Sw(a, 0) * (int32_t)Sw(b, 0)) + (uint32_t)((int32_t)Sw(a, 1) * (int32_t)Sw(b, 1));
    uint32_t d1 = (uint32_t)((int32_t)Sw(a, 2) * (int32_t)Sw(b, 2)) + (uint32_t)((int32_t)Sw(a, 3) * (int32_t)Sw(b, 3));
    return (uint64_t)d0 | ((uint64_t)d1 << 32);
}

/* psrld: each dword shifted right logically by the count (the low 64 bits of the operand; 32 or more clears it) */
inline uint64_t Psrld(uint64_t a, uint64_t count)
{
    if (count > 31)
        return 0;
    uint32_t c = (uint32_t)count;
    uint32_t lo = (uint32_t)a >> c;
    uint32_t hi = (uint32_t)(a >> 32) >> c;
    return (uint64_t)lo | ((uint64_t)hi << 32);
}

/* punpcklwd dst, m32: words dst.w0, src.w0, dst.w1, src.w1 (the memory operand is 32 bits) */
inline uint64_t Punpcklwd(uint64_t dst, uint32_t src)
{
    uint64_t r = 0;
    r |= (uint64_t)Wd(dst, 0);
    r |= (uint64_t)(src & 0xFFFFu) << 16;
    r |= (uint64_t)Wd(dst, 1) << 32;
    r |= (uint64_t)(src >> 16) << 48;
    return r;
}

/* punpckldq dst, m32: dwords dst.d0, src */
inline uint64_t Punpckldq(uint64_t dst, uint32_t src)
{
    return (dst & 0xFFFFFFFFull) | ((uint64_t)src << 32);
}

/* the pixel conversion of a dword group (two steps): psraw 6, packuswb, the masks of 0x18CB8010..28, psrld, the pair merge */
inline uint32_t PostDword(uint64_t d1, uint64_t d2)
{
    uint64_t a = Psraw(d1, 6);
    uint64_t b = Psraw(d2, 6);
    uint64_t m = Packuswb(a, b);            /* packuswb mm0,mm1 */
    uint64_t m1 = m;                        /* movq mm1,mm0 */
    uint64_t m0 = m & SoftwareTriangle::MaskLow();   /* pand mm0,[8010] */
    m0 = Pmaddwd(m0, SoftwareTriangle::Multiplier());   /* pmaddwd mm0,[8018] */
    m1 = m1 & SoftwareTriangle::MaskHigh();           /* pand mm1,[8020] */
    m0 = m0 | m1;                                       /* por mm0,mm1 */
    m0 = Psrld(m0, SoftwareTriangle::ShiftCount());     /* psrld mm0,[8028] */
    uint64_t sh = m0 >> 16;                             /* movq mm1,mm0; psrlq mm1,16 */
    m0 = m0 | sh;                                       /* por mm0,mm1 */
    return (uint32_t)m0;                                /* movd [edi],mm0 */
}

/* the pixel conversion of a word group (one step): as the dword group, but only the low word is stored */
inline uint16_t PostWord(uint64_t d1)
{
    uint64_t a = Psraw(d1, 6);
    uint64_t m = Packuswb(a, a);            /* packuswb mm0,mm0 */
    uint64_t m1 = m;
    uint64_t m0 = m & SoftwareTriangle::MaskLow();
    m0 = Pmaddwd(m0, SoftwareTriangle::Multiplier());
    m1 = m1 & SoftwareTriangle::MaskHigh();
    m0 = m0 | m1;
    m0 = Psrld(m0, SoftwareTriangle::ShiftCount());
    return (uint16_t)(uint32_t)m0;          /* movd ebp,mm0; mov word [edi],bp */
}

/*
 * 0x18C2EAA5 (yAxis false) and 0x18C2EC94 (yAxis true): the vertex where the edge A-B crosses the bound at boundAddr.
 * The new vertex comes from the pool at 0x18CA1200 (0x20 bytes, the pointer advances); it is stored at [edi] and the new
 * edi (edi + 4) is returned. The clipped axis takes the bound value; the other two planar axes, and the two attributes at
 * +0x18 and +0x1C, are interpolated with t = (bound - A) / (B - A); the colour bytes at +0x10..+0x16 are the table values
 * interpolated and rounded.
 */
uint32_t ClipIntersect(uint32_t boundAddr, uint32_t vA, uint32_t vB, uint32_t edi, bool yAxis)
{
    const uint32_t ax = yAxis ? 4u : 0u;   /* the clipped axis (ec94: y; eaa5: x) */
    const uint32_t ox = yAxis ? 0u : 4u;   /* the other planar axis */

    /* fld [bound]; fsub [A.ax] -> st1 = bound - A; fld [B.ax]; fsub [A.ax] -> st0 = B - A; fdivp st(1) -> t */
    float bound = GAME_VAR(float, boundAddr);
    float ca = GAME_VAR(float, vA + ax);
    float cb = GAME_VAR(float, vB + ax);
    float num = RF(bound - ca);
    float den = RF(cb - ca);
    float t = RF(num / den);

    /* (B - A) * t + A, with the operands in the order of the original: fsub, fmul st(1), fadd */
    auto Lerp = [&](uint32_t off) -> float {
        float pa = GAME_VAR(float, vA + off);
        float pb = GAME_VAR(float, vB + off);
        float d = RF(pb - pa);
        float m = RF(d * t);
        return RF(m + pa);
    };

    /* the pool: 0x18CA1200 is the next free vertex; [edi] = the new vertex; edi += 4 */
    uint32_t nv = SoftwarePoolCursor();      /* mov esi,[0x18ca1200] */
    SoftwarePoolCursor() = nv + 0x20u;       /* add [0x18ca1200],0x20 */
    GAME_VAR(uint32_t, edi) = nv;                      /* mov [edi],esi */
    edi += 4u;

    GAME_VAR(uint32_t, nv + ax) = GAME_VAR(uint32_t, boundAddr);   /* the clipped axis = the bound bits */
    GAME_VAR(float, nv + ox) = Lerp(ox);                           /* 0x18CA1200 block: +4 (eaa5) or +0 (ec94) */
    GAME_VAR(float, nv + 0x18) = Lerp(0x18u);
    GAME_VAR(float, nv + 0x1C) = Lerp(0x1Cu);

    /* the colour bytes: I = fistp( (T[B.b] - T[A.b]) * t + T[A.b] ); packed as ((I12 << 8) | I11) << 8 | I10 */
    auto IB = [&](uint32_t byteOff) -> int32_t {
        float ta = TableF((int32_t)GAME_VAR(uint8_t, vA + byteOff));
        float tb = TableF((int32_t)GAME_VAR(uint8_t, vB + byteOff));
        float d = RF(tb - ta);
        float m = RF(d * t);
        float r = RF(m + ta);
        return FistDword(r);
    };
    uint32_t w = (uint32_t)IB(0x12);     /* 0x18CA1510/0x18CA1504 */
    w <<= 8;
    w |= (uint32_t)IB(0x11);             /* 0x18CA1514/0x18CA1508 */
    w <<= 8;
    w |= (uint32_t)IB(0x10);             /* 0x18CA1518/0x18CA150C */
    GAME_VAR(uint32_t, nv + 0x10) = w;   /* mov [esi+0x10],ebx */

    uint32_t w2 = (uint32_t)IB(0x16);    /* 0x18CA1528/0x18CA151C */
    w2 <<= 8;
    w2 |= (uint32_t)IB(0x15);            /* 0x18CA152C/0x18CA1520 */
    w2 <<= 8;
    w2 |= (uint32_t)IB(0x14);            /* 0x18CA1530/0x18CA1524 */
    GAME_VAR(uint32_t, nv + 0x14) = w2;  /* mov [esi+0x14],ebx */
    return edi;
}

/*
 * 0x18C2E90F: the clip of one polygon pass. list[0..count] is the input (list[count] is the closing copy, written by the
 * caller). Each edge (A = list[i], B = list[i+1]) emits A when it is inside (the bound test is unsigned, "ja" = outside)
 * and the crossings with the bounds. The intersection order and the sign tests reproduce the original branches. Returns
 * the output edi.
 */
uint32_t ClipPass(uint32_t list, uint32_t count, uint32_t edi, bool yAxis)
{
    const uint32_t ax = yAxis ? 4u : 0u;
    const uint32_t hiAddr = (uint32_t)(uintptr_t)(yAxis ? &Grid::s_height : &Grid::s_width);   /* the upper bound */
    const uint32_t loAddr = (uint32_t)(uintptr_t)&SoftwareTriangle::kClipLowerBound;

    uint32_t esi = list;
    for (uint32_t n = count; n != 0; --n, esi += 4u) {
        uint32_t A = GAME_VAR(uint32_t, esi);       /* ecx */
        uint32_t B = GAME_VAR(uint32_t, esi + 4u);  /* edx */
        uint32_t a = GAME_VAR(uint32_t, A + ax);    /* eax: A's clipped axis, raw bits */
        uint32_t b = GAME_VAR(uint32_t, B + ax);    /* ebx */
        uint32_t hi = GAME_VAR(uint32_t, hiAddr);

        if (a <= hi) {                               /* 0x18C2E92A..0x18C2E937: ja not taken: A is inside */
            GAME_VAR(uint32_t, edi) = A;             /* mov [edi],ecx */
            edi += 4u;
            if (b > hi) {                            /* 0x18C2E93C: B outside */
                if ((int32_t)b < (int32_t)hi)        /* 0x18C2E953: jl: B below the range */
                    edi = ClipIntersect(loAddr, A, B, edi, yAxis);
                else
                    edi = ClipIntersect(hiAddr, A, B, edi, yAxis);
            }
        } else if (b <= hi) {                        /* 0x18C2E975: A outside, B inside */
            if ((int32_t)a < 0)                      /* test eax,eax; jl */
                edi = ClipIntersect(loAddr, A, B, edi, yAxis);
            else
                edi = ClipIntersect(hiAddr, A, B, edi, yAxis);
        } else {                                     /* both outside */
            if ((int32_t)b < (int32_t)hi) {          /* 0x18C2E9AD: B below */
                if ((int32_t)a >= 0) {               /* jl skipped: A not below: HI, then LO */
                    edi = ClipIntersect(hiAddr, A, B, edi, yAxis);
                    edi = ClipIntersect(loAddr, A, B, edi, yAxis);
                }
            } else {                                 /* 0x18C2E993: B above */
                if ((int32_t)a < 0) {                /* jge not taken: A below: LO, then HI */
                    edi = ClipIntersect(loAddr, A, B, edi, yAxis);
                    edi = ClipIntersect(hiAddr, A, B, edi, yAxis);
                }
            }
        }
    }
    return edi;
}

/*
 * 0x18C2E90F with its caller's sequence: pass X (input the three arguments, output at 0x18CA1384), then pass Y (input
 * the first output, output after it). The closing copies (list[count] = list[0]) are written before each pass. Returns
 * false when the polygon is empty (the original "je" to the epilogue).
 */
bool ClipPolygon(uint32_t *frame, uint32_t *outList, uint32_t *outCount)
{
    const uint32_t list1 = 0x18CA1384u;

    SoftwarePoolCursor() = 0x18CA1204u;   /* the pool restarts */
    frame[3] = frame[0];                            /* closing copy: mov [esi+3*4],edx (overwrites arg4's slot) */
    uint32_t e1 = ClipPass((uint32_t)(uintptr_t)frame, 3u, list1, false);
    uint32_t n1 = (e1 - list1) >> 2;
    if (n1 == 0) {
        *outList = list1;
        *outCount = 0;
        return false;
    }

    GAME_VAR(uint32_t, list1 + n1 * 4u) = GAME_VAR(uint32_t, list1);   /* pass Y closing copy */
    uint32_t out2 = e1 + 4u;                                            /* add edi,4 */
    uint32_t e2 = ClipPass(list1, n1, out2, true);
    uint32_t n2 = (e2 - out2) >> 2;
    *outList = out2;
    *outCount = n2;
    return n2 != 0;
}

/*
 * 0x18C2F491: the gradients of the triangle, from its three original vertices tri[0..2] (before the scaling in
 * EdgeSetup). K = 128 / det with det = (x0-x2)(y1-y2) - (x1-x2)(y0-y2). Each colour channel gradient, as a word:
 *   channel 0x12 -> 0x18CB8004, 0x11 -> 0x18CB8002, 0x10 -> 0x18CB8000 (scale K);
 *   channel 0x16 -> 0x18CB800C, 0x15 -> 0x18CB800A, 0x14 -> 0x18CB8008 (scale K/2);
 * and the attributes at +0x18 and +0x1C, as dwords rotated by 16 (scale K*2^18/2 = 2^24/det): 0x18CA1590 and 0x18CA1594.
 * Returns count (eax).
 */
uint32_t TriangleGradient(const uint32_t *tri, uint32_t count)
{
    const uint32_t v0 = tri[0], v1 = tri[1], v2 = tri[2];

    /* fld y0; fsub y2; fld y1; fsub y2; fld x0; fsub x2; fmul st(1) ... */
    float a1 = RF(GAME_VAR(float, v0 + 4) - GAME_VAR(float, v2 + 4));   /* y0 - y2 */
    float a2 = RF(GAME_VAR(float, v1 + 4) - GAME_VAR(float, v2 + 4));   /* y1 - y2 */
    float a3 = RF(GAME_VAR(float, v0) - GAME_VAR(float, v2));           /* x0 - x2 */
    float m1 = RF(a3 * a2);
    float bx = RF(GAME_VAR(float, v1) - GAME_VAR(float, v2));           /* x1 - x2 */
    float m2 = RF(bx * a1);
    float det = RF(m1 - m2);                                           /* fsubp st(1) */
    float K = RF(SoftwareTriangle::GradientNumerator() / det);          /* fdivrp: 128 / det */

    /* one channel: (c(V0) - c(V2)) * a2 - (c(V1) - c(V2)) * a1, times k, as a word */
    auto Grad = [&](uint32_t off, float k) -> int16_t {
        float c1 = TableF((int32_t)GAME_VAR(uint8_t, v0 + off) - (int32_t)GAME_VAR(uint8_t, v2 + off));
        float p1 = RF(c1 * a2);
        float c2 = TableF((int32_t)GAME_VAR(uint8_t, v1 + off) - (int32_t)GAME_VAR(uint8_t, v2 + off));
        float p2 = RF(c2 * a1);
        float num = RF(p1 - p2);
        return FistWord(RF(num * k));
    };
    SoftwareTriangle::GradientWord(0x12 - 0x10) = Grad(0x12, K);
    SoftwareTriangle::GradientWord(0x11 - 0x10) = Grad(0x11, K);
    SoftwareTriangle::GradientWord(0x10 - 0x10) = Grad(0x10, K);
    float K1 = RF(K * SoftwareTriangle::HalfConstant());                /* fmul [0.5] */
    SoftwareTriangle::GradientWord(0x16 - 0x10) = Grad(0x16, K1);
    SoftwareTriangle::GradientWord(0x15 - 0x10) = Grad(0x15, K1);
    SoftwareTriangle::GradientWord(0x14 - 0x10) = Grad(0x14, K1);
    float K2 = RF(K1 * SoftwareTriangle::FixedScale());                 /* fmul [2^18] */

    /* one attribute: (A(V0) - A(V2)) * a2 - (A(V1) - A(V2)) * a1, times K2, as a dword rotated by 16 */
    auto Attr = [&](uint32_t off) -> uint32_t {
        float p = RF(GAME_VAR(float, v0 + off) - GAME_VAR(float, v2 + off));
        float pa = RF(p * a2);
        float q = RF(GAME_VAR(float, v1 + off) - GAME_VAR(float, v2 + off));
        float qa = RF(q * a1);
        float num = RF(pa - qa);
        uint32_t g = (uint32_t)FistDword(RF(num * K2));
        return (g << 16) | (g >> 16);                                  /* rol dword,0x10 */
    };
    AttrA() = Attr(0x18);
    AttrB() = Attr(0x1C);
    return count;
}

/*
 * One colour channel of one edge, for all of its rows: 0x18C2EE83's channel blocks, e.g. 0x18C2F0DA..0x18C2F172 (channel
 * 0x12, array +0x3C00). slope = fistp( T[c(B) - c(A)] * inv * C ) with C = 2^23 (shift 7) or 2^22 (shift 6); the
 * accumulator starts at c(A) << shift, in 32.32 fixed point; each row stores the integer high part, then adds the slope.
 */
void EdgeChannel(uint32_t rowBase, uint32_t top, uint32_t bot, uint32_t ch, uint32_t arrOff, uint32_t shift,
                 uint32_t constAddr, float inv, int32_t rows)
{
    int32_t diff = (int32_t)GAME_VAR(uint8_t, bot + ch) - (int32_t)GAME_VAR(uint8_t, top + ch);
    float c = TableF(diff);
    float ci = RF(c * inv);                                  /* fmul st(2): inv is st2 */
    float cf = RF(ci * GAME_VAR(float, constAddr));          /* fmul [C] */
    int32_t slope = FistDword(cf);                           /* fistp [0x18ca1598] */

    uint32_t start = (uint32_t)GAME_VAR(uint8_t, top + ch) << shift;  /* movzx; shl eax,shift */
    uint64_t acc = (uint64_t)start << 32;                             /* eax:edx = start:0 */
    uint64_t slopeLL = ((uint64_t)(uint32_t)(slope >> 16) << 32) | ((uint32_t)slope << 16);
    for (int32_t r = 0; r < rows; ++r) {
        GAME_VAR(uint32_t, rowBase + arrOff + 4u * (uint32_t)r) = (uint32_t)(acc >> 32);
        acc += slopeLL;                                              /* add edx,ecx; adc eax,ebx */
    }
}

/*
 * 0x18C2EE83: for the clipped list (count entries, the closing copy after them), the gradients and the per-row tables of
 * every edge. Steps: the closing copy; 0x18C2F491; the scaling of each vertex in place (x += 2^27 bits, i.e. x * 2^16;
 * attributes +0x18 and +0x1C += 0xC000000, i.e. * 2^24); then each consecutive pair of the list is an edge. The edge
 * goes to the left table (0x18CA159C) when it climbs (the second vertex is the top), else to the right table (0x18CAC99C).
 * Each row gets the integer x; a left edge also gets the attributes and the colour channels (the arrays at +0x1400 ..
 * +0xA000 from the row).
 */
void EdgeSetup(uint32_t list, uint32_t count, const uint32_t *tri)
{
    GAME_VAR(uint32_t, list + count * 4u) = GAME_VAR(uint32_t, list);   /* mov [esi+eax*4],ebx */
    uint32_t n = TriangleGradient(tri, count);                          /* call 0x18c2f491; eax = count */

    for (uint32_t i = 0; i < n; ++i) {                                  /* 0x18C2EE91..0x18C2EEAB */
        uint32_t v = GAME_VAR(uint32_t, list + 4u * i);
        GAME_VAR(uint32_t, v) += 0x8000000u;
        GAME_VAR(uint32_t, v + 0x18) += 0xC000000u;
        GAME_VAR(uint32_t, v + 0x1C) += 0xC000000u;
    }

    SoftwareTriangle::MinY() = 0x7FFF;             /* minY */
    SoftwareTriangle::MaxY() = (int32_t)0xFFFF8001u;   /* maxY */

    for (uint32_t i = 0; i < n; ++i) {                  /* the pair loop: esi = list + 4i; pairs (esi, esi + 4) */
        uint32_t P = GAME_VAR(uint32_t, list + 4u * i);
        uint32_t Q = GAME_VAR(uint32_t, list + 4u * i + 4u);
        int32_t qy = (int32_t)GAME_VAR(uint32_t, Q + 4);
        uint32_t top, bot, edi;
        if (qy > (int32_t)GAME_VAR(uint32_t, P + 4)) {  /* jg: no swap, right table */
            top = P;
            bot = Q;
            edi = 0x18CAC99Cu;
        } else if (qy == (int32_t)GAME_VAR(uint32_t, P + 4)) {  /* je 0x18c2f484: a flat edge */
            continue;
        } else {                                       /* swap: left table */
            top = Q;
            bot = P;
            edi = 0x18CA159Cu;
        }

        /* fld top.y; fistp Y0; fld bot.y; fistp Y1; min/max; rows = Y1 - Y0 */
        int32_t Y0 = FistDword(GAME_VAR(float, top + 4));
        int32_t Y1 = FistDword(GAME_VAR(float, bot + 4));
        if (Y1 > SoftwareTriangle::MaxY())
            SoftwareTriangle::MaxY() = Y1;
        if (Y0 < SoftwareTriangle::MinY())
            SoftwareTriangle::MinY() = Y0;
        int32_t rows = (int32_t)((uint32_t)Y1 - (uint32_t)Y0);
        if (rows <= 0)
            continue;

        /* fld bot.y; fsub top.y; fdivr [1.0]: inv = 1 / dy */
        float dy = RF(GAME_VAR(float, bot + 4) - GAME_VAR(float, top + 4));
        float inv = RF(SoftwareTriangle::InverseNumerator() / dy);

        uint32_t rowBase = edi + (uint32_t)Y0 * 4u;          /* lea edi,[edi+edx*4] */
        SoftwareTriangle::RowBase() = rowBase;

        /* t0 = ((Y0 + 0.5) - top.y) * inv; X0 = top.x + t0 * dx (dx = bot.x - top.x); stored in 16.16 after the 0x8000 bias */
        float yf = (float)Y0;                                       /* fild: exact */
        float s1 = RF(yf + SoftwareTriangle::PixelCentre());
        float s2 = RF(s1 - GAME_VAR(float, top + 4));
        float t0 = RF(s2 * inv);
        float sx = GAME_VAR(float, top);
        float bx = GAME_VAR(float, bot);
        float dx = RF(bx - sx);
        float mdx = RF(t0 * dx);
        int32_t bias = ((int32_t)rowBase < (int32_t)0x18CAC99C) ? 0x8000 : -0x8000;   /* jl: left table */
        float xf = RF(sx + mdx);
        int32_t X0 = FistDword(xf);                                 /* fistp [0x18ca1568] */
        uint32_t x16 = (uint32_t)bias + (uint32_t)X0;               /* add eax,[0x18ca1568] */
        uint32_t accL = x16 << 16;                                  /* mov edx,eax; shl edx,16 */
        uint32_t accH = (uint32_t)((int32_t)x16 >> 16);             /* sar eax,16 */
        uint64_t acc = ((uint64_t)accH << 32) | accL;

        float sl = RF(dx * inv);                                    /* fmul st(2): dx * inv */
        int32_t slope = FistDword(sl);                              /* fistp [0x18ca156c] */
        uint64_t slopeLL = ((uint64_t)(uint32_t)(slope >> 16) << 32) | ((uint32_t)slope << 16);

        for (int32_t r = 0; r < rows; ++r) {                        /* the X rows: integer parts */
            GAME_VAR(uint32_t, rowBase + 4u * (uint32_t)r) = (uint32_t)(acc >> 32);
            acc += slopeLL;
        }

        if ((int32_t)rowBase >= (int32_t)0x18CAC99C)               /* jge: right table: no attributes */
            continue;

        /* the attributes at +0x18 and +0x1C: start = top + t0 * d, slope = d * inv, d = bot - top */
        float a18 = GAME_VAR(float, top + 0x18);
        float b18 = GAME_VAR(float, bot + 0x18);
        float d18 = RF(b18 - a18);
        float v18f = RF(a18 + RF(t0 * d18));
        int32_t V18 = FistDword(v18f);                              /* [0x18ca1570] */
        int32_t S18 = FistDword(RF(d18 * inv));                     /* [0x18ca1578] */

        float a1c = GAME_VAR(float, top + 0x1C);
        float b1c = GAME_VAR(float, bot + 0x1C);
        float d1c = RF(b1c - a1c);
        float v1cf = RF(a1c + RF(t0 * d1c));
        int32_t V1c = FistDword(v1cf);                              /* [0x18ca1574] */
        int32_t S1c = FistDword(RF(d1c * inv));                     /* [0x18ca157c] */

        uint32_t e18 = (uint32_t)V18, c18 = (uint32_t)S18;
        uint32_t e1c = (uint32_t)V1c, c1c = (uint32_t)S1c;
        for (int32_t r = 0; r < rows; ++r) {                        /* 0x18C2F059..0x18C2F0D8 */
            GAME_VAR(uint32_t, rowBase + 0x1400u + 4u * (uint32_t)r) = e18;
            e18 += c18;
            GAME_VAR(uint32_t, rowBase + 0x2800u + 4u * (uint32_t)r) = e1c;
            e1c += c1c;
        }

        /* the colour channels: 0x12 -> +0x3C00 (shift 7), 0x11 -> +0x5000 (7), 0x10 -> +0x6400 (7),
         * 0x16 -> +0x7800 (6), 0x15 -> +0x8C00 (6), 0x14 -> +0xA000 (6); constants 0x18C3A704 (2^23) and 0x18C3A708 (2^22) */
        EdgeChannel(rowBase, top, bot, 0x12, 0x3C00u, 7u, (uint32_t)(uintptr_t)&SoftwareTriangle::kColourScale, inv, rows);
        EdgeChannel(rowBase, top, bot, 0x11, 0x5000u, 7u, (uint32_t)(uintptr_t)&SoftwareTriangle::kColourScale, inv, rows);
        EdgeChannel(rowBase, top, bot, 0x10, 0x6400u, 7u, (uint32_t)(uintptr_t)&SoftwareTriangle::kColourScale, inv, rows);
        EdgeChannel(rowBase, top, bot, 0x16, 0x7800u, 6u, (uint32_t)(uintptr_t)&SoftwareTriangle::kHalfColourScale, inv, rows);
        EdgeChannel(rowBase, top, bot, 0x15, 0x8C00u, 6u, (uint32_t)(uintptr_t)&SoftwareTriangle::kHalfColourScale, inv, rows);
        EdgeChannel(rowBase, top, bot, 0x14, 0xA000u, 6u, (uint32_t)(uintptr_t)&SoftwareTriangle::kHalfColourScale, inv, rows);
    }
}

/*
 * 0x18C2F639: the span rasteriser. For each row minY..maxY-1 the span runs from the left table's x to the right table's x
 * (both inclusive). The texel pointer ebx (from arg4 and the row's u and v integer parts) advances by the carry of the
 * fraction adds and the table entries 0x18CB8074 / 0x18CB8070 (written here from the slopes). Each step fetches the texel
 * byte, takes the LUT qword at (eax*8) where eax = (LUT high part, low byte = texel), multiplies the colour accumulator by
 * it and adds the second accumulator. Two steps make one dword of two 16-bit pixels; a span starting at an odd word takes
 * one word pixel first, and the tail is the k-pixel case of the original's jump table at 0x18CB8078.
 */
void Rasterize()
{
    const int32_t minY = SoftwareTriangle::MinY();
    const int32_t rows = SoftwareTriangle::MaxY() - minY;
    if (rows <= 0)
        return;                                                   /* jle 0x18c2fde9: emms; ret */

    const uint32_t sh = SoftwareTriangle::s_texelShift & 31u;      /* shl r,cl uses cl & 31 */
    const uint32_t pitch = Grid::s_pitch;

    /* the texel increments: 0x18CB8074 = slope18 + (slope1c << s); 0x18CB8070 = that + (1 << s) */
    uint32_t tpos = (uint32_t)(int32_t)AttrAHalf()
                    + (((uint32_t)(int32_t)AttrBHalf()) << sh);
    SoftwareTriangle::TexelStep() = tpos;
    uint32_t tneg = tpos + (1u << sh);
    SoftwareTriangle::TexelStepPlusOne() = tneg;

    uint32_t fb = Grid::s_target + (uint32_t)minY * pitch;   /* imul ebx; add edi,eax */
    uint32_t leftRow = 0x18CA159Cu + (uint32_t)minY * 4u;                    /* lea esi,[ebx*4+0x18ca159c] */

    for (int32_t r = 0; r < rows; ++r, leftRow += 4u, fb += pitch) {
        const uint32_t rowPtr = leftRow;                                       /* esi */
        const uint32_t left = GAME_VAR(uint32_t, rowPtr);
        const uint32_t right = GAME_VAR(uint32_t, rowPtr + 0xB400u);         /* the right table, 0x18CAC99C */
        if ((int32_t)right < (int32_t)left)                                   /* jl: empty span */
            continue;

        const uint32_t width = right - left;
        uint32_t P = fb + left * 2u;                                          /* lea edi,[edi+eax*2] */
        const uint32_t E = P + width * 2u + 2u;                               /* lea eax,[edi+ecx*2+2]: one past */

        /* the texel pointer: arg4 + u_int + (v_int << s) */
        uint32_t ebx = SoftwareTriangle::TexelBase()
                       + (uint32_t)(int32_t)GAME_VAR(int16_t, rowPtr + 0x1402u)
                       + (((uint32_t)(int32_t)GAME_VAR(int16_t, rowPtr + 0x2802u)) << sh);

        /* the colour accumulators: mm4 = (c10.w0, c11.w0, c12.w0, c12.w1), mm5 = (c14.w0, c15.w0, c16.w0, c16.w1) */
        uint64_t mm4 = (uint64_t)GAME_VAR(uint32_t, rowPtr + 0x6400u);       /* movd */
        mm4 = Punpcklwd(mm4, GAME_VAR(uint32_t, rowPtr + 0x5000u));
        mm4 = Punpckldq(mm4, GAME_VAR(uint32_t, rowPtr + 0x3C00u));
        uint64_t mm5 = (uint64_t)GAME_VAR(uint32_t, rowPtr + 0xA000u);
        mm5 = Punpcklwd(mm5, GAME_VAR(uint32_t, rowPtr + 0x8C00u));
        mm5 = Punpckldq(mm5, GAME_VAR(uint32_t, rowPtr + 0x7800u));
        const uint64_t mm6 = SoftwareTriangle::GradientQwordLow();
        const uint64_t mm7 = SoftwareTriangle::GradientQwordHigh();

        /* the fraction accumulators: ecx = u frac (<<16), esi = v frac (<<16); eax = LUT high part */
        uint32_t ecx = GAME_VAR(uint32_t, rowPtr + 0x1400u) << 16;
        uint32_t esiV = GAME_VAR(uint32_t, rowPtr + 0x2800u) << 16;
        uint32_t eax = (uint32_t)(TemplateWordSigned() >> 3);

        /* one step: returns the pixel's four lanes; advances the accumulators and the texel pointer */
        auto Step = [&]() -> uint64_t {
            uint64_t src = mm4;                                                /* movq mm,mm4 */
            eax = (eax & 0xFFFFFF00u) | (uint32_t)GAME_VAR(uint8_t, ebx);      /* mov al,[ebx] */
            const uint32_t oldV = esiV;
            esiV += AttrB();                            /* add esi,[0x18ca1594] */
            const uint32_t ebpMask = (esiV < oldV) ? 0xFFFFFFFFu : 0u;         /* sbb ebp,ebp */
            const uint32_t oldU = ecx;
            ecx += AttrA();                             /* add ecx,[0x18ca1590] */
            const uint32_t cfU = (ecx < oldU) ? 1u : 0u;
            uint64_t d = Pmulhw(src, GAME_VAR(uint64_t, (uint32_t)(eax << 3)));  /* pmulhw mm,[eax*8] */
            ebx = ebx + SoftwareTriangle::TexelStepAt(ebpMask << 2) + cfU;  /* adc ebx,[ebp*4+0x18cb8074] */
            d = Paddw(d, mm5);                                                 /* paddw mm,mm5 */
            mm4 = Paddsw(mm4, mm6);                                            /* paddsw mm4,mm6 */
            mm5 = Paddw(mm5, mm7);                                             /* paddw mm5,mm7 */
            return d;
        };

        /* a leading word pixel when the span starts at an odd word: test edi,2; je */
        if (P & 2u) {
            uint64_t d = Step();
            GAME_VAR(uint16_t, P) = PostWord(d);                               /* mov word [edi],bp */
            P += 2u;
        }

        /* the 8-pixel blocks: edi is biased by 0x10 (the stores are at edi-0x10 .. edi-4) */
        uint32_t bias = P + 0x10u;
        while ((int32_t)bias <= (int32_t)E) {
            uint64_t d1 = Step();
            uint64_t d2 = Step();
            GAME_VAR(uint32_t, bias - 0x10u) = PostDword(d1, d2);              /* movd [edi-0x10] */
            d1 = Step();
            d2 = Step();
            GAME_VAR(uint32_t, bias - 0x0Cu) = PostDword(d1, d2);              /* movd [edi-0xc] */
            d1 = Step();
            d2 = Step();
            GAME_VAR(uint32_t, bias - 0x08u) = PostDword(d1, d2);              /* movd [edi-8] */
            d1 = Step();
            d2 = Step();
            GAME_VAR(uint32_t, bias - 0x04u) = PostDword(d1, d2);              /* movd [edi-4] */
            bias += 0x10u;
        }

        /* the tail: k = (E - edi) / 2 pixels left, in the order of the jump table at 0x18CB8078: k/2 dword groups, then a word
         * group when k is odd */
        uint32_t tailP = bias - 0x10u;
        uint32_t k = (E - tailP) >> 1;
        for (uint32_t g = 0; g < k / 2u; ++g) {
            uint64_t d1 = Step();
            uint64_t d2 = Step();
            GAME_VAR(uint32_t, tailP) = PostDword(d1, d2);                     /* movd [edi],mm0; add edi,4 */
            tailP += 4u;
        }
        if (k & 1u) {
            uint64_t d = Step();
            GAME_VAR(uint16_t, tailP) = PostWord(d);                           /* mov word [edi],bp; add edi,2 */
        }
    }
}

} // namespace

/*
 * 0x18C2E8CB: the software triangle routine. Called once per triangle by the software path of the landscape draw.
 * cdecl, five stack arguments (the caller pops them), returns nothing (the registers are restored by popal).
 */
void SoftwareTriangle::Draw(uint32_t arg1, uint32_t arg2, uint32_t arg3, uint32_t arg4, uint32_t arg5)
{
    const NearestRounding rounding;                      /* fninit; fldcw [0x18CB7D9E] */
    uint32_t frame[5] = {arg1, arg2, arg3, arg4, arg5};

    SoftwareTriangle::TexelBase() = frame[3];           /* mov ebp,[esp+0x30]; mov [0x18ca1538],ebp */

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
