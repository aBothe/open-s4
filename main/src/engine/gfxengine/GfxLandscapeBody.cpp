/*
 * GfxLandscapeBody.cpp - the body of the landscape draw function of GfxEngine.dll, from 0x18C23568 (the non-Direct3D
 * path, after the surface call) and 0x18C23620 (the Direct3D path, after BeginScene). The blocks from 0x18C235D7 to
 * 0x18C23ADB are here; the blocks from 0x18C23ADB to the final ret are the range files (GfxLandscapeRange*.cpp), run by
 * the dispatcher (GfxLandscapeRun.cpp).
 *
 * Stack model: S[N / 4] is [esp+N] of the landscape draw function after its prologue (P). The prologue pushes four
 * registers and does `sub esp,0xF0`, so P is the stack pointer of the body, and the caller's arguments are at
 * [P+0x104] (arg1) and [P+0x108] (arg2). The surface call of the non-Direct3D path writes [P+0xF0] and [P+0xFC] as
 * out-pointers (0x18C23529..0x18C23546); the grid setter takes them as mode and flags.
 *
 * No recursion: BodyCore runs one block and returns the address of the next block (0x18C23ADB or a re-entry in this
 * file). Everything the next block needs goes back into the LandscapeBodyState, which the dispatcher keeps.
 *
 * Labels: each `L18Cxxxxx:` is the original address of the first instruction of that block; the gotos are the
 * original jumps. All variables are declared at the top, so no goto jumps over an initialisation.
 *
 * Owner: none of the classes of the rebuild (a function of GfxEngine's own globals); a free function in the engine namespace.
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/LandscapeBodyRanges.hpp"

namespace engine::gfxengine {

/* stdcall, this only: IDirect3DDevice7::BeginScene through the device's object (device +0x14, slot 5) */
typedef uint32_t(CC_STDCALL *BeginSceneFn)(void *self);

inline void **VTableOf(void *obj) { return *(void ***)obj; }

/* the 32-bit low part of an imul, as the original computes it */
static inline int32_t Imul(int32_t a, int32_t b) { return (int32_t)((uint32_t)a * (uint32_t)b); }

/* fistp with the default rounding (round to nearest, ties to even), as the original's x87 store does */
static inline int64_t RoundHalfEven(double x)
{
    double f = x < 0 ? -(double)(int64_t)(-x) : (double)(int64_t)x;   /* truncate toward zero */
    double d = x - f;
    int64_t r = (int64_t)f;
    if (d > 0.5 || (d == 0.5 && (r & 1)))
        r += (x < 0) ? -1 : 1;
    else if (d < -0.5 || (d == -0.5 && (r & 1)))
        r += (x < 0) ? -1 : 1;
    return r;
}

/* a byte of a tile record: edi holds the record's address (a 32-bit pointer in the original) */
static inline uint8_t TileByte(int32_t record, int offset)
{
    return ((const uint8_t *)(uintptr_t)(uint32_t)record)[offset];
}

/* the original's `and eax,0x80000007` with its fix-up for a negative result: the value of v modulo 8 in -7..7 */
static inline int32_t Mod8Fixup(int32_t v)
{
    uint32_t t = (uint32_t)v & 0x80000007u;
    if ((int32_t)t < 0)
        t = ((t - 1u) | 0xFFFFFFF8u) + 1u;
    return (int32_t)t;
}

/* leaves the body at addr: the registers and flags go back into the state; the dispatcher runs the block at addr */
static uint32_t SaveNext(LandscapeBodyState &st, uint32_t addr, int32_t eax, int32_t ebx, int32_t ecx, int32_t edx,
                         int32_t ebp, int32_t edi, int32_t esi, uint8_t cl, uint8_t al, uint8_t dl)
{
    st.eax = eax; st.ebx = ebx; st.ecx = ecx; st.edx = edx; st.ebp = ebp; st.edi = edi; st.esi = esi;
    st.cl = cl; st.al = al; st.dl = dl;
    return addr;
}

/* the draw returns result: the dispatcher stops at 0 */
static uint32_t Finish(LandscapeBodyState &st, bool result)
{
    st.result = result;
    return 0;
}

#define HANDOFF(addr) SaveNext(st, (addr), eax, ebx, ecx, edx, ebp, edi, esi, cl, al, dl)

/* one run of the body from entry (0x18C23568, 0x18C23620, 0x18C23590, 0x18C235D7), returns the next block's address
 * (0 when the draw has returned, with st.result). The stack and the registers are in st. */
uint32_t S4R_GfxLandscapeBodyStep(uint32_t entry, LandscapeBodyState &st)
{
    uint32_t *S = st.S;
    uint8_t *B = reinterpret_cast<uint8_t *>(S); /* byte view of the stack: [esp+0x13], [esp+0x2F], [esp+0x1B] */
    const uint32_t arg2 = S[0x108 / 4];
    int32_t eax = st.eax, ebx = st.ebx, ecx = st.ecx, edx = st.edx, ebp = st.ebp, edi = st.edi, esi = st.esi;
    uint8_t cl = st.cl, al = st.al, dl = st.dl;

    if (entry == 0x18C23568u || entry == 0x18C23620u)
        edi = (int32_t)S[0x38 / 4];   /* 0x18C234EA: the y offset of the frame seeds the loop of a new draw */
    if (entry == 0x18C235D7u)
        goto L18C235D7;
    if (entry == 0x18C23590u)
        goto L18C23590;
    if (entry == 0x18C23620u)
        goto L18C23620;
    if (entry == 0x18C23765u)
        goto L18C23765;

    /* 0x18C23568..0x18C2358D: the grid setter gets (mode, clip width + 1, clip height + 1, flags) */
    S4R_GfxSetLandscapeGrid(S[0xF0 / 4], (int32_t)RenderConfig().width + 1,
                            (int32_t)RenderConfig().height + 1, S[0xFC / 4]);
    goto L18C23590;

L18C23620:
    {
        /* 0x18C23620..0x18C2366A: the Direct3D entry. BeginScene is called on the object at device +0x14 (stdcall, this
         * only); the counter at device +0x708 must be zero, otherwise it is traced and the draw fails (0x18C23670).
         * A failed BeginScene is reported once here and again at 0x18C23665 (the second report), and the draw fails. */
        uint8_t *device = reinterpret_cast<uint8_t *>(GfxDevice::Current());
        uint32_t *counter = (uint32_t *)(device + 0x708);
        if (*counter != 0) {
            ((GfxTraceFn)IAT_PTR(0x18C31000))(0, (const char *)(uintptr_t)0x18C3A568, *counter);
            ReportError(0xFFFFFFFFu, (const char *)(uintptr_t)0x18C3A5AC);
            return Finish(st, false);
        }
        void *scene = *(void **)(device + 0x14);
        uint32_t hr = ((BeginSceneFn)VTableOf(scene)[0x14 / 4])(scene);   /* device slot 5 (+0x14) */
        if (hr != 0)
            ReportError(hr, (const char *)(uintptr_t)0x18C3A5AC);          /* 0x18C2364E */
        *counter = *counter + 1;                                            /* 0x18C23656 */
        if (hr == 0)
            goto L18C23590;
        ReportError(hr, (const char *)(uintptr_t)0x18C3A5AC);              /* 0x18C23665 .. 0x18C23558 */
        return Finish(st, false);
    }

L18C23590:
    /* 0x18C23590..0x18C235D1: the view origin, the row bias and the argument compared with the column limit */
    ebp = GAME_VAR(int32_t, 0x18C39028);
    edx = GAME_VAR(int32_t, 0x18C3901C);
    eax = (int32_t)S[0xD0 / 4];
    esi = GAME_VAR(int32_t, 0x18CA11D8);
    ebx = (int32_t)GAME_VAR(int32_t, 0x18C38FF8) >> 16;   /* 0x18C235A9 sar ebx,16 */
    ebp = ebp - ebx;
    ebx = (int32_t)arg2;                                   /* 0x18C235AE */
    ebp = ebp - edx;
    edx = -1;
    ebp = (int32_t)((uint32_t)ebp << 16);
    S[0xD8 / 4] = (uint32_t)ebp;
    S[0x78 / 4] = (uint32_t)edx;
    S[0xB8 / 4] = (uint32_t)ebx;
    if (ebx >= eax)
        return HANDOFF(0x18C254D6); /* 0x18C235D1 jge: the column is past the last one */

L18C235D7:
    /* 0x18C235D7..0x18C235E3: the first dirty-rectangle test; edi is the loop's running y offset (it is not reloaded here) */
    eax = (int32_t)S[0x54 / 4];
    B[0x13] = 1;                                           /* 0x18C235DB */
    if (eax == -1)
        return HANDOFF(0x18C23765);                 /* 0x18C235E3 je */

    /* 0x18C235E9..0x18C23610: the second test, only when the flag at [esp+0x2F] is set */
    if (B[0x2F] == 0)
        goto L18C236EF;
    eax = (int32_t)S[0x58 / 4];
    if (eax != 0)
        goto L18C2368C;
    ecx = (int32_t)S[0x50 / 4] + edi;
    ecx = ecx >> 16;
    if (ecx >= (int32_t)S[0x60 / 4])
        goto L18C2368C;
    edi = edi + (int32_t)S[0xA0 / 4];
    S[0x38 / 4] = (uint32_t)edi;
    return HANDOFF(0x18C254BF);                     /* 0x18C2361B jmp: the row epilogue (range C3) */

L18C2368C:
    /* 0x18C2368C..0x18C236EF: the rows of the clip, the column limit and the first table lookup of ebx */
    ecx = (int32_t)S[0x60 / 4];
    if (ecx != (int32_t)RenderConfig().height)
        goto L18C236F3;
    edx = (int32_t)S[0x50 / 4];
    ecx = edx + edx;
    edx = edi - ecx;
    edx = edx >> 16;
    if (edx <= eax)
        goto L18C236F3;
    edx = (int32_t)S[0x78 / 4];
    if (edx != -1)
        goto L18C236E7;
    if (ebx < 0)
        return HANDOFF(0x18C254D6);                 /* 0x18C236B5 jl */
    if (ebx >= (int32_t)LayerMapSize())
        return HANDOFF(0x18C254D6);                 /* 0x18C236C1 jge */
    {
        /* 0x18C236C7..0x18C236E1: edx = ebx + ((table byte * 0x66666667) >> 32) / 2, rounded to zero */
        int64_t p = (int64_t)0x66666667 * (int64_t)GAME_VAR(uint8_t, 0x18C76790 + ebx);
        int32_t hi = (int32_t)(p >> 32);
        hi >>= 1;
        hi += (int32_t)((uint32_t)hi >> 31);
        edx = hi + ebx;
        S[0x78 / 4] = (uint32_t)edx;
    }
    goto L18C236EF;

L18C236E7:
    if (ebx > edx)
        return HANDOFF(0x18C254D6);                 /* 0x18C236E9 jg */

L18C236EF:
    eax = (int32_t)S[0x58 / 4];

L18C236F3:
    if (eax != 0)
        goto L18C23706;
    ecx = (int32_t)S[0x50 / 4] + edi;
    ecx = ecx >> 16;
    if (ecx < (int32_t)S[0x60 / 4])
        goto L18C23760;

L18C23706:
    ecx = (int32_t)RenderConfig().height;
    if ((int32_t)S[0x60 / 4] != ecx)
        goto L18C23765;
    ecx = (int32_t)S[0x50 / 4];
    ecx = ecx + ecx;
    edi = edi - ecx;
    edi = edi >> 16;
    if (edi <= eax)
        goto L18C23765;
    edx = (int32_t)S[0x78 / 4];
    if (edx != -1)
        goto L18C2375C;
    if (ebx < 0)
        goto L18C23752;
    if (ebx >= (int32_t)LayerMapSize())
        goto L18C23752;
    {
        int64_t p = (int64_t)0x66666667 * (int64_t)GAME_VAR(uint8_t, 0x18C76790 + ebx);
        int32_t hi = (int32_t)(p >> 32);
        hi >>= 1;
        hi += (int32_t)((uint32_t)hi >> 31);
        edx = hi + ebx;
        S[0x78 / 4] = (uint32_t)edx;
    }
    goto L18C23765;

L18C23752:
    S[0x78 / 4] = 0;
    goto L18C23760;

L18C2375C:
    if (ebx <= edx)
        goto L18C23765;

L18C23760:
    B[0x13] = 0;

L18C23765:
    /* 0x18C23765..0x18C23789: the column flag from bit 0 of ebx; cl is the row-flag that the rest of the body reads */
    if ((ebx & 1) == 0)
        goto L18C23772;
    S[0x48 / 4] = (uint32_t)ebp;
    cl = 1;
    goto L18C23781;

L18C23772:
    ecx = (int32_t)S[0xDC / 4];
    ebp = ebp + ecx;
    cl = 0;
    S[0x48 / 4] = (uint32_t)ebp;

L18C23781:
    /* 0x18C23781..0x18C2378D: the flag at 0x18CA11F1 is cl, inverted when ebx is negative */
    if (ebx >= 0) {
        GAME_VAR(uint8_t, 0x18CA11F1) = cl;
    } else {
        GAME_VAR(uint8_t, 0x18CA11F1) = cl;
        cl = (cl == 0) ? 1 : 0;
        GAME_VAR(uint8_t, 0x18CA11F1) = cl;
    }

    /* 0x18C23796..0x18C237B5: the value saved at [esp+0x9C] is zero below the row limit */
    eax = GAME_VAR(int32_t, 0x18C3A510);
    edx = GAME_VAR(int32_t, 0x18CA11F4);
    S[0x9C / 4] = (uint32_t)edx;
    if (ebx < eax)
        S[0x9C / 4] = 0;

    /* 0x18C237B7..0x18C237E8: the tile index of this column (uses scaleX at [esp+0xE4]) */
    edx = (int32_t)S[0x104 / 4];                           /* 0x18C237BC: arg1 */
    eax = ebx - (ebx < 0 ? -1 : 0);                        /* cdq; sub eax,edx: ebx / 2 toward zero */
    ebp = eax >> 1;
    eax = (int32_t)S[0xE4 / 4];
    eax = eax + ebp;
    eax = eax + edx + 1;
    S[0x88 / 4] = (uint32_t)eax;
    eax = Imul(ebx, GAME_VAR(int32_t, 0x18CA07F8));
    eax = eax + ebp;
    eax = eax + edx;
    edx = 0;
    edx = (uint8_t)cl;
    S[0xD4 / 4] = (uint32_t)eax;
    S[0x4C / 4] = (uint32_t)edx;
    edx = edx + eax;

    /* 0x18C237F9..0x18C23811: the tile pointer edi and the row base of the second arg */
    eax = (int32_t)S[0xF4 / 4];
    edi = eax + edx * 4;
    edx = (int32_t)S[0x104 / 4];
    eax = edx + ebp;
    S[0x34 / 4] = (uint32_t)eax;

    /* 0x18C23811..0x18C23850: when the byte at [esp+0x13] is clear, the column offset of the view is recomputed */
    if (B[0x13] == 0) {
        ecx = (int32_t)S[0x5C / 4];
        eax = RenderConfig().width;
        if (ecx == eax) {
            /* 0x18C23826..0x18C2384F: edx = [0x88] + ((((view y - ecx) + edx) << 16) / W) - 1 */
            eax = GAME_VAR(int32_t, 0x18C39028);
            edx = (int32_t)S[0x54 / 4];
            eax = eax - ecx;
            ecx = (int32_t)S[0x88 / 4];
            eax = eax + edx;
            eax = (int32_t)((uint32_t)eax << 16);
            eax = eax / (int32_t)S[0xC0 / 4];              /* cdq; idiv [esp+0xC0] */
            edx = ecx + eax - 1;
            S[0x88 / 4] = (uint32_t)edx;
        } else {
            /* 0x18C23852..0x18C23887: the y step along the column, added to the tile pointer and the running sum */
            edx = (int32_t)S[0x54 / 4];
            eax = ecx;
            ecx = GAME_VAR(int32_t, 0x18C39028);
            eax = eax - ecx;
            ecx = (int32_t)S[0xC0 / 4];
            eax = eax - edx;
            eax = (int32_t)((uint32_t)eax << 16);
            eax = eax / ecx;                               /* cdq; idiv ecx */
            edx = (int32_t)S[0x34 / 4];
            edx = edx + eax;
            edi = edi + eax * 4;                           /* lea edi,[edi+eax*4] */
            eax = Imul(eax, ecx);
            ecx = (int32_t)S[0x48 / 4];
            S[0x34 / 4] = (uint32_t)edx;
            ecx = ecx + eax;
            S[0x48 / 4] = (uint32_t)ecx;
        }
        cl = GAME_VAR(uint8_t, 0x18CA11F1);                /* 0x18C23889 */
    }

    /* 0x18C2388F..0x18C238B1: the column parity bit xor the row flag, and |ebx| & 7 (signed fix-up) */
    B[0xBC] = (uint8_t)((((uint32_t)S[0x34 / 4] & 1u) ^ (uint32_t)cl));
    {
        int32_t absB = ebx < 0 ? (int32_t)(0u - (uint32_t)ebx) : ebx;   /* 0x18C2389E..0x18C238A8 */
        int32_t m = Mod8Fixup(absB);                       /* 0x18C238A5..0x18C238B1 */
        S[0x14 / 4] = (uint32_t)m;
        /* 0x18C238B5..0x18C238C7: st0 = m * 0x3396C + 0x3A514 (float), stored to 0x18C76784 */
        float v = (float)m * GAME_VAR(float, 0x18C3396C) + GAME_VAR(float, 0x18C3A514);
        GAME_VAR(float, 0x18C76784) = v;
        float f;
        if (cl != 0) {
            /* 0x18C238CF..0x18C238F5: the row-minus-ebp value, plus 0x18C33970 */
            eax = (int32_t)S[0x34 / 4] - ebp;
            int32_t m2 = Mod8Fixup(eax);
            S[0x14 / 4] = (uint32_t)m2;
            f = (float)m2 * GAME_VAR(float, 0x18C3396C) + GAME_VAR(float, 0x18C33970);
        } else {
            /* 0x18C238F7..0x18C23912: the same without the constant add */
            ecx = (int32_t)S[0x34 / 4] - ebp;
            int32_t m2 = Mod8Fixup(ecx);
            S[0x14 / 4] = (uint32_t)m2;
            f = (float)m2 * GAME_VAR(float, 0x18C3396C);
        }
        /* 0x18C23918..0x18C2392B: if f < 0x18C33978 then f += 0x18C3397C; f += 0x18C3A514; store 0x18C76788 */
        if (f < GAME_VAR(float, 0x18C33978))
            f = f + GAME_VAR(float, 0x18C3397C);
        f = f + GAME_VAR(float, 0x18C3A514);
        GAME_VAR(float, 0x18C76788) = f;
    }

    /* 0x18C23931..0x18C2394E: dl = 0 <= ebx < stride (before the increment); ebx is incremented and saved */
    ecx = GAME_VAR(int32_t, 0x18CA07F8);
    dl = (ebx >= 0 && ebx < ecx) ? 1 : 0;
    ebx = ebx + 1;
    S[0xF8 / 4] = (uint32_t)ebx;

    /* 0x18C23955..0x18C23965: the flag [esp+0x1B] is set for 0 <= ebx < stride, cleared otherwise */
    B[0x1B] = (ebx >= 0 && ebx < ecx) ? 1 : 0;

    /* 0x18C23965..0x18C2397D: ebx is reloaded from [esp+0x34]; al = 0 <= [0x4C] + ebx < stride */
    ebx = (int32_t)S[0x34 / 4];
    eax = (int32_t)S[0x4C / 4] + ebx;
    al = (eax >= 0 && eax < ecx) ? 1 : 0;
    ebp = (int32_t)S[0x9C / 4];
    B[0x13] = al;
    GAME_VAR(int32_t, 0x18CA11F8) = ebp;                   /* 0x18C2398A, before the branch below */
    if (dl == 0 || al == 0)
        goto L18C23A72;                                    /* 0x18C23990 / 0x18C23996 */

    /* 0x18C2399E..0x18C239C1: v = llrint(byte[edi] * 0x3A508 * 0x33974 * 0x3345C), low dword kept at [esp+0x64] */
    {
        float fb = (float)(uint32_t)TileByte(edi, 0);
        fb = fb * GAME_VAR(float, 0x18C3A508);
        fb = fb * GAME_VAR(float, 0x18C33974);
        fb = fb * GAME_VAR(float, 0x18C3345C);
        int64_t v = RoundHalfEven(fb);
        S[0x64 / 4] = (uint32_t)v;
    }
    ecx = ebp << 4;                                        /* 0x18C239AC shl ecx,4 */

    /* 0x18C239D3..0x18C23A0E: the table index from the three cell bytes, two 8-byte entries of 0x18C783DC/E0 */
    {
        uint32_t t;
        t = (uint32_t)TileByte(edi, 2);                    /* dl = [edi+2] */
        eax = (int32_t)((t >> 7) - 1u) & (int32_t)t;       /* shr eax,7; dec eax; and eax,edx */
        t = (uint32_t)TileByte(edi, 3);                    /* dl = [edi+3] */
        eax = eax & 0xF;
        ebx = (int32_t)t;
        edx = (int32_t)(t & 7u);
        ecx = ecx + eax;
        ebx = (int32_t)(((uint32_t)ebx >> 3) & 7u);
        edx = edx + ecx * 8;                               /* lea edx,[edx+ecx*8] */
        ecx = (int32_t)TileByte(edi, 1);                   /* xor ecx; mov cl,[edi+1] */
        eax = ebx + edx * 8;                               /* lea eax,[ebx+edx*8] */
        ebx = (int32_t)GAME_VAR(uint32_t, 0x18C783DC + (uint32_t)eax * 8);
        eax = (int32_t)GAME_VAR(uint32_t, 0x18C783E0 + (uint32_t)eax * 8);
        S[0x84 / 4] = (uint32_t)eax;
        eax = (int32_t)GAME_VAR(uint8_t, 0x18C33A8C + ecx); /* xor eax; mov al,[ecx+0x18C33A8C] */
        S[0x74 / 4] = (uint32_t)ebx;
        S[0x30 / 4] = (uint32_t)eax;
        dl = (TileByte(edi, 2) & 0x40) != 0 ? 1 : 0;       /* test dl,0x40; seta dl */
        B[0xC4] = dl;
    }
    if (eax == 0x1C)
        goto L18C23A3F;
    if (eax != 0x1D)
        goto L18C23AA1;

L18C23A3F:
    /* 0x18C23A3F..0x18C23A70: the entry of 0x18C793DC for the byte-3 index; below 0x3C it is the constant 0x10 */
    eax = (int32_t)TileByte(edi, 3);
    ecx = eax & 7;
    ebp = (int32_t)((uint32_t)ebp << 7);
    eax = (int32_t)((uint32_t)eax >> 3);
    ecx = ecx + ebp;
    eax = eax & 7;
    edx = eax + ecx * 8;
    eax = (int32_t)GAME_VAR(uint32_t, 0x18C793DC + (uint32_t)edx * 8) & 0xFF;
    if (eax > 0x3B)
        goto L18C23AA1;
    S[0x30 / 4] = 0x10;
    goto L18C23AA1;

L18C23A72:
    /* 0x18C23A72..0x18C23A99: the fallback values when the tile is outside the clip */
    ebx = (int32_t)GAME_VAR(uint32_t, 0x18C76B9C);
    ecx = (int32_t)GAME_VAR(uint32_t, 0x18C76BDC);
    S[0x64 / 4] = 0;
    S[0x30 / 4] = 7;
    S[0x74 / 4] = (uint32_t)ebx;
    S[0x84 / 4] = (uint32_t)ecx;
    B[0xC4] = 0;

L18C23AA1:
    /* 0x18C23AA1..0x18C23ABD: the last column sets the flag 0x18CA11F8 to 15 */
    edx = (int32_t)GAME_VAR(int32_t, 0x18C3A510) - 1;
    eax = (int32_t)S[0xB8 / 4];
    if (eax == edx)
        GAME_VAR(int32_t, 0x18CA11F8) = 0xF;

    /* 0x18C23ABD..0x18C23ACF: the tile pointer advances by one row of the stride; the flag at [esp+0x13] picks the path */
    eax = GAME_VAR(int32_t, 0x18CA07F8) << 2;
    S[0x14 / 4] = (uint32_t)eax;
    edi = edi + eax;
    S[0x70 / 4] = (uint32_t)edi;
    if (B[0x13] == 0)
        return HANDOFF(0x18C23BC9);                 /* 0x18C23AD5 je */

    /* 0x18C23ADB: the path with the flag at [esp+0x1B] starts the range A blocks */
    return HANDOFF(0x18C23ADB);
}

} // namespace engine::gfxengine
