/*
 * TileTriple.cpp - 0x18C2BE80 of GfxEngine.dll, a landscape tile helper of the landscape draw.
 *
 * Convention: cdecl (the function ends in a plain ret; the caller does add esp,0x18). Six stack arguments, entry esp = E:
 *   [E+0x04] a1  int32_t *p1    read (v1 = *p1) and written (*p1 = tile)
 *   [E+0x08] a2  int32_t *p2    read and written
 *   [E+0x0C] a3  int32_t *p3    read and written
 *   [E+0x10] a4  uint8_t *p4    written: 0 at the top of the body, 1 in the all-distinct path (0x18C2C07C)
 *   [E+0x14] a5  uint32_t sel   a value; only its low byte is used (masked with 0xFF, compared with 0)
 *   [E+0x18] a6  uint32_t *out  written with a table address (0x18CA08C8 + 24 * index) on the table paths
 * Return: eax as the original leaves it at each ret (the tile value, or the index term of the table path).
 *
 * Calls: none. x87: none. Globals: bytes 0x18C33868, 0x18C3386D, 0x18C3386F; the byte table at 0x18C76C18 (read only).
 * The table address 0x18CA08C8 is an address constant in lea, not a memory read.
 *
 * The labels are named after what their branch does; the listing address of each is in the comment below it.
 */
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/TileTriple.hpp"

namespace engine::gfxengine::landscape {

namespace {

/* 1 when v == c, else 0 (the original's cmp / sete / cdq / xor / sub sequence, whose result is 0 or 1) */
inline int32_t TileIs(int32_t v, int32_t c) { return v == c ? 1 : 0; }

/* 0x18C2BF8A..0x18C2BFA4: in range when not below 0x60 (jl) and not above 0x63 (jg) */
inline bool TileInRange(int32_t v) { return !(v < 0x60 || v > 0x63); }

/*
 * 0x18C2BFCD..0x18C2BFFA: the normalization applied to *p1, *p2 and *p3 before the pair tests.
 * Below 0x60: 0 becomes 0x63, other values are kept (test / jne). 0x60..0x62 become 0x63. 0x63 and above are kept.
 */
inline int32_t TileNormalize(int32_t v)
{
    if (v < 0x60)
        return v != 0 ? v : 0x63;
    if (v < 0x63)
        return 0x63;
    return v;
}

} // namespace

/* 0x18C2BE80, cdecl, six stack arguments (see the file comment). Returns the eax the original leaves at its ret. */
uint32_t TileTriple::Resolve(int32_t *p1, int32_t *p2, int32_t *p3, uint8_t *p4, uint32_t sel, uint32_t *out)
{
    /* the byte table at 0x18C76C18 (4-byte entries, read only) */
    const uint8_t *tbl = reinterpret_cast<const uint8_t *>(uintptr_t((GFX_ADDR(S4R_landscapeColours) + 0x80)));
    const uint8_t *e = NULL;

    int32_t v1 = 0, v2 = 0, v3 = 0;
    int32_t n60 = 0, n61 = 0, n62 = 0, n63 = 0, sum = 0;
    int32_t tile = 0;
    int32_t A = 0, B = 0, C = 0;               /* esi, eax, edx of the pair tests: the normalized *p1, *p2, *p3 */
    int32_t idx = 0;
    uint32_t bump = 0;                         /* edi of the table paths: the +1 term */
    uint32_t ecxv = 0;                         /* ecx of the table paths: the base term 0, 2 or 4 */
    uint32_t eaxv = 0;                         /* eax of the table paths: the base term 1, 3 or 5 */
    uint32_t selLo = 0;
    uint32_t t = 0, u = 0, ret = 0;
    uint32_t x = 0;

    /* 0x18C2BE80..0x18C2BE8D: v1 = *p1 (ebp), v3 = *p3 (esi) */
    v1 = *p1;
    v3 = *p3;
    /* 0x18C2BE9F: v2 = *p2 (edi) */
    v2 = *p2;

    /* 0x18C2BEA5..0x18C2BEC1: n60 = count of the values equal to 0x60 (ebx) */
    n60 = TileIs(v3, 0x60) + TileIs(v2, 0x60) + TileIs(v1, 0x60);
    /* 0x18C2BEC3..0x18C2BEEE: n61 = count equal to 0x61 (ecx) */
    n61 = TileIs(v3, 0x61) + TileIs(v2, 0x61) + TileIs(v1, 0x61);
    /* 0x18C2BEF0..0x18C2BF1F: n62 = count equal to 0x62 (edi); the second term reloads *p2 at 0x18C2BF05 */
    n62 = TileIs(v3, 0x62) + TileIs(*p2, 0x62) + TileIs(v1, 0x62);
    /* 0x18C2BF21..0x18C2BF45: n63 = count equal to 0x63 (esi); *p2 reloaded at 0x18C2BF36 */
    n63 = TileIs(v3, 0x63) + TileIs(*p2, 0x63) + TileIs(v1, 0x63);
    /* 0x18C2BF48..0x18C2BF52: ebp = a4; *p4 = 0 */
    *p4 = 0;

    /* 0x18C2BF5A..0x18C2BF64: sum = n63 + n62 + n61 + n60 (eax); exactly two tile values take the pair path */
    sum = n63 + n62 + n61 + n60;
    if (sum != 2)
        goto normalizeAndCompare;

    /* 0x18C2BF66..0x18C2BF83: the new tile value: 0x63 if n63 > 0, else 0x62 if n62 > 0, else 0x60 + (n61 > 0) */
    if (n63 > 0)
        tile = 0x63;                           /* 0x18C2BF6A */
    else if (n62 > 0)
        tile = 0x62;                           /* 0x18C2BF75 */
    else
        tile = 0x60 + (n61 > 0 ? 1 : 0);       /* 0x18C2BF7C..0x18C2BF83: xor eax; test ecx; setg; add 0x60 */

    /* 0x18C2BF86..0x18C2BFA4: *p1 must be in range, then *p2 */
    if (!TileInRange(*p1))
        goto storeThirdAndSecond;
    if (!TileInRange(*p2))
        goto storeThirdAndFirst;

    /* 0x18C2BFA6..0x18C2BFAE */
    *p2 = tile;
    *p1 = tile;
    return (uint32_t)tile;

storeThirdAndFirst:
    /* 0x18C2BFAF..0x18C2BFBB: *p3 = tile; *p1 = tile */
    *p3 = tile;
    *p1 = tile;
    return (uint32_t)tile;

storeThirdAndSecond:
    /* 0x18C2BFBC..0x18C2BFCC: *p3 = tile; *p2 = tile */
    *p3 = tile;
    *p2 = tile;
    return (uint32_t)tile;

normalizeAndCompare:
    /* 0x18C2BFCD..0x18C2BFE1: A = normalized *p1 (esi) */
    A = TileNormalize(*p1);
    /* 0x18C2BFE6..0x18C2BFFA: B = normalized *p2 (eax) */
    B = TileNormalize(*p2);
    /* 0x18C2BFFF..0x18C2C013: C = normalized *p3 (edx) */
    C = TileNormalize(*p3);

    /* 0x18C2C018..0x18C2C023: A == B; then B == C; then C == 0x63 */
    if (A != B)
        goto compareThirdWithSecond;
    if (B != C)
        goto compareThirdWithFirst;
    if (C != 0x63)
        goto compareThirdWithSecond;
    goto uniformTile;                           /* all three 0x63: the table path at 0x18C2C025 */

compareThirdWithSecond:
    /* 0x18C2C062..0x18C2C068: C == B -> store */
    if (C == B)
        goto storeNormalized;

compareThirdWithFirst:
    /* 0x18C2C06A..0x18C2C070: C == A -> store */
    if (C == A)
        goto storeNormalized;

    /* 0x18C2C072..0x18C2C078 (fall-through when none is equal): A == B -> store; otherwise the all-distinct path */
    if (A == B)
        goto storeNormalized;

    /* 0x18C2C07A: all three distinct */
    /* 0x18C2C07C: *p4 = 1 (ebp = a4) */
    *p4 = 1;
    /* 0x18C2C080..0x18C2C098: idx = 39 * byte[0x18C3386F] + byte[0x18C3386D]; ebx = 0x18C76C18 + 4 * idx */
    idx = 39 * (int32_t)TextureKindByte(7) + (int32_t)TextureKindByte(5);
    e = tbl + 4 * idx;
    /* 0x18C2C09A..0x18C2C0A1: ecx = 0, edi = 0 */
    bump = 0;
    ecxv = 0;
    /* 0x18C2C0A3..0x18C2C0A7: cmp byte ptr [a5], cl (cl = 0); jne 0x18C2C142 */
    selLo = sel & 0xFFu;
    if (selLo != 0)
        goto selectedOrder;

    /* 0x18C2C0AD..0x18C2C0C1: A == 0x10 */
    if (A != 0x10)
        goto firstNot10;
    /* 0x18C2C0B2..0x18C2C0BC: B == 0x30 and C == 0x63 gives ecx = 2 */
    if (B != 0x30)
        goto first10SecondNot30;
    if (C != 0x63)
        goto lookupTriple;
    ecxv = 2;
    goto lookupTriple;

firstNot10:
    /* 0x18C2C0C3..0x18C2C0D0: A == 0x30; B == 0x63 and C == 0x10 gives ecx = 4 */
    if (A != 0x30)
        goto firstNot30;
    if (B != 0x63)
        goto first30SecondNot63;
    if (C != 0x10)
        goto lookupTriple;
    ecxv = 4;
    goto lookupTriple;

first30SecondNot63:
    /* 0x18C2C0D9..0x18C2C0E8: A == 0x30, B == 0x10 and C == 0x63: edi = 1, ecx = 2 */
    if (B != 0x10)
        goto lookupTriple;
    if (C != 0x63)
        goto lookupTriple;
    bump = 1;
    ecxv = 2;
    goto lookupTriple;

first10SecondNot30:
    /* 0x18C2C0EF..0x18C2C0FE: A == 0x10, B == 0x63 and C == 0x30: edi = 1, ecx = 4 */
    if (B != 0x63)
        goto lookupTriple;
    if (C != 0x30)
        goto lookupTriple;
    bump = 1;
    ecxv = 4;
    goto lookupTriple;

firstNot30:
    /* 0x18C2C105..0x18C2C114: A == 0x63, B == 0x30 and C == 0x10: edi = 1 (ecx stays 0) */
    if (A != 0x63)
        goto lookupTriple;
    if (B != 0x30)
        goto lookupTriple;
    if (C != 0x10)
        goto lookupTriple;
    bump = 1;
    /* falls to 0x18C2C119 */

lookupTriple:
    /* 0x18C2C119..0x18C2C141: t = byte[e+1] + 4 * (byte[e] + bump); u = ecx + 6 * t; eax = 3 * u;
     * *out = 8 * eax + 0x18CA08C8 (= 24 * u + base); return eax (= 3 * u) */
    t = (uint32_t)e[1] + 4u * ((uint32_t)e[0] + bump);
    u = ecxv + 6u * t;
    ret = 3u * u;
    *out = 8u * ret + GFX_ADDR(S4R_vertexTemplates);
    return ret;

selectedOrder:
    /* 0x18C2C142..0x18C2C1AB: the non-zero select byte: eax = 1, 3 or 5 */
    if (A != 0x10)
        goto selFirstNot10;
    if (B != 0x30)
        goto selFirst10SecondNot30;
    if (C != 0x63)
        goto selOtherOrder;
    eaxv = 1;
    goto selLookup;

selFirstNot10:
    /* 0x18C2C158..0x18C2C15B */
    if (A != 0x30)
        goto selFirstNot30;
    /* 0x18C2C15D..0x18C2C167 */
    if (B != 0x63)
        goto selFirst30SecondNot63;
    if (C != 0x10)
        goto selOtherOrder;
    eaxv = 3;
    goto selLookup;

selFirst30SecondNot63:
    /* 0x18C2C16E..0x18C2C178: A == 0x30, B == 0x10, C == 0x63: edi = 1, eax = 1 */
    if (B != 0x10)
        goto selOtherOrder;
    if (C != 0x63)
        goto selOtherOrder;
    bump = 1;
    eaxv = bump;
    goto selLookup;

selFirst10SecondNot30:
    /* 0x18C2C181..0x18C2C18B: A == 0x10, B == 0x63, C == 0x30: edi = 1, eax = 3 */
    if (B != 0x63)
        goto selOtherOrder;
    if (C != 0x30)
        goto selOtherOrder;
    bump = 1;
    eaxv = 3;
    goto selLookup;

selFirstNot30:
    /* 0x18C2C197..0x18C2C1A6: A == 0x63, B == 0x30, C == 0x10: edi = 1 (eax falls to 5) */
    if (A != 0x63)
        goto selOtherOrder;
    if (B != 0x30)
        goto selOtherOrder;
    if (C != 0x10)
        goto selOtherOrder;
    bump = 1;
    /* falls to 0x18C2C1AB */

selOtherOrder:
    /* 0x18C2C1AB: eax = 5 */
    eaxv = 5;

selLookup:
    /* 0x18C2C1B0..0x18C2C1C1: t = byte[e+1] + 4 * (byte[e] + bump); eax = eaxv + 6 * t */
    t = (uint32_t)e[1] + 4u * ((uint32_t)e[0] + bump);
    u = eaxv + 6u * t;
    goto storeTableEntry;

uniformTile:
    /* 0x18C2C025..0x18C2C05D: x = byte[0x18C33868]; the table entry is 0x18C76C18 + 160 * x; selLo = a5 & 0xFF.
     * eax = selLo + 6 * (byte[e+1] + 4 * byte[e]) */
    x = (uint32_t)TextureKindByte(0);
    e = tbl + 160u * x;
    selLo = sel & 0xFFu;
    t = (uint32_t)e[1] + 4u * (uint32_t)e[0];
    u = selLo + 6u * t;
    /* falls to 0x18C2C1C4 */

storeTableEntry:
    /* 0x18C2C1C4..0x18C2C1D8: *out = 24 * u + 0x18CA08C8, eax = that value; ret */
    ret = 24u * u + GFX_ADDR(S4R_vertexTemplates);
    *out = ret;
    return ret;

storeNormalized:
    /* 0x18C2C1D9..0x18C2C1E3: *p1 = A (esi); *p2 = B (eax); *p3 = C (edx); return B */
    *p1 = A;
    *p2 = B;
    *p3 = C;
    return (uint32_t)B;
}

/* hook entry of 0x18C2BE80 */
uint32_t CC_CDECL S4R_TileTriple_Resolve(int32_t *p1, int32_t *p2, int32_t *p3, uint8_t *p4, uint32_t sel, uint32_t *out)
{
    return TileTriple::Resolve(p1, p2, p3, p4, sel, out);
}

} // namespace engine::gfxengine::landscape
