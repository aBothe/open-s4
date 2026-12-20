/*
 * GfxLandscapeRangeC2.cpp - the landscape draw body blocks of range C2, 0x18C2492B..0x18C24C21 (see LandscapeBodyRanges.hpp).
 *
 * Entry: 0x18C2492B (the fall-through from range C1). Every other label of the range is also accepted as an entry, so the
 * dispatcher can start at any jump target of the range; any other address is not an entry and ends the draw.
 *
 * Exits: a jump or a fall-through that leaves the range returns its target address (0x18C25300, 0x18C24FEE, 0x18C24FEA,
 * 0x18C24D43, 0x18C24C2B, 0x18C24C91, 0x18C24D39, 0x18C24C21). The registers and the stack are written back to the state.
 *
 * Stack model: S[N / 4] is [esp+N] of the landscape draw body (see GfxLandscapeBody.cpp). Pushed call arguments are
 * modelled as the addresses they were computed from (the body's own stack slots), so the callees write into the state.
 *
 * Calls:
 *   S4R_GfxLandscapeTile27AE0(device, index): `mov ecx,[0x18C664F4]; push eax; call 0x18C27AE0`. Thiscall with one stack
 *     argument; the callee ends with `ret 4`, so the caller does not pop. Verified from the callee's own ret (GfxLandscapeTile27AE0.cpp).
 *     Called with index in eax (0x18C249E6) or the constant 0x1D (0x18C24A3F); the device is the dword at 0x18C664F4.
 *   S4R_GfxLandscapeTileBE80(p1, p2, p3, p4, sel, out): cdecl with six stack arguments; the caller pops 0x18 (`add esp,0x18`
 *     at 0x18C24BB6). Verified from the callee's own ret (GfxLandscapeTileBE80.cpp) and from the pushes at 0x18C24B91..0x18C24BAC:
 *       p1 = &[esp+0x30], p2 = &[esp+0x3C], p3 = &[esp+0x6C], p4 = &byte 0x18CA11F0, sel = 1, out = &[esp+0x24].
 *     The pointer values were derived from the esp offsets of each push (the lea forms are computed between pushes).
 *
 * Registers after a call: the callees' register effects are not modelled. eax after the BE80 call takes its return value
 * (its low byte is then replaced by the flag at 0x18CA11F0, as the original's `mov al,[...]` does). ecx, edx and the other
 * caller-saved registers (ecx, edx) keep their values from before the call. The blocks after the BE80 call overwrite ecx and
 * edx before they read them; the exits 0x18C24D39 and 0x18C24C91 pass them on as they were, which is not verified.
 *
 * x87: the only x87 instruction of the range is `fstp st(0)` at 0x18C2493C, which pops the stack top; no value is kept.
 *
 * Byte flags: the byte register writes (mov cl/al/dl, byte) replace the low byte of the 32-bit register and keep the rest,
 * as the hardware does. On the exit the state's cl, al and dl are set to the low bytes of ecx, eax and edx.
 *
 * Labels: each `L18Cxxxxx:` is the original address of the first instruction of that block.
 *
 * Owner: none of the classes of the rebuild (a function of GfxEngine's own globals); a free function in the engine namespace.
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/LandscapeBodyRanges.hpp"

namespace engine::gfxengine {

/* the two callees of this range (their definitions are in GfxLandscapeTile27AE0.cpp and GfxLandscapeTileBE80.cpp) */
void S4R_GfxLandscapeTile27AE0(uint8_t *device, uint32_t index);
uint32_t S4R_GfxLandscapeTileBE80(int32_t *p1, int32_t *p2, int32_t *p3, uint8_t *p4, uint32_t sel, uint32_t *out);

namespace {

/* a 32-bit add and subtract with wrap-around, as the original's add and sub */
inline int32_t Add32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }
inline int32_t Sub32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a - (uint32_t)b); }

/* a `mov r8, byte` into the low byte of a 32-bit register: the upper 24 bits are kept */
inline int32_t SetLow8(int32_t reg, uint8_t v) { return (int32_t)(((uint32_t)reg & 0xFFFFFF00u) | (uint32_t)v); }

} // namespace

/* the state write-back before a return to the dispatcher (the byte flags are the low bytes of their registers) */
#define RANGE_C2_EXIT(target)                                                      \
    do {                                                                           \
        st.eax = eax; st.ebx = ebx; st.ecx = ecx; st.edx = edx;                    \
        st.ebp = ebp; st.edi = edi; st.esi = esi;                                  \
        st.cl = (uint8_t)ecx; st.al = (uint8_t)eax; st.dl = (uint8_t)edx;          \
        return (uint32_t)(target);                                                 \
    } while (0)

uint32_t S4R_LandscapeRangeC2(uint32_t addr, LandscapeBodyState &st)
{
    uint32_t *S = st.S;
    int32_t eax = st.eax, ebx = st.ebx, ecx = st.ecx, edx = st.edx;
    int32_t ebp = st.ebp, edi = st.edi, esi = st.esi;
    uint32_t callRet = 0;                       /* the eax returned by the BE80 call */

    /* the entries of the range: the start, and every jump target of the range */
    switch (addr) {
    case 0x18C2492Bu: goto L18C2492B;
    case 0x18C24944u: goto L18C24944;
    case 0x18C2494Bu: goto L18C2494B;
    case 0x18C24967u: goto L18C24967;
    case 0x18C24995u: goto L18C24995;
    case 0x18C249F0u: goto L18C249F0;
    case 0x18C24A49u: goto L18C24A49;
    case 0x18C24A63u: goto L18C24A63;
    case 0x18C24A71u: goto L18C24A71;
    case 0x18C24A7Fu: goto L18C24A7F;
    case 0x18C24ACFu: goto L18C24ACF;
    case 0x18C24AE6u: goto L18C24AE6;
    case 0x18C24B3Au: goto L18C24B3A;
    case 0x18C24B91u: goto L18C24B91;
    default:
        st.result = false;
        return 0;
    }

L18C2492B:
    /* 0x18C2492B..0x18C2493E: esi = [0x18CA11D8] + 0x20, stored back as the new cursor; edi = [esp+0x3C]; eax = [esp+0x6C] */
    esi = GAME_VAR(int32_t, 0x18CA11D8u);
    edi = (int32_t)S[0x3C / 4];
    eax = (int32_t)S[0x6C / 4];
    esi = Add32(esi, 0x20);
    /* 0x18C2493C: fstp st(0), the x87 stack pop, has no value to keep */
    GAME_VAR(int32_t, 0x18CA11D8u) = esi;

L18C24944:
    /* 0x18C24944..0x18C2494A: edx = [esp+0x8C] (the entry of range C1, jmp at 0x18C24929) */
    edx = (int32_t)S[0x8C / 4];

L18C2494B:
    /* 0x18C2494B..0x18C24952: ecx = [esp+0x88] - 1 (the entry of range B, je at 0x18C23F3A and jg at 0x18C23F51) */
    ecx = (int32_t)S[0x88 / 4];
    ecx = Sub32(ecx, 1);

    /* 0x18C24953..0x18C24961: when [esp+0x4C] equals ecx, the flag at 0x18CA11F1 is tested; a set flag leaves the draw path */
    if ((int32_t)S[0x4C / 4] != ecx)
        goto L18C24967;
    ecx = SetLow8(ecx, GAME_VAR(uint8_t, 0x18CA11F1u));
    if ((uint8_t)ecx != 0)
        RANGE_C2_EXIT(0x18C25300u);

L18C24967:
    /* 0x18C24967..0x18C24976: ecx = [esp+0x38] >> 16 (sar), saved to [esp+0x28]; ecx -= [esp+0x64]; jle when ecx <= [0x18C38FDC] */
    ecx = (int32_t)S[0x38 / 4] >> 16;
    S[0x28 / 4] = (uint32_t)ecx;
    ecx = Sub32(ecx, (int32_t)S[0x64 / 4]);
    if (ecx <= RenderConfig().height)
        goto L18C24995;

    /* 0x18C2497E..0x18C2498F: ecx = [esp+0x28] - [esp+0x90]; jg when ecx > [0x18C38FDC] */
    ecx = (int32_t)S[0x28 / 4];
    ecx = Sub32(ecx, (int32_t)S[0x90 / 4]);
    if (ecx > RenderConfig().height)
        RANGE_C2_EXIT(0x18C25300u);

L18C24995:
    /* 0x18C24995..0x18C249C1: ecx = ((([esp+0xC8] & 0xFF) | (edx & 0xFF) | ([esp+0xC4] & 0xFF)) * 22); stored to 0x18CA11D4.
     * The lea/shl sequence: edx = x * 5; ecx = x + 2 * edx = x * 11; shl 1 */
    ecx = (int32_t)S[0xC8 / 4];
    edx = (int32_t)((uint32_t)edx & 0xFFu);
    ecx = (int32_t)(((uint32_t)ecx & 0xFFu) | (uint32_t)edx);
    edx = (int32_t)S[0xC4 / 4];
    edx = (int32_t)((uint32_t)edx & 0xFFu);
    ecx = (int32_t)((uint32_t)ecx | (uint32_t)edx);
    edx = (int32_t)((uint32_t)ecx * 5u);
    ecx = (int32_t)((uint32_t)ecx + (uint32_t)edx * 2u);
    ecx = (int32_t)((uint32_t)ecx << 1);
    GAME_VAR(int32_t, 0x18CA11D4u) = ecx;

    /* 0x18C249C7..0x18C249DB: ecx = [esp+0x30]; when ecx == eax and eax == edi, the table byte at ecx+0x18C3398C decides */
    ecx = (int32_t)S[0x30 / 4];
    if (ecx != eax)
        goto L18C249F0;
    if (eax != edi)
        goto L18C249F0;
    edx = SetLow8(edx, GAME_VAR(uint8_t, 0x18C3398Cu + (uint32_t)ecx));
    if ((int8_t)(uint8_t)edx < 0)
        goto L18C249F0;

    /* 0x18C249DD..0x18C249EB: the tile update of index eax on the device at 0x18C664F4 (ret 4 callee, no pop) */
    eax = ecx;
    ecx = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();
    S4R_GfxLandscapeTile27AE0((uint8_t *)(uintptr_t)(uint32_t)ecx, (uint32_t)eax);
    RANGE_C2_EXIT(0x18C24FEEu);

L18C249F0:
    /* 0x18C249F0..0x18C24A0C: edx = (eax == 0x1C) + (edi == 0x1C) + (ecx == 0x1C); saved to [esp+0x14] */
    edx = (eax == 0x1C) ? 1 : 0;
    ebx = (edi == 0x1C) ? 1 : 0;
    edx = Add32(edx, ebx);
    ebx = (ecx == 0x1C) ? 1 : 0;
    edx = Add32(edx, ebx);
    S[0x14 / 4] = (uint32_t)edx;

    /* 0x18C24A10..0x18C24A2A: edx = (eax == 0x1D) + (edi == 0x1D) + (ecx == 0x1D) */
    edx = (eax == 0x1D) ? 1 : 0;
    ebx = (edi == 0x1D) ? 1 : 0;
    edx = Add32(edx, ebx);
    ebx = (ecx == 0x1D) ? 1 : 0;
    edx = Add32(edx, ebx);

    /* 0x18C24A2C..0x18C24A35: ebx = [esp+0x14] + edx; when that is 3, all three values are the 0x1C/0x1D pair */
    ebx = (int32_t)S[0x14 / 4];
    ebx = Add32(ebx, edx);
    if (ebx != 3)
        goto L18C24A49;

    /* 0x18C24A37..0x18C24A44: the tile update of index 0x1D on the device at 0x18C664F4 */
    ecx = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();
    S4R_GfxLandscapeTile27AE0((uint8_t *)(uintptr_t)(uint32_t)ecx, 0x1Du);
    RANGE_C2_EXIT(0x18C24FEAu);

L18C24A49:
    /* 0x18C24A49..0x18C24A53: ebx = [esp+0x14]; when ebx <= 0 or edx <= 0 the replacements are skipped */
    ebx = (int32_t)S[0x14 / 4];
    if (ebx <= 0)
        goto L18C24A7F;
    if (edx <= 0)
        goto L18C24A7F;

    /* 0x18C24A55..0x18C24A5F: a 0x1C in ecx becomes 0x1D, stored to [esp+0x30] */
    if (ecx != 0x1C)
        goto L18C24A63;
    ecx = 0x1D;
    S[0x30 / 4] = (uint32_t)ecx;

L18C24A63:
    /* 0x18C24A63..0x18C24A6D: a 0x1C in eax becomes 0x1D, stored to [esp+0x6C] */
    if (eax != 0x1C)
        goto L18C24A71;
    eax = 0x1D;
    S[0x6C / 4] = (uint32_t)eax;

L18C24A71:
    /* 0x18C24A71..0x18C24A7B: a 0x1C in edi becomes 0x1D, stored to [esp+0x3C] */
    if (edi != 0x1C)
        goto L18C24A7F;
    edi = 0x1D;
    S[0x3C / 4] = (uint32_t)edi;

L18C24A7F:
    /* 0x18C24A7F..0x18C24A81: ecx == eax selects the table path with the byte table at 0x18C33868 */
    if (ecx != eax)
        goto L18C24AE6;

    /* 0x18C24A83..0x18C24AC9: al = [ecx+0x18C33868], dl = [edi+0x18C33868]; ecx = 39 * al + dl; then the table entry */
    eax = (int32_t)GAME_VAR(uint8_t, 0x18C33868u + (uint32_t)ecx);
    edx = (int32_t)GAME_VAR(uint8_t, 0x18C33868u + (uint32_t)edi);
    ebp = (int32_t)((uint32_t)ebp & 0xFFu);
    ecx = (int32_t)((((uint32_t)eax * 5u) << 3) - (uint32_t)eax);   /* lea x*5; shl 3; sub x: 39 * eax */
    ecx = Add32(ecx, edx);
    edx = (int32_t)GAME_VAR(uint8_t, 0x18C76C19u + (uint32_t)ecx * 4u);
    eax = (int32_t)(0x18C76C18u + (uint32_t)ecx * 4u);             /* lea eax,[ecx*4+0x18c76c18] */
    ecx = (int32_t)GAME_VAR(uint8_t, (uint32_t)eax + 3u);
    ecx = (int32_t)((uint32_t)ecx & (uint32_t)ebp);
    ecx = Add32(ecx, edx);
    edx = (int32_t)GAME_VAR(uint8_t, (uint32_t)eax);
    ecx = Add32(ecx, (int32_t)((uint32_t)edx * 4u));              /* lea ecx,[ecx+edx*4] */
    ecx = (int32_t)((uint32_t)ecx + (uint32_t)ecx * 8u);          /* lea ecx,[ecx+ecx*8] */
    ecx = (int32_t)((uint32_t)ecx << 4);
    ecx = (int32_t)((uint32_t)ecx + 0x18CA0910u);
    goto L18C24ACF;

L18C24AE6:
    /* 0x18C24AE6..0x18C24B38: eax == edi (the second table path); the entry is at 0x18CA0940 */
    if (eax != edi)
        goto L18C24B3A;
    edx = 0;
    ebp = (int32_t)((uint32_t)ebp & 0xFFu);
    edx = (int32_t)GAME_VAR(uint8_t, 0x18C33868u + (uint32_t)eax);
    eax = edx;
    edx = (int32_t)((((uint32_t)eax * 5u) << 3) - (uint32_t)eax);  /* 39 * eax */
    eax = (int32_t)GAME_VAR(uint8_t, 0x18C33868u + (uint32_t)ecx);
    ecx = 0;
    edx = Add32(edx, eax);
    ecx = (int32_t)GAME_VAR(uint8_t, 0x18C76C1Bu + (uint32_t)edx * 4u);
    eax = (int32_t)(0x18C76C18u + (uint32_t)edx * 4u);             /* lea eax,[edx*4+0x18c76c18] */
    edx = 0;
    ecx = (int32_t)((uint32_t)ecx & (uint32_t)ebp);
    edx = (int32_t)GAME_VAR(uint8_t, (uint32_t)eax + 1u);
    ecx = Add32(ecx, edx);
    edx = (int32_t)GAME_VAR(uint8_t, (uint32_t)eax);
    ecx = Add32(ecx, (int32_t)((uint32_t)edx * 4u));              /* lea ecx,[ecx+edx*4] */
    ecx = (int32_t)((uint32_t)ecx + (uint32_t)ecx * 8u);
    ecx = (int32_t)((uint32_t)ecx << 4);
    ecx = (int32_t)((uint32_t)ecx + 0x18CA0940u);
    goto L18C24ACF;

L18C24B3A:
    /* 0x18C24B3A..0x18C24B8C: ecx == edi (the third table path); the entry is at 0x18CA08E0 */
    if (ecx != edi)
        goto L18C24B91;
    edx = 0;
    ebp = (int32_t)((uint32_t)ebp & 0xFFu);
    edx = (int32_t)GAME_VAR(uint8_t, 0x18C33868u + (uint32_t)ecx);
    ecx = edx;
    edx = (int32_t)((((uint32_t)ecx * 5u) << 3) - (uint32_t)ecx);  /* 39 * ecx */
    ecx = 0;
    ecx = (int32_t)GAME_VAR(uint8_t, 0x18C33868u + (uint32_t)eax);
    edx = Add32(edx, ecx);
    ecx = 0;
    ecx = (int32_t)GAME_VAR(uint8_t, 0x18C76C19u + (uint32_t)edx * 4u);
    eax = (int32_t)(0x18C76C18u + (uint32_t)edx * 4u);             /* lea eax,[edx*4+0x18c76c18] */
    edx = 0;
    edx = (int32_t)GAME_VAR(uint8_t, (uint32_t)eax + 3u);
    edx = (int32_t)((uint32_t)edx & (uint32_t)ebp);
    edx = Add32(edx, ecx);
    ecx = 0;
    ecx = (int32_t)GAME_VAR(uint8_t, (uint32_t)eax);
    ecx = (int32_t)((uint32_t)edx + (uint32_t)ecx * 4u);           /* lea ecx,[edx+ecx*4] */
    ecx = (int32_t)((uint32_t)ecx + (uint32_t)ecx * 8u);
    ecx = (int32_t)((uint32_t)ecx << 4);
    ecx = (int32_t)((uint32_t)ecx + 0x18CA08E0u);
    goto L18C24ACF;

L18C24B91:
    /* 0x18C24B91..0x18C24BAC: the cdecl call of BE80 with its six arguments, pushed last to first:
     * p1 = &[esp+0x30], p2 = &[esp+0x3C], p3 = &[esp+0x6C], p4 = &byte 0x18CA11F0, sel = 1, out = &[esp+0x24] */
    callRet = S4R_GfxLandscapeTileBE80(reinterpret_cast<int32_t *>(&S[0x30 / 4]),
                                       reinterpret_cast<int32_t *>(&S[0x3C / 4]),
                                       reinterpret_cast<int32_t *>(&S[0x6C / 4]),
                                       reinterpret_cast<uint8_t *>(uintptr_t(0x18CA11F0u)),
                                       1u,
                                       &S[0x24 / 4]);

    /* 0x18C24BB1..0x18C24BBB: the call's caller pops 0x18; al = the flag at 0x18CA11F0 (the low byte of the returned eax);
     * a set flag leaves the draw path */
    eax = SetLow8((int32_t)callRet, GAME_VAR(uint8_t, 0x18CA11F0u));
    if ((uint8_t)eax != 0)
        RANGE_C2_EXIT(0x18C24D39u);

    /* 0x18C24BC1..0x18C24BCB: ecx = [esp+0x30] (set by BE80), edx = [esp+0x6C]; a difference leaves the range */
    ecx = (int32_t)S[0x30 / 4];
    edx = (int32_t)S[0x6C / 4];
    if (ecx != edx)
        RANGE_C2_EXIT(0x18C24C91u);

    /* 0x18C24BD1..0x18C24C1B: the table entry from al = [ecx+0x18C33868] and dl = [[esp+0x3C]+0x18C33868] */
    eax = 0;
    edx = 0;
    eax = (int32_t)GAME_VAR(uint8_t, 0x18C33868u + (uint32_t)ecx);
    ebp = (int32_t)((uint32_t)ebp & 0xFFu);
    ecx = (int32_t)((((uint32_t)eax * 5u) << 3) - (uint32_t)eax);  /* 39 * eax */
    eax = (int32_t)S[0x3C / 4];
    edx = (int32_t)GAME_VAR(uint8_t, 0x18C33868u + (uint32_t)eax);
    ecx = Add32(ecx, edx);
    edx = (int32_t)GAME_VAR(uint8_t, 0x18C76C19u + (uint32_t)ecx * 4u);
    eax = (int32_t)(0x18C76C18u + (uint32_t)ecx * 4u);             /* lea eax,[ecx*4+0x18c76c18] */
    ecx = 0;
    ecx = (int32_t)GAME_VAR(uint8_t, (uint32_t)eax + 3u);
    ecx = (int32_t)((uint32_t)ecx & (uint32_t)ebp);
    ecx = Add32(ecx, edx);
    edx = 0;
    edx = (int32_t)GAME_VAR(uint8_t, (uint32_t)eax);
    ecx = Add32(ecx, (int32_t)((uint32_t)edx * 4u));              /* lea ecx,[ecx+edx*4] */
    ecx = (int32_t)((uint32_t)ecx + (uint32_t)ecx * 8u);
    ecx = (int32_t)((uint32_t)ecx << 4);
    ecx = (int32_t)((uint32_t)ecx + 0x18CA0910u);
    /* 0x18C24C21: the next block (the start of range C3) */
    RANGE_C2_EXIT(0x18C24C21u);

L18C24ACF:
    /* 0x18C24ACF..0x18C24AD9: dl = the flag at 0x18CA11F0; [esp+0x24] = ecx; a clear flag goes to 0x18C24C2B */
    edx = SetLow8(edx, GAME_VAR(uint8_t, 0x18CA11F0u));
    S[0x24 / 4] = (uint32_t)ecx;
    if ((uint8_t)edx == 0)
        RANGE_C2_EXIT(0x18C24C2Bu);

    /* 0x18C24ADB..0x18C24AE1: a set flag goes to 0x18C24D43 */
    RANGE_C2_EXIT(0x18C24D43u);
}

#undef RANGE_C2_EXIT

} // namespace engine::gfxengine
