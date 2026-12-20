/*
 * GfxLandscapeRangeB.cpp - the landscape draw body blocks of range B, 0x18C23DB9..0x18C24203 (see LandscapeBodyRanges.hpp).
 *
 * Ported: every instruction of 0x18C23DB9..0x18C24202. The entry is 0x18C23DB9 (the fall-through of range A). The other
 * block starts are targets of jumps inside the range, so the switch at the top accepts them as addr too.
 *
 * Exits: a jump or fall-through out of the range returns its target: 0x18C2494B, 0x18C24603, 0x18C2432D, 0x18C2427F,
 * 0x18C24337, and 0x18C24203 (the fall-through into range C1). The range has no ret.
 *
 * Calls (both verified from the callee's own ret, in the callee's file):
 *   S4R_GfxLandscapeTile278C0(self, index): thiscall, one stack argument, `ret 4` (ends at 0x18C27ADD). self is
 *     [0x18C664F4] (ecx), index is eax (0x18C23FAC) or 0x1D (0x18C24011). Callers push and never add esp.
 *   S4R_GfxLandscapeTileBE80(p1, p2, p3, p4, sel, out): cdecl, six arguments, plain ret (ret at 0x18C2C1D8 and others).
 *     The caller's add esp,0x18 at 0x18C24190 matches. Arguments: p1 = [esp+0x30], p2 = [esp+0x40], p3 = [esp+0x3C],
 *     p4 = byte 0x18CA11F0, sel = 0, out = [esp+0x20].
 *   Registers the callees clobber (eax, ecx, edx) are not modelled: after 278C0 the port keeps the values it had; after
 *     BE80 eax is the callee's return value with its low byte replaced by the flag byte, as the original leaves it,
 *     and ecx and edx keep their values from before the call (the path reloads ecx before any use).
 *
 * x87: the float chain at 0x18C23DF9..0x18C23E13 (byte * 0x3A508 * 0x33974 * 0x3345C, then fistp) is computed in float,
 * like the same chain in GfxLandscapeBody.cpp. The original multiplies in 80-bit extended precision, so the product can
 * differ in the last bit; that can change a fistp result only where the exact product lies on a .5 boundary.
 *
 * Byte registers: al, cl and dl are mirrored into the low byte of eax, ecx and edx (SetLow8), so the state the
 * dispatcher receives is the original's register state.
 *
 * Labels: each `L18Cxxxxx:` is the original address of the block that follows it; the gotos are the original jumps.
 * Every local is declared at the top, so no goto jumps over an initialisation.
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/LandscapeBodyRanges.hpp"

namespace engine::gfxengine {

/* the callees of this range (GfxLandscapeTile278C0.cpp and GfxLandscapeTileBE80.cpp) */
void S4R_GfxLandscapeTile278C0(uint8_t *self, int32_t index);
uint32_t S4R_GfxLandscapeTileBE80(int32_t *p1, int32_t *p2, int32_t *p3, uint8_t *p4, uint32_t sel, uint32_t *out);

namespace {

/* fistp with the default rounding (round to nearest, ties to even), as the original's x87 store does */
inline int64_t RoundHalfEven(double x)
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

/* a byte of a tile record: the record's address is a 32-bit pointer in the original */
inline uint8_t TileByte(int32_t record, int offset)
{
    return ((const uint8_t *)(uintptr_t)(uint32_t)record)[offset];
}

/* a write to the low byte of a register (mov al,..; mov cl,..; mov dl,..): the upper 24 bits are kept */
inline int32_t SetLow8(int32_t reg, uint8_t v)
{
    return (int32_t)(((uint32_t)reg & 0xFFFFFF00u) | v);
}

} // namespace

/* 0x18C23DB9..0x18C24202. Returns the address to run next (a block of another range), or 0 when the draw returns. */
uint32_t S4R_LandscapeRangeB(uint32_t addr, LandscapeBodyState &st)
{
    /* the registers and the byte flags of the original at the entry of the block */
    int32_t eax = st.eax, ebx = st.ebx, ecx = st.ecx, edx = st.edx, ebp = st.ebp, edi = st.edi, esi = st.esi;
    uint8_t al = st.al, cl = st.cl, dl = st.dl;
    uint32_t *S = st.S;                                    /* S[N / 4] is [esp+N] */
    uint8_t *B = reinterpret_cast<uint8_t *>(st.S);        /* byte view: B[N] is [esp+N] */

    /* temporaries, declared up front for the gotos */
    int64_t q = 0;                                         /* the fistp result (qword) */
    uint32_t a = 0;                                        /* a table address */
    float fb = 0.0f;                                       /* the x87 chain of 0x18C23DF9 */
    int32_t e0 = 0;                                        /* [esp+0xE0] at 0x18C23F0E */
    uint32_t ret = 0;                                      /* the return of S4R_GfxLandscapeTileBE80 */

/* copies the registers back into st and returns the address to run next */
#define EXIT_TO(target)                                                                 \
    do {                                                                                \
        st.eax = eax; st.ebx = ebx; st.ecx = ecx; st.edx = edx; st.ebp = ebp;           \
        st.edi = edi; st.esi = esi; st.al = al; st.cl = cl; st.dl = dl;                 \
        return (uint32_t)(target);                                                      \
    } while (0)

    /* the block starts of this range; the entry is 0x18C23DB9, the others are the targets of the jumps inside it */
    switch (addr) {
    case 0x18C23DB9: goto L18C23DB9;
    case 0x18C23E9F: goto L18C23E9F;
    case 0x18C23EDB: goto L18C23EDB;
    case 0x18C23F0E: goto L18C23F0E;
    case 0x18C23F40: goto L18C23F40;
    case 0x18C23FB6: goto L18C23FB6;
    case 0x18C2401B: goto L18C2401B;
    case 0x18C24035: goto L18C24035;
    case 0x18C24047: goto L18C24047;
    case 0x18C24057: goto L18C24057;
    case 0x18C2405B: goto L18C2405B;
    case 0x18C240A9: goto L18C240A9;
    case 0x18C240C0: goto L18C240C0;
    case 0x18C24114: goto L18C24114;
    case 0x18C2416B: goto L18C2416B;
    case 0x18C241F9: goto L18C241F9;
    default:
        /* no other address starts a block of this range: no jump from another range enters it elsewhere */
        st.result = false;
        return 0;
    }

    /* 0x18C23DB9..0x18C23DE9: the row offset of the tile (ebp - [esp+0x14]); the flags at [esp+0x1B] and [esp+0x13] */
L18C23DB9:
    ecx = (int32_t)S[0x9C / 4];                            /* 0x18C23DB9 mov ecx,[esp+9c] */
    al = B[0x1B];                                          /* 0x18C23DC0 mov al,[esp+1b] */
    eax = SetLow8(eax, al);
    GAME_VAR(int32_t, 0x18CA11F8) = ecx;                   /* 0x18C23DC4 mov [0x18ca11f8],ecx */
    ecx = (int32_t)S[0x14 / 4];                            /* 0x18C23DCA mov ecx,[esp+14] */
    ebp = (int32_t)((uint32_t)ebp - (uint32_t)ecx);        /* 0x18C23DCE sub ebp,ecx */
    S[0xA8 / 4] = (uint32_t)edi;                           /* 0x18C23DD0 mov [esp+a8],edi */
    S[0x70 / 4] = (uint32_t)ebp;                           /* 0x18C23DD9 mov [esp+70],ebp */
    if (al == 0)
        goto L18C23EDB;                                    /* 0x18C23DD7 test al,al; 0x18C23DDD je */
    al = B[0x13];                                          /* 0x18C23DE3 mov al,[esp+13] */
    eax = SetLow8(eax, al);
    if (al == 0)
        goto L18C23EDB;                                    /* 0x18C23DE7 test al,al; 0x18C23DE9 je */

    /* 0x18C23DEF..0x18C23E13: the first tile byte, times three float constants, stored as an integer (fistp) */
    edx = 0;                                               /* 0x18C23DEF xor edx,edx */
    ecx = 0;                                               /* 0x18C23DF1 xor ecx,ecx */
    dl = TileByte(ebp, 0);                                 /* 0x18C23DF3 mov dl,[ebp] */
    edx = SetLow8(edx, dl);
    cl = TileByte(ebp, 2);                                 /* 0x18C23DF6 mov cl,[ebp+2] */
    ecx = SetLow8(ecx, cl);
    S[0x14 / 4] = (uint32_t)edx;                           /* 0x18C23DF9 mov [esp+14],edx */
    fb = (float)edx;                                       /* 0x18C23DFD fild dword [esp+14] */
    fb = fb * GAME_VAR(float, 0x18C3A508);                 /* 0x18C23E01 fmul [0x18c3a508] */
    fb = fb * GAME_VAR(float, 0x18C33974);                 /* 0x18C23E07 fmul [0x18c33974] */
    fb = fb * GAME_VAR(float, 0x18C3345C);                 /* 0x18C23E0D fmul [0x18c3345c] */
    q = RoundHalfEven(fb);                                 /* 0x18C23E13 fistp qword [esp+e8] */
    S[0xE8 / 4] = (uint32_t)q;
    S[0xEC / 4] = (uint32_t)((uint64_t)q >> 32);
    eax = (int32_t)S[0xE8 / 4];                            /* 0x18C23E1A mov eax,[esp+e8] */
    S[0x90 / 4] = (uint32_t)eax;                           /* 0x18C23E21 mov [esp+90],eax */

    /* 0x18C23E28..0x18C23E5A: the table index from the three tile bytes (byte 2 selects, byte 3 gives the low bits) */
    eax = ecx;                                             /* 0x18C23E28 mov eax,ecx */
    eax = (int32_t)(((uint32_t)eax >> 7) - 1u);            /* 0x18C23E2A shr eax,7; 0x18C23E2D dec eax */
    eax &= ecx;                                            /* 0x18C23E2E and eax,ecx */
    ecx = 0;                                               /* 0x18C23E30 xor ecx,ecx */
    cl = TileByte(ebp, 3);                                 /* 0x18C23E32 mov cl,[ebp+3] */
    ecx = SetLow8(ecx, cl);
    eax &= 0xF;                                            /* 0x18C23E35 and eax,0xf */
    edx = ecx;                                             /* 0x18C23E38 mov edx,ecx */
    ecx &= 7;                                              /* 0x18C23E3A and ecx,7 */
    S[0x14 / 4] = (uint32_t)ecx;                           /* 0x18C23E3D mov [esp+14],ecx */
    ecx = (int32_t)S[0x9C / 4];                            /* 0x18C23E41 mov ecx,[esp+9c] */
    ecx = (int32_t)((uint32_t)ecx << 4);                   /* 0x18C23E48 shl ecx,4 */
    ecx = (int32_t)((uint32_t)ecx + (uint32_t)eax);        /* 0x18C23E4B add ecx,eax */
    eax = (int32_t)S[0x14 / 4];                            /* 0x18C23E4D mov eax,[esp+14] */
    edx = (int32_t)((uint32_t)edx >> 3);                   /* 0x18C23E51 shr edx,3 */
    edx &= 7;                                              /* 0x18C23E54 and edx,7 */
    ecx = (int32_t)((uint32_t)eax + (uint32_t)ecx * 8u);   /* 0x18C23E57 lea ecx,[eax+ecx*8] */
    edx = (int32_t)((uint32_t)edx + (uint32_t)ecx * 8u);   /* 0x18C23E5A lea edx,[edx+ecx*8] */

    /* 0x18C23E5D..0x18C23E9D: two entries of 0x18C783DC/E0 by the index; the byte table 0x18C33A8C by byte 1 */
    eax = (int32_t)GAME_VAR(uint32_t, 0x18C783DC + (uint32_t)edx * 8u);   /* 0x18C23E5D mov eax,[edx*8+0x18c783dc] */
    ecx = (int32_t)GAME_VAR(uint32_t, 0x18C783E0 + (uint32_t)edx * 8u);   /* 0x18C23E64 mov ecx,[edx*8+0x18c783e0] */
    edx = 0;                                               /* 0x18C23E6B xor edx,edx */
    S[0x80 / 4] = (uint32_t)eax;                           /* 0x18C23E6D mov [esp+80],eax */
    dl = TileByte(ebp, 1);                                 /* 0x18C23E74 mov dl,[ebp+1] */
    edx = SetLow8(edx, dl);
    eax = 0;                                               /* 0x18C23E77 xor eax,eax */
    S[0x7C / 4] = (uint32_t)ecx;                           /* 0x18C23E79 mov [esp+7c],ecx */
    al = GAME_VAR(uint8_t, 0x18C33A8C + (uint32_t)edx);    /* 0x18C23E7D mov al,[edx+0x18c33a8c] */
    eax = SetLow8(eax, al);
    S[0x6C / 4] = (uint32_t)eax;                           /* 0x18C23E83 mov [esp+6c],eax */
    dl = TileByte(ebp, 2);                                 /* 0x18C23E87 mov dl,[ebp+2] */
    edx = SetLow8(edx, dl);
    B[0xC8] = (dl & 0x40) != 0 ? 1 : 0;                    /* 0x18C23E8A test dl,0x40; 0x18C23E8D seta [esp+c8] */
    if (eax == 0x1C)
        goto L18C23E9F;                                    /* 0x18C23E95 cmp eax,0x1c; 0x18C23E98 je */
    if (eax != 0x1D)
        goto L18C23F0E;                                    /* 0x18C23E9A cmp eax,0x1d; 0x18C23E9D jne */

    /* 0x18C23E9F..0x18C23ED9: the entry of 0x18C793DC for byte 3 (below 0x3C it is the constant 0x10) */
L18C23E9F:
    ecx = 0;                                               /* 0x18C23E9F xor ecx,ecx */
    cl = TileByte(ebp, 3);                                 /* 0x18C23EA1 mov cl,[ebp+3] */
    ecx = SetLow8(ecx, cl);
    ebp = (int32_t)S[0x9C / 4];                            /* 0x18C23EA4 mov ebp,[esp+9c] */
    edx = ecx;                                             /* 0x18C23EAB mov edx,ecx */
    edx &= 7;                                              /* 0x18C23EAD and edx,7 */
    ebp = (int32_t)((uint32_t)ebp << 7);                   /* 0x18C23EB0 shl ebp,7 */
    ecx = (int32_t)((uint32_t)ecx >> 3);                   /* 0x18C23EB3 shr ecx,3 */
    edx = (int32_t)((uint32_t)edx + (uint32_t)ebp);        /* 0x18C23EB6 add edx,ebp */
    ecx &= 7;                                              /* 0x18C23EB8 and ecx,7 */
    ecx = (int32_t)((uint32_t)ecx + (uint32_t)edx * 8u);   /* 0x18C23EBB lea ecx,[ecx+edx*8] */
    edx = (int32_t)GAME_VAR(uint32_t, 0x18C793DC + (uint32_t)ecx * 8u);   /* 0x18C23EBE mov edx,[ecx*8+0x18c793dc] */
    edx &= 0xFF;                                           /* 0x18C23EC5 and edx,0xff */
    if (edx > 0x3B)
        goto L18C23F0E;                                    /* 0x18C23ECB cmp edx,0x3b; 0x18C23ECE jg */
    eax = 0x10;                                            /* 0x18C23ED0 mov eax,0x10 */
    S[0x6C / 4] = (uint32_t)eax;                           /* 0x18C23ED5 mov [esp+6c],eax */
    goto L18C23F0E;                                        /* 0x18C23ED9 jmp */

    /* 0x18C23EDB..0x18C23F06: the fallback values when the tile is outside the clip */
L18C23EDB:
    ecx = (int32_t)GAME_VAR(uint32_t, 0x18C76B9C);         /* 0x18C23EDB mov ecx,[0x18c76b9c] */
    edx = (int32_t)GAME_VAR(uint32_t, 0x18C76BDC);         /* 0x18C23EE1 mov edx,[0x18c76bdc] */
    eax = 7;                                               /* 0x18C23EE7 mov eax,7 */
    S[0x90 / 4] = 0;                                       /* 0x18C23EEC mov [esp+90],0 */
    S[0x6C / 4] = (uint32_t)eax;                           /* 0x18C23EF7 mov [esp+6c],eax */
    S[0x80 / 4] = (uint32_t)ecx;                           /* 0x18C23EFB mov [esp+80],ecx */
    S[0x7C / 4] = (uint32_t)edx;                           /* 0x18C23F02 mov [esp+7c],edx */
    B[0xC8] = 0;                                           /* 0x18C23F06 mov byte [esp+c8],0 */

    /* 0x18C23F0E..0x18C23F30: the row of the second test (ecx against [esp+0xE0]); the value of eax goes to [esp+0xE8] */
L18C23F0E:
    ecx = (int32_t)S[0x48 / 4];                            /* 0x18C23F0E mov ecx,[esp+48] */
    e0 = (int32_t)S[0xE0 / 4];                             /* 0x18C23F12 mov edx,[esp+e0] (compared below) */
    ebp = (int32_t)S[0xBC / 4];                            /* 0x18C23F19 mov ebp,[esp+bc] */
    edx = (int32_t)S[0x8C / 4];                            /* 0x18C23F22 mov edx,[esp+8c] */
    S[0xE8 / 4] = (uint32_t)eax;                           /* 0x18C23F29 mov [esp+e8],eax */
    if (ecx != e0)
        goto L18C23F40;                                    /* 0x18C23F20 cmp ecx,edx; 0x18C23F30 jne */

    /* 0x18C23F32..0x18C23F3A: the flag at 0x18CA11F1 must be set, else the draw leaves for 0x18C2494B */
    cl = GAME_VAR(uint8_t, 0x18CA11F1);                    /* 0x18C23F32 mov cl,[0x18ca11f1] */
    ecx = SetLow8(ecx, cl);
    if (cl == 0)
        EXIT_TO(0x18C2494B);                               /* 0x18C23F38 test cl,cl; 0x18C23F3A je */

    /* 0x18C23F40..0x18C23F51: the view row (sar of [esp+38], less [esp+64]) against the row limit */
L18C23F40:
    ecx = (int32_t)S[0x38 / 4] >> 16;                      /* 0x18C23F40 mov ecx,[esp+38]; 0x18C23F44 sar ecx,16 */
    ecx = (int32_t)((uint32_t)ecx - S[0x64 / 4]);          /* 0x18C23F47 sub ecx,[esp+64] */
    if (ecx > (int32_t)RenderConfig().height)
        EXIT_TO(0x18C2494B);                               /* 0x18C23F4B cmp ecx,[0x18c38fdc]; 0x18C23F51 jg */

    /* 0x18C23F57..0x18C23F88: the combined flag bits (of [esp+0xC4], [esp+0x8C], [esp+0xCC]) times 22 into 0x18CA11D4 */
    ecx = (int32_t)S[0xC4 / 4];                            /* 0x18C23F57 mov ecx,[esp+c4] */
    eax = edx;                                             /* 0x18C23F5E mov eax,edx */
    edx = (int32_t)S[0xCC / 4];                            /* 0x18C23F60 mov edx,[esp+cc] */
    eax &= 0xFF;                                           /* 0x18C23F67 and eax,0xff */
    edx &= 0xFF;                                           /* 0x18C23F6C and edx,0xff */
    ecx &= 0xFF;                                           /* 0x18C23F72 and ecx,0xff */
    eax |= edx;                                            /* 0x18C23F78 or eax,edx */
    eax |= ecx;                                            /* 0x18C23F7A or eax,ecx */
    ecx = (int32_t)S[0x30 / 4];                            /* 0x18C23F7C mov ecx,[esp+30] */
    edx = (int32_t)((uint32_t)eax * 5u);                   /* 0x18C23F80 lea edx,[eax+eax*4] */
    eax = (int32_t)((uint32_t)eax + (uint32_t)edx * 2u);   /* 0x18C23F83 lea eax,[eax+edx*2] */
    eax = (int32_t)((uint32_t)eax << 1);                   /* 0x18C23F86 shl eax,1 */
    GAME_VAR(int32_t, 0x18CA11D4) = eax;                   /* 0x18C23F88 mov [0x18ca11d4],eax */
    eax = (int32_t)S[0x40 / 4];                            /* 0x18C23F8D mov eax,[esp+40] */

    /* 0x18C23F91..0x18C23F9F: the grid-cell test; the 278C0 call when the entry of 0x18C3398C is not negative */
    if (ecx != eax)
        goto L18C23FB6;                                    /* 0x18C23F91 cmp ecx,eax; 0x18C23F93 jne */
    if (eax != edi)
        goto L18C23FB6;                                    /* 0x18C23F95 cmp eax,edi; 0x18C23F97 jne */
    dl = GAME_VAR(uint8_t, 0x18C3398C + (uint32_t)ecx);    /* 0x18C23F99 mov dl,[ecx+0x18c3398c] */
    edx = SetLow8(edx, dl);
    if ((int8_t)dl < 0)
        goto L18C23FB6;                                    /* 0x18C23F9B test dl,dl; 0x18C23F9F jl */
    eax = ecx;                                             /* 0x18C23FA3 mov eax,ecx */
    ecx = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();         /* 0x18C23FA5 mov ecx,[0x18c664f4] */
    S4R_GfxLandscapeTile278C0((uint8_t *)(uintptr_t)(uint32_t)ecx, eax);   /* 0x18C23FAB push eax; 0x18C23FAC call */
    EXIT_TO(0x18C24603);                                   /* 0x18C23FB1 jmp */

    /* 0x18C23FB6..0x18C24004: the number of the cells in the 3-set of the tile kind 0x1C/0x1D around this cell */
L18C23FB6:
    ecx = (edi == 0x1C) ? 1 : 0;                           /* 0x18C23FB6 xor ecx; 0x18C23FB8 cmp edi,0x1c; sete cl */
    edx = (eax == 0x1C) ? 1 : 0;                           /* 0x18C23FBE xor edx; 0x18C23FC0 cmp eax,0x1c; sete dl */
    ecx += edx;                                            /* 0x18C23FC6 add ecx,edx */
    edx = (int32_t)S[0x30 / 4];                            /* 0x18C23FC8 mov edx,[esp+30] */
    eax = (edx == 0x1C) ? 1 : 0;                           /* 0x18C23FCC xor eax; 0x18C23FCE cmp edx,0x1c; sete al */
    edx = (int32_t)S[0x40 / 4];                            /* 0x18C23FD1 mov edx,[esp+40] */
    ecx += eax;                                            /* 0x18C23FD8 add ecx,eax */
    eax = (edi == 0x1D) ? 1 : 0;                           /* 0x18C23FDA xor eax; 0x18C23FDC cmp edi,0x1d; sete al */
    S[0x1C / 4] = (uint32_t)ecx;                           /* 0x18C23FDF mov [esp+1c],ecx */
    ecx = (edx == 0x1D) ? 1 : 0;                           /* 0x18C23FE6 xor ecx; 0x18C23FE8 cmp edx,0x1d; sete cl (edx = [esp+40]) */
    edx = (int32_t)S[0x30 / 4];                            /* 0x18C23FEB mov edx,[esp+30] */
    eax += ecx;                                            /* 0x18C23FF2 add eax,ecx */
    ecx = (edx == 0x1D) ? 1 : 0;                           /* 0x18C23FF4 xor ecx; 0x18C23FF6 cmp edx,0x1d; sete cl */
    eax += ecx;                                            /* 0x18C23FFC add eax,ecx */
    ecx = (int32_t)((uint32_t)S[0x1C / 4] + (uint32_t)eax);   /* 0x18C23FFE mov ecx,[esp+1c]; 0x18C24002 add ecx,eax */
    if (ecx != 3)
        goto L18C2401B;                                    /* 0x18C24004 cmp ecx,3; 0x18C24007 jne */

    /* 0x18C24009..0x18C24016: exactly three of the flags are set; the 278C0 call with index 0x1D */
    ecx = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();         /* 0x18C24009 mov ecx,[0x18c664f4] */
    S4R_GfxLandscapeTile278C0((uint8_t *)(uintptr_t)(uint32_t)ecx, 0x1D);   /* 0x18C2400F push 0x1d; 0x18C24011 call */
    EXIT_TO(0x18C24603);                                   /* 0x18C24016 jmp */

    /* 0x18C2401B..0x18C2405D: the 0x1C tiles of the row and the column are replaced by 0x1D where the count allows */
L18C2401B:
    ecx = (int32_t)S[0x1C / 4];                            /* 0x18C2401B mov ecx,[esp+1c] */
    if (ecx <= 0)
        goto L18C24057;                                    /* 0x18C2401F test ecx,ecx; 0x18C24021 jle */
    if (eax <= 0)
        goto L18C24057;                                    /* 0x18C24023 test eax,eax; 0x18C24025 jle */
    if (edx != 0x1C)
        goto L18C24035;                                    /* 0x18C24027 cmp edx,0x1c; 0x18C2402A jne */
    edx = 0x1D;                                            /* 0x18C2402C mov edx,0x1d */
    S[0x30 / 4] = (uint32_t)edx;                           /* 0x18C24031 mov [esp+30],edx */

L18C24035:
    ecx = (int32_t)S[0x40 / 4];                            /* 0x18C24035 mov ecx,[esp+40] */
    if (ecx != 0x1C)
        goto L18C24047;                                    /* 0x18C24039 cmp ecx,0x1c; 0x18C2403C jne */
    ecx = 0x1D;                                            /* 0x18C2403E mov ecx,0x1d */
    S[0x40 / 4] = (uint32_t)ecx;                           /* 0x18C24043 mov [esp+40],ecx */

L18C24047:
    if (edi != 0x1C)
        goto L18C2405B;                                    /* 0x18C24047 cmp edi,0x1c; 0x18C2404A jne */
    edi = 0x1D;                                            /* 0x18C2404C mov edi,0x1d */
    S[0x3C / 4] = (uint32_t)edi;                           /* 0x18C24051 mov [esp+3c],edi */
    goto L18C2405B;                                        /* 0x18C24055 jmp */

L18C24057:
    ecx = (int32_t)S[0x40 / 4];                            /* 0x18C24057 mov ecx,[esp+40] */

L18C2405B:
    if (ecx != edi)
        goto L18C240C0;                                    /* 0x18C2405B cmp ecx,edi; 0x18C2405D jne */

    /* 0x18C2405F..0x18C240A3: the tile-table entry of the cell (ecx = 39 * byte[ecx] + byte[edx]) and its record */
    eax = 0;                                               /* 0x18C2405F xor eax,eax */
    al = GAME_VAR(uint8_t, 0x18C33868 + (uint32_t)ecx);    /* 0x18C24061 mov al,[ecx+0x18c33868] */
    eax = SetLow8(eax, al);
    ecx = (int32_t)((uint32_t)eax * 39u);                  /* 0x18C24067..0x18C2406D lea/shl/sub: eax * 5 * 8 - eax */
    eax = 0;                                               /* 0x18C2406F xor eax,eax */
    al = GAME_VAR(uint8_t, 0x18C33868 + (uint32_t)edx);    /* 0x18C24071 mov al,[edx+0x18c33868] */
    eax = SetLow8(eax, al);
    ecx = (int32_t)((uint32_t)ecx + (uint32_t)eax);        /* 0x18C24079 add ecx,eax */
    edx = (int32_t)((uint32_t)ebp & 0xFFu);                /* 0x18C24077 mov edx,ebp; 0x18C2407B and edx,0xff */
    a = (uint32_t)ecx * 4u + 0x18C76C18u;                  /* 0x18C24081 lea eax,[ecx*4+0x18c76c18] */
    eax = (int32_t)a;
    ecx = 0;                                               /* 0x18C24088 xor ecx,ecx */
    cl = GAME_VAR(uint8_t, a + 3);                         /* 0x18C2408A mov cl,[eax+3] */
    ecx = SetLow8(ecx, cl);
    ecx &= edx;                                            /* 0x18C2408D and ecx,edx */
    edx = 0;                                               /* 0x18C2408F xor edx,edx */
    dl = GAME_VAR(uint8_t, a);                             /* 0x18C24091 mov dl,[eax] */
    edx = SetLow8(edx, dl);
    edi = ecx + edx * 4;                                   /* 0x18C24093 lea edi,[ecx+edx*4] */
    ecx = 0;                                               /* 0x18C24096 xor ecx,ecx */
    cl = GAME_VAR(uint8_t, a + 1);                         /* 0x18C24098 mov cl,[eax+1] */
    ecx = SetLow8(ecx, cl);
    edi = (int32_t)((uint32_t)edi + (uint32_t)ecx);        /* 0x18C2409B add edi,ecx */
    ecx = (int32_t)((uint32_t)edi * 9u);                   /* 0x18C2409D lea ecx,[edi+edi*8] */
    ecx = (int32_t)((uint32_t)ecx << 4);                   /* 0x18C240A0 shl ecx,4 */
    ecx = (int32_t)((uint32_t)ecx + 0x18CA08C8u);          /* 0x18C240A3 add ecx,0x18ca08c8 */

    /* 0x18C240A9..0x18C240BB: the flag at 0x18CA11F0 picks the exit; [esp+0x20] takes the record address */
L18C240A9:
    dl = GAME_VAR(uint8_t, 0x18CA11F0);                    /* 0x18C240A9 mov dl,[0x18ca11f0] */
    edx = SetLow8(edx, dl);
    S[0x20 / 4] = (uint32_t)ecx;                           /* 0x18C240AF mov [esp+20],ecx */
    if (dl == 0)
        EXIT_TO(0x18C24203);                               /* 0x18C240B3 test dl,dl; 0x18C240B5 je */
    EXIT_TO(0x18C24337);                                   /* 0x18C240BB jmp */

    /* 0x18C240C0..0x18C24112: the same tile-table entry with the second cell (ecx, edi) when ecx != edx */
L18C240C0:
    if (ecx != edx)
        goto L18C24114;                                    /* 0x18C240C0 cmp ecx,edx; 0x18C240C2 jne */
    eax = 0;                                               /* 0x18C240C4 xor eax,eax */
    al = GAME_VAR(uint8_t, 0x18C33868 + (uint32_t)ecx);    /* 0x18C240C6 mov al,[ecx+0x18c33868] */
    eax = SetLow8(eax, al);
    ecx = 0;                                               /* 0x18C240CC xor ecx,ecx */
    edx = (int32_t)((uint32_t)eax * 39u);                  /* 0x18C240CE..0x18C240D4 lea/shl/sub */
    eax = 0;                                               /* 0x18C240D6 xor eax,eax */
    al = GAME_VAR(uint8_t, 0x18C33868 + (uint32_t)edi);    /* 0x18C240D8 mov al,[edi+0x18c33868] */
    eax = SetLow8(eax, al);
    edx = (int32_t)((uint32_t)edx + (uint32_t)eax);        /* 0x18C240DE add edx,eax */
    cl = GAME_VAR(uint8_t, 0x18C76C1B + (uint32_t)edx * 4u);   /* 0x18C240E0 mov cl,[edx*4+0x18c76c1b] */
    ecx = SetLow8(ecx, cl);
    a = (uint32_t)edx * 4u + 0x18C76C18u;                  /* 0x18C240E7 lea eax,[edx*4+0x18c76c18] */
    eax = (int32_t)a;
    edx = (int32_t)((uint32_t)ebp & 0xFFu);                /* 0x18C240EE mov edx,ebp; 0x18C240F0 and edx,0xff */
    ecx &= edx;                                            /* 0x18C240F6 and ecx,edx */
    edx = 0;                                               /* 0x18C240F8 xor edx,edx */
    dl = GAME_VAR(uint8_t, a);                             /* 0x18C240FA mov dl,[eax] */
    edx = SetLow8(edx, dl);
    edi = ecx + edx * 4;                                   /* 0x18C240FC lea edi,[ecx+edx*4] */
    ecx = 0;                                               /* 0x18C240FF xor ecx,ecx */
    cl = GAME_VAR(uint8_t, a + 1);                         /* 0x18C24101 mov cl,[eax+1] */
    ecx = SetLow8(ecx, cl);
    edi = (int32_t)((uint32_t)edi + (uint32_t)ecx);        /* 0x18C24104 add edi,ecx */
    ecx = (int32_t)((uint32_t)edi * 9u);                   /* 0x18C24106 lea ecx,[edi+edi*8] */
    ecx = (int32_t)((uint32_t)ecx << 4);                   /* 0x18C24109 shl ecx,4 */
    ecx = (int32_t)((uint32_t)ecx + 0x18CA08F8u);          /* 0x18C2410C add ecx,0x18ca08f8 */
    goto L18C240A9;                                        /* 0x18C24112 jmp */

    /* 0x18C24114..0x18C2416A: the same with edx = [esp+0x30] and edi = [esp+0x3C] when they are equal */
L18C24114:
    if (edx != edi)
        goto L18C2416B;                                    /* 0x18C24114 cmp edx,edi; 0x18C24116 jne */
    eax = 0;                                               /* 0x18C24118 xor eax,eax */
    al = GAME_VAR(uint8_t, 0x18C33868 + (uint32_t)edx);    /* 0x18C2411A mov al,[edx+0x18c33868] */
    eax = SetLow8(eax, al);
    edx = (int32_t)((uint32_t)eax * 39u);                  /* 0x18C24120..0x18C24126 lea/shl/sub */
    eax = 0;                                               /* 0x18C24128 xor eax,eax */
    al = GAME_VAR(uint8_t, 0x18C33868 + (uint32_t)ecx);    /* 0x18C2412A mov al,[ecx+0x18c33868] */
    eax = SetLow8(eax, al);
    ecx = 0;                                               /* 0x18C24130 xor ecx,ecx */
    edx = (int32_t)((uint32_t)edx + (uint32_t)eax);        /* 0x18C24132 add edx,eax */
    cl = GAME_VAR(uint8_t, 0x18C76C1B + (uint32_t)edx * 4u);   /* 0x18C24134 mov cl,[edx*4+0x18c76c1b] */
    ecx = SetLow8(ecx, cl);
    a = (uint32_t)edx * 4u + 0x18C76C18u;                  /* 0x18C2413B lea eax,[edx*4+0x18c76c18] */
    eax = (int32_t)a;
    edx = (int32_t)((uint32_t)ebp & 0xFFu);                /* 0x18C24142 mov edx,ebp; 0x18C24144 and edx,0xff */
    ecx &= edx;                                            /* 0x18C2414A and ecx,edx */
    edx = 0;                                               /* 0x18C2414C xor edx,edx */
    dl = GAME_VAR(uint8_t, a);                             /* 0x18C2414E mov dl,[eax] */
    edx = SetLow8(edx, dl);
    edi = ecx + edx * 4;                                   /* 0x18C24150 lea edi,[ecx+edx*4] */
    ecx = 0;                                               /* 0x18C24153 xor ecx,ecx */
    cl = GAME_VAR(uint8_t, a + 1);                         /* 0x18C24155 mov cl,[eax+1] */
    ecx = SetLow8(ecx, cl);
    edi = (int32_t)((uint32_t)edi + (uint32_t)ecx);        /* 0x18C24158 add edi,ecx */
    ecx = (int32_t)((uint32_t)edi * 9u);                   /* 0x18C2415A lea ecx,[edi+edi*8] */
    ecx = (int32_t)((uint32_t)ecx << 4);                   /* 0x18C2415D shl ecx,4 */
    ecx = (int32_t)((uint32_t)ecx + 0x18CA0928u);          /* 0x18C24160 add ecx,0x18ca0928 */
    goto L18C240A9;                                        /* 0x18C24166 jmp */

    /* 0x18C2416B..0x18C241A5: the tile-table call 0x18C2BE80 (cdecl, six arguments), then the flag test */
L18C2416B:
    ret = S4R_GfxLandscapeTileBE80(reinterpret_cast<int32_t *>(&S[0x30 / 4]),   /* p1 = [esp+30] */
                                   reinterpret_cast<int32_t *>(&S[0x40 / 4]),   /* p2 = [esp+40] */
                                   reinterpret_cast<int32_t *>(&S[0x3C / 4]),   /* p3 = [esp+3c] */
                                   &GAME_VAR(uint8_t, 0x18CA11F0),              /* p4 = the flag byte */
                                   0u,                                          /* sel */
                                   &S[0x20 / 4]);                               /* out = [esp+20] */
    eax = (int32_t)ret;                                    /* the callee's eax at its ret */
    al = GAME_VAR(uint8_t, 0x18CA11F0);                    /* 0x18C2418B mov al,[0x18ca11f0] */
    eax = SetLow8(eax, al);
    /* 0x18C24190 add esp,0x18: the cdecl cleanup */
    if (al != 0)
        EXIT_TO(0x18C2432D);                               /* 0x18C24193 test al,al; 0x18C24195 jne */
    ecx = (int32_t)S[0x40 / 4];                            /* 0x18C2419B mov ecx,[esp+40] */
    edi = (int32_t)S[0x3C / 4];                            /* 0x18C2419F mov edi,[esp+3c] */
    if (ecx != edi)
        EXIT_TO(0x18C2427F);                               /* 0x18C241A3 cmp ecx,edi; 0x18C241A5 jne */

    /* 0x18C241AB..0x18C24202: the last tile-table entry, with esi = [0x18CA11D8]; falls through to 0x18C24203 */
    eax = 0;                                               /* 0x18C241AB xor eax,eax */
    edx = 0;                                               /* 0x18C241AD xor edx,edx */
    al = GAME_VAR(uint8_t, 0x18C33868 + (uint32_t)ecx);    /* 0x18C241AF mov al,[ecx+0x18c33868] */
    eax = SetLow8(eax, al);
    ecx = (int32_t)((uint32_t)eax * 39u);                  /* 0x18C241B5..0x18C241BB lea/shl/sub */
    eax = (int32_t)S[0x30 / 4];                            /* 0x18C241BD mov eax,[esp+30] */
    dl = GAME_VAR(uint8_t, 0x18C33868 + (uint32_t)eax);    /* 0x18C241C1 mov dl,[eax+0x18c33868] */
    edx = SetLow8(edx, dl);
    ecx = (int32_t)((uint32_t)ecx + (uint32_t)edx);        /* 0x18C241C7 add ecx,edx */
    edx = (int32_t)((uint32_t)ebp & 0xFFu);                /* 0x18C241C9 mov edx,ebp; 0x18C241CB and edx,0xff */
    a = (uint32_t)ecx * 4u + 0x18C76C18u;                  /* 0x18C241D1 lea eax,[ecx*4+0x18c76c18] */
    eax = (int32_t)a;
    ecx = 0;                                               /* 0x18C241D8 xor ecx,ecx */
    cl = GAME_VAR(uint8_t, a + 3);                         /* 0x18C241DA mov cl,[eax+3] */
    ecx = SetLow8(ecx, cl);
    ecx &= edx;                                            /* 0x18C241DD and ecx,edx */
    edx = 0;                                               /* 0x18C241DF xor edx,edx */
    dl = GAME_VAR(uint8_t, a);                             /* 0x18C241E1 mov dl,[eax] */
    edx = SetLow8(edx, dl);
    esi = ecx + edx * 4;                                   /* 0x18C241E3 lea esi,[ecx+edx*4] */
    ecx = 0;                                               /* 0x18C241E6 xor ecx,ecx */
    cl = GAME_VAR(uint8_t, a + 1);                         /* 0x18C241E8 mov cl,[eax+1] */
    ecx = SetLow8(ecx, cl);
    esi = (int32_t)((uint32_t)esi + (uint32_t)ecx);        /* 0x18C241EB add esi,ecx */
    ecx = (int32_t)((uint32_t)esi * 9u);                   /* 0x18C241ED lea ecx,[esi+esi*8] */
    ecx = (int32_t)((uint32_t)ecx << 4);                   /* 0x18C241F0 shl ecx,4 */
    ecx = (int32_t)((uint32_t)ecx + 0x18CA08C8u);          /* 0x18C241F3 add ecx,0x18ca08c8 */
L18C241F9:
    esi = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);         /* 0x18C241F9 mov esi,[0x18ca11d8] (C1 jumps here) */
    S[0x20 / 4] = (uint32_t)ecx;                           /* 0x18C241FF mov [esp+20],ecx */
    EXIT_TO(0x18C24203);                                   /* 0x18C24203: the next block, in range C1 */

#undef EXIT_TO
}

} // namespace engine::gfxengine
