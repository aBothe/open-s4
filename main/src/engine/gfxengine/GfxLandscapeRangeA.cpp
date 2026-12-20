/*
 * GfxLandscapeRangeA.cpp - the landscape draw body blocks of range A, [0x18C23ADB, 0x18C23DB9) of GfxEngine.dll
 * (see LandscapeBodyRanges.hpp). Entered from the body's flag test at [esp+0x1B] (0x18C23ADB) and from the row
 * branch to 0x18C23BC9. Blocks outside the range return their address to the dispatcher; the draw's own ret does not
 * occur in this range.
 *
 * Stack model: S[N / 4] is [esp+N] of the body (see GfxLandscapeBody.cpp). The byte view B is [esp+N] for byte access.
 * Registers: eax..esi are locals copied from st at the top and copied back before each return. al, cl and dl are the
 * flags of the tile tests, as in the body: a write to al/dl only sets the flag (the e-register is not changed, nothing
 * in this range reads the low byte of a register it has set as a flag).
 *
 * Precision: the original keeps the x87 products of this range in extended precision (fild/fmul/fistp, never stored as
 * float), so the port computes them in double. The factors are 8-bit integers times 24-bit float constants; the product
 * of the first two is exact in double, the third can differ from the 64-bit extended result in its last bit, which
 * matters only when the product lies within 2^-53 relative of a .5 boundary. Single precision would be wrong; double is
 * the closest available type. The integer store (fistp qword) rounds to nearest, ties to even (RoundHalfEven).
 *
 * Calls: range A makes no calls (no call instruction in 0x18C23ADB..0x18C23DB9).
 *
 * Labels: each `L18Cxxxxx:` is the original address of the first instruction of that block; the gotos are the
 * original jumps. All variables are declared at the top, so no goto jumps over an initialisation.
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/LandscapeBodyRanges.hpp"

namespace engine::gfxengine {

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

} // namespace

uint32_t S4R_LandscapeRangeA(uint32_t addr, LandscapeBodyState &st)
{
    uint32_t *S = st.S;                                   /* [esp+N] = S[N / 4] */
    uint8_t *B = reinterpret_cast<uint8_t *>(st.S);       /* byte view: [esp+N] = B[N] */
    int32_t eax = st.eax, ebx = st.ebx, ecx = st.ecx, edx = st.edx, ebp = st.ebp, edi = st.edi, esi = st.esi;
    uint8_t cl = st.cl, al = st.al, dl = st.dl;
    double fv = 0;                                        /* x87 value of the tile tests (see the header) */
    int64_t r = 0;                                        /* the fistp result */

/* copies the registers back into st and leaves the range at target (the dispatcher runs the block there) */
#define LEAVE(target)                                                                   \
    do {                                                                                \
        st.eax = eax; st.ebx = ebx; st.ecx = ecx; st.edx = edx; st.ebp = ebp;          \
        st.edi = edi; st.esi = esi; st.cl = cl; st.al = al; st.dl = dl;                \
        return (uint32_t)(target);                                                      \
    } while (0)

    /* the entries of this range: the body's entries and the jump targets inside the range */
    switch (addr) {
    case 0x18C23ADB: goto L18C23ADB;
    case 0x18C23B8F: goto L18C23B8F;
    case 0x18C23BC9: goto L18C23BC9;
    case 0x18C23BFA: goto L18C23BFA;
    case 0x18C23C28: goto L18C23C28;
    case 0x18C23C42: goto L18C23C42;
    case 0x18C23C47: goto L18C23C47;
    case 0x18C23C5C: goto L18C23C5C;
    case 0x18C23C92: goto L18C23C92;
    case 0x18C23D4F: goto L18C23D4F;
    case 0x18C23D8A: goto L18C23D8A;
    default:
        /* not an entry of this range: nothing to run; the draw is reported as not drawn */
        st.result = false;
        return 0;
    }

L18C23ADB:
    /* 0x18C23ADB..0x18C23AE1: al = [esp+0x1B]; when clear, the draw goes to the column block at 0x18C23BC9 */
    al = B[0x1B];
    if (al == 0)
        goto L18C23BC9;

    /* 0x18C23AE7..0x18C23B20: v = fistp(byte0 * 0x3A508 * 0x33974 * 0x3345C) with its low dword at [esp+0x44] (below);
     * ebp = ([0x18CA11F8] << 4) + ((byte2 >> 7) - 1 & byte2 & 0xF) */
    ebp = GAME_VAR(int32_t, 0x18CA11F8);
    ecx = TileByte(edi, 0);
    S[0x4C / 4] = (uint32_t)ecx;
    ecx = TileByte(edi, 2);
    eax = ecx;
    fv = (double)(int32_t)S[0x4C / 4];                    /* fild dword [esp+0x4C] */
    fv = fv * (double)GAME_VAR(float, 0x18C3A508);
    eax = (int32_t)(((uint32_t)eax >> 7) - 1u);           /* shr eax,7; dec eax */
    fv = fv * (double)GAME_VAR(float, 0x18C33974);
    eax = eax & ecx;                                      /* and eax,ecx */
    eax = eax & 0xF;                                      /* and eax,0xf */
    fv = fv * (double)GAME_VAR(float, 0x18C3345C);
    ebp = (int32_t)((uint32_t)ebp << 4);                  /* shl ebp,4 */
    ebp = ebp + eax;                                      /* add ebp,eax */
    r = RoundHalfEven(fv);                                /* fistp qword [esp+0xA8] */
    S[0xA8 / 4] = (uint32_t)r;
    S[0xAC / 4] = (uint32_t)((uint64_t)r >> 32);
    edx = (int32_t)S[0xA8 / 4];
    S[0x44 / 4] = (uint32_t)edx;

    /* 0x18C23B32..0x18C23B6B: the table index from byte3 and ebp, two entries of 0x18C783DC/E0; eax = table byte of byte1 */
    edx = TileByte(edi, 3);                               /* xor edx; mov dl,[edi+3] */
    ecx = edx;                                            /* mov ecx,edx */
    edx = edx & 7;                                        /* and edx,7 */
    ecx = (int32_t)((uint32_t)ecx >> 3);                  /* shr ecx,3 */
    ecx = ecx & 7;                                        /* and ecx,7 */
    eax = edx + (int32_t)((uint32_t)ebp * 8u);            /* lea eax,[edx+ebp*8] */
    ecx = ecx + (int32_t)((uint32_t)eax * 8u);            /* lea ecx,[ecx+eax*8] */
    edx = (int32_t)GAME_VAR(uint32_t, 0x18C783DC + (uint32_t)ecx * 8u);
    eax = (int32_t)GAME_VAR(uint32_t, 0x18C783E0 + (uint32_t)ecx * 8u);
    ecx = TileByte(edi, 1);                               /* xor ecx; mov cl,[edi+1] */
    S[0x94 / 4] = (uint32_t)eax;
    eax = 0;                                              /* xor eax,eax */
    S[0x98 / 4] = (uint32_t)edx;
    eax = GAME_VAR(uint8_t, 0x18C33A8C + (uint32_t)ecx);  /* mov al,[ecx+0x18C33A8C] */
    S[0x40 / 4] = (uint32_t)eax;

    /* 0x18C23B75..0x18C23B81: dl = (byte2 & 0x40) != 0, kept at [esp+0xCC] */
    dl = (TileByte(edi, 2) & 0x40) != 0 ? 1 : 0;          /* mov dl,[edi+2]; test dl,0x40; seta dl */
    B[0xCC] = dl;

    /* 0x18C23B7E..0x18C23B8D: the table byte 0x1C takes the block at 0x18C23B8F; 0x1D too; others go to 0x18C23BFA */
    if (eax == 0x1C)
        goto L18C23B8F;
    if (eax != 0x1D)
        goto L18C23BFA;

L18C23B8F:
    /* 0x18C23B8F..0x18C23BC7: the entry of 0x18C793DC for the byte-3 index; below 0x3C it is the constant 0x10 */
    edx = GAME_VAR(int32_t, 0x18CA11F8);
    eax = 0;                                              /* xor eax,eax */
    eax = TileByte(edi, 3);                               /* mov al,[edi+3] */
    ecx = eax;
    ecx = ecx & 7;                                        /* and ecx,7 */
    edx = (int32_t)((uint32_t)edx << 7);                  /* shl edx,7 */
    eax = (int32_t)((uint32_t)eax >> 3);                  /* shr eax,3 */
    ecx = ecx + edx;                                      /* add ecx,edx */
    eax = eax & 7;                                        /* and eax,7 */
    eax = eax + (int32_t)((uint32_t)ecx * 8u);            /* lea eax,[eax+ecx*8] */
    ecx = (int32_t)GAME_VAR(uint32_t, 0x18C793DC + (uint32_t)eax * 8u);
    ecx = ecx & 0xFF;                                     /* and ecx,0xff */
    if (ecx > 0x3B)
        goto L18C23BFA;                                   /* jg 0x18C23BFA */
    S[0x40 / 4] = 0x10;
    goto L18C23BFA;                                       /* jmp 0x18C23BFA */

L18C23BC9:
    /* 0x18C23BC9..0x18C23BF2: the fallback values when the tile is outside the clip */
    edx = (int32_t)GAME_VAR(uint32_t, 0x18C76B9C);
    eax = (int32_t)GAME_VAR(uint32_t, 0x18C76BDC);
    S[0x44 / 4] = 0;
    S[0x40 / 4] = 7;
    S[0x98 / 4] = (uint32_t)edx;
    S[0x94 / 4] = (uint32_t)eax;
    B[0xCC] = 0;

L18C23BFA:
    /* 0x18C23BFA..0x18C23C0B: the column is compared with the limit at [esp+0x88]; past it, the draw goes to 0x18C2549A */
    eax = (int32_t)S[0x34 / 4];
    ecx = (int32_t)S[0x88 / 4];
    S[0x4C / 4] = (uint32_t)eax;
    if (eax >= ecx)
        LEAVE(0x18C2549A);

    /* 0x18C23C11..0x18C23C3B: [esp+0xE0] = [esp+0xD8] + [esp+0xDC]; edi = [esp+0xB8]; the flag at [esp+0x13] is set for 0 <= edi < stride */
    ecx = (int32_t)S[0xD8 / 4];
    edx = (int32_t)S[0xDC / 4];
    ecx = ecx + edx;
    S[0xE0 / 4] = (uint32_t)ecx;

L18C23C28:
    /* 0x18C23C28..0x18C23C3B: entered from range C3 (its return of 0x18C23C28); edi = [esp+0xB8] */
    edi = (int32_t)S[0xB8 / 4];
    ecx = GAME_VAR(int32_t, 0x18CA07F8);
    if (edi < 0)
        goto L18C23C42;                                   /* test edi,edi; jl */
    B[0x13] = 1;                                          /* mov byte [esp+0x13],1 (flags from the cmp below) */
    if (edi < ecx)
        goto L18C23C47;                                   /* cmp edi,ecx; jl */

L18C23C42:
    B[0x13] = 0;

L18C23C47:
    /* 0x18C23C47..0x18C23C5A: dl = 0 <= [esp+0xF8] < stride */
    eax = (int32_t)S[0xF8 / 4];
    if (eax < 0)
        goto L18C23C5A;
    if (eax >= ecx)
        goto L18C23C5A;
    dl = 1;
    goto L18C23C5C;

L18C23C5A:
    dl = 0;

L18C23C5C:
    /* 0x18C23C5C..0x18C23C79: al = 0 <= [0x18CA11F1] + [esp+0x4C] + 1 < stride; the row limit sets the flag 0x18CA11F8 to 15 */
    ebp = (int32_t)S[0x4C / 4];
    eax = GAME_VAR(uint8_t, 0x18CA11F1);                  /* xor eax; mov al,[0x18CA11F1] */
    eax = (int32_t)((uint32_t)eax + (uint32_t)ebp + 1u);  /* lea eax,[eax+ebp+1] */
    if (eax < 0)
        goto L18C23C77;
    if (eax >= ecx)
        goto L18C23C77;
    al = 1;
    goto L18C23C79;

L18C23C77:
    al = 0;

L18C23C79:
    ecx = GAME_VAR(int32_t, 0x18C3A510);
    B[0x1B] = al;
    ecx = (int32_t)((uint32_t)ecx - 1u);                  /* dec ecx */
    if (edi != ecx)
        goto L18C23C92;                                   /* cmp edi,ecx; jne */
    GAME_VAR(int32_t, 0x18CA11F8) = 0xF;

L18C23C92:
    /* 0x18C23C92..0x18C23C9B: ebp = [esp+0x70] + 4, the tile pointer of the column; al and dl must both be set */
    ebp = (int32_t)((uint32_t)S[0x70 / 4] + 4u);          /* mov ebp,[esp+0x70]; add ebp,4 */
    if (al == 0)
        goto L18C23D8A;                                   /* test al,al; je */
    if (dl == 0)
        goto L18C23D8A;                                   /* test dl,dl; je */

    /* 0x18C23CA9..0x18C23CB0: the tile at ebp: byte0 is stored at [esp+0x70], byte2 is in ecx */
    edx = 0;
    ecx = 0;
    edx = TileByte(ebp, 0);                               /* xor edx; mov dl,[ebp] */
    ecx = TileByte(ebp, 2);                               /* xor ecx; mov cl,[ebp+2] */
    S[0x70 / 4] = (uint32_t)edx;

    /* 0x18C23CB7..0x18C23CD6: v = fistp(byte0 * 0x3A508 * 0x33974 * 0x3345C) with ebp's table row (edi = [0x18CA11F8] << 4) */
    edi = GAME_VAR(int32_t, 0x18CA11F8);
    fv = (double)(int32_t)S[0x70 / 4];                    /* fild dword [esp+0x70] */
    edi = (int32_t)((uint32_t)edi << 4);                  /* shl edi,4 */
    fv = fv * (double)GAME_VAR(float, 0x18C3A508);
    fv = fv * (double)GAME_VAR(float, 0x18C33974);
    fv = fv * (double)GAME_VAR(float, 0x18C3345C);
    r = RoundHalfEven(fv);                                /* fistp qword [esp+0xA8] */
    S[0xA8 / 4] = (uint32_t)r;
    S[0xAC / 4] = (uint32_t)((uint64_t)r >> 32);

    /* 0x18C23CDD..0x18C23CF8: the table index from byte2 (the eax part), byte3 and edi */
    eax = (int32_t)S[0xA8 / 4];                           /* mov eax,[esp+0xA8] */
    S[0xA4 / 4] = (uint32_t)eax;                          /* mov [esp+0xA4],eax */
    eax = ecx;                                            /* mov eax,ecx (ecx is byte2) */
    eax = (int32_t)(((uint32_t)eax >> 7) - 1u);           /* shr eax,7; dec eax */
    eax = eax & ecx;                                      /* and eax,ecx */
    ecx = 0;
    ecx = TileByte(ebp, 3);                               /* xor ecx; mov cl,[ebp+3] */
    eax = eax & 0xF;                                      /* and eax,0xf */
    edx = ecx;                                            /* mov edx,ecx */
    ecx = ecx & 7;                                        /* and ecx,7 */
    edi = edi + eax;                                      /* add edi,eax */
    edx = (int32_t)(((uint32_t)edx >> 3) & 7u);           /* shr edx,3; and edx,7 */
    ecx = ecx + (int32_t)((uint32_t)edi * 8u);            /* lea ecx,[ecx+edi*8] */
    edx = edx + (int32_t)((uint32_t)ecx * 8u);            /* lea edx,[edx+ecx*8] */

    /* 0x18C23D0E..0x18C23D4D: the two table entries of 0x18C783DC/E0; the byte1 table byte goes to [esp+0x3C] (edi) */
    eax = (int32_t)GAME_VAR(uint32_t, 0x18C783DC + (uint32_t)edx * 8u);
    ecx = (int32_t)GAME_VAR(uint32_t, 0x18C783E0 + (uint32_t)edx * 8u);
    edx = 0;                                              /* xor edx,edx */
    S[0x34 / 4] = (uint32_t)eax;
    edx = TileByte(ebp, 1);                               /* mov dl,[ebp+1] */
    eax = 0;                                              /* xor eax,eax */
    S[0x68 / 4] = (uint32_t)ecx;
    eax = GAME_VAR(uint8_t, 0x18C33A8C + (uint32_t)edx);  /* mov al,[edx+0x18C33A8C] */
    edi = eax;                                            /* mov edi,eax */
    S[0x3C / 4] = (uint32_t)edi;
    B[0x8C] = (TileByte(ebp, 2) & 0x40) != 0 ? 1 : 0;     /* mov cl,[ebp+2]; test cl,0x40; seta [esp+0x8C] */
    if (edi == 0x1C)
        goto L18C23D4F;                                   /* cmp edi,0x1c; je */
    if (edi != 0x1D)
        LEAVE(0x18C23DB9);                                /* cmp edi,0x1d; jne 0x18C23DB9 */

L18C23D4F:
    /* 0x18C23D4F..0x18C23D88: the entry of 0x18C793DC for the byte-3 index; below 0x3C it is the constant 0x10 */
    ecx = GAME_VAR(int32_t, 0x18CA11F8);
    eax = 0;                                              /* xor eax,eax */
    eax = TileByte(ebp, 3);                               /* mov al,[ebp+3] */
    edx = eax;                                            /* mov edx,eax */
    edx = edx & 7;                                        /* and edx,7 */
    ecx = (int32_t)((uint32_t)ecx << 7);                  /* shl ecx,7 */
    eax = (int32_t)((uint32_t)eax >> 3);                  /* shr eax,3 */
    edx = edx + ecx;                                      /* add edx,ecx */
    eax = eax & 7;                                        /* and eax,7 */
    eax = eax + (int32_t)((uint32_t)edx * 8u);            /* lea eax,[eax+edx*8] */
    ecx = (int32_t)GAME_VAR(uint32_t, 0x18C793DC + (uint32_t)eax * 8u);
    ecx = ecx & 0xFF;                                     /* and ecx,0xff */
    if (ecx > 0x3B)
        LEAVE(0x18C23DB9);                                /* cmp ecx,0x3b; jg 0x18C23DB9 */
    edi = 0x10;                                           /* mov edi,0x10 */
    S[0x3C / 4] = (uint32_t)edi;
    LEAVE(0x18C23DB9);                                    /* jmp 0x18C23DB9 */

L18C23D8A:
    /* 0x18C23D8A..0x18C23DB1: the fallback values when the tile is outside the clip */
    edx = (int32_t)GAME_VAR(uint32_t, 0x18C76B9C);
    eax = (int32_t)GAME_VAR(uint32_t, 0x18C76BDC);
    edi = 7;
    S[0xA4 / 4] = 0;
    S[0x3C / 4] = (uint32_t)edi;
    S[0x34 / 4] = (uint32_t)edx;
    S[0x68 / 4] = (uint32_t)eax;
    B[0x8C] = 0;

    /* 0x18C23DB9: the range ends here; the next block is in the next range */
    LEAVE(0x18C23DB9);

#undef LEAVE
}

} // namespace engine::gfxengine
