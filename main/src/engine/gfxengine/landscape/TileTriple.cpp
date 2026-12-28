/*
 * TileTriple.cpp - 0x18C2BE80 of GfxEngine.dll, a landscape tile helper of the landscape draw.
 *
 * Convention: cdecl (the function ends in a plain ret; the caller does add esp,0x18). Six stack arguments, entry esp = E:
 *   [E+0x04] a1  int32_t *firstTile    read (firstValue = *firstTile) and written (*firstTile = tile)
 *   [E+0x08] a2  int32_t *secondTile   read and written
 *   [E+0x0C] a3  int32_t *thirdTile    read and written
 *   [E+0x10] a4  uint8_t *distinctFlag written: 0 at the top of the body, 1 in the all-distinct path (0x18C2C07C)
 *   [E+0x14] a5  uint32_t selectByte   a value; only its low byte is used (masked with 0xFF, compared with 0)
 *   [E+0x18] a6  uint32_t *out         written with a table address (0x18CA08C8 + 24 * index) on the table paths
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

/* 1 when value == constant, else 0 (the original's cmp / sete / cdq / xor / sub sequence, whose result is 0 or 1) */
inline int32_t TileIs(int32_t value, int32_t constant) { return value == constant ? 1 : 0; }

/* 0x18C2BF8A..0x18C2BFA4: in range when not below 0x60 (jl) and not above 0x63 (jg) */
inline bool TileInRange(int32_t value) { return !(value < 0x60 || value > 0x63); }

/*
 * 0x18C2BFCD..0x18C2BFFA: the normalization applied to *firstTile, *secondTile and *thirdTile before the pair tests.
 * Below 0x60: 0 becomes 0x63, other values are kept (test / jne). 0x60..0x62 become 0x63. 0x63 and above are kept.
 */
inline int32_t TileNormalize(int32_t value)
{
    if (value < 0x60)
        return value != 0 ? value : 0x63;
    if (value < 0x63)
        return 0x63;
    return value;
}

} // namespace

/* 0x18C2BE80, cdecl, six stack arguments (see the file comment). Returns the eax the original leaves at its ret. */
uint32_t TileTriple::Resolve(int32_t *firstTile, int32_t *secondTile, int32_t *thirdTile, uint8_t *distinctFlag,
                             uint32_t selectByte, uint32_t *out)
{
    /* the byte table at 0x18C76C18 (4-byte entries, read only) */
    const uint8_t *byteTable = reinterpret_cast<const uint8_t *>(uintptr_t((GFX_ADDR(S4R_landscapeColours) + 0x80)));
    const uint8_t *entry = NULL;

    int32_t firstValue = 0, secondValue = 0, thirdValue = 0;
    int32_t countOf60 = 0, countOf61 = 0, countOf62 = 0, countOf63 = 0, pairCount = 0;
    int32_t tile = 0;
    int32_t firstNormalized = 0, secondNormalized = 0, thirdNormalized = 0;   /* esi, eax, edx of the pair tests */
    int32_t entryIndex = 0;
    uint32_t plusOne = 0;                      /* edi of the table paths: the +1 term */
    uint32_t baseTerm = 0;                     /* ecx of the table paths: the base term 0, 2 or 4 */
    uint32_t selectBase = 0;                   /* eax of the table paths: the base term 1, 3 or 5 */
    uint32_t selectLow = 0;
    uint32_t tableIndex = 0, offsetIndex = 0, result = 0;
    uint32_t textureKind = 0;

    /* 0x18C2BE80..0x18C2BE8D: firstValue = *firstTile (ebp), thirdValue = *thirdTile (esi) */
    firstValue = *firstTile;
    thirdValue = *thirdTile;
    /* 0x18C2BE9F: secondValue = *secondTile (edi) */
    secondValue = *secondTile;

    /* 0x18C2BEA5..0x18C2BEC1: countOf60 = count of the values equal to 0x60 (ebx) */
    countOf60 = TileIs(thirdValue, 0x60) + TileIs(secondValue, 0x60) + TileIs(firstValue, 0x60);
    /* 0x18C2BEC3..0x18C2BEEE: countOf61 = count equal to 0x61 (ecx) */
    countOf61 = TileIs(thirdValue, 0x61) + TileIs(secondValue, 0x61) + TileIs(firstValue, 0x61);
    /* 0x18C2BEF0..0x18C2BF1F: countOf62 = count equal to 0x62 (edi); the second term reloads *secondTile at 0x18C2BF05 */
    countOf62 = TileIs(thirdValue, 0x62) + TileIs(*secondTile, 0x62) + TileIs(firstValue, 0x62);
    /* 0x18C2BF21..0x18C2BF45: countOf63 = count equal to 0x63 (esi); *secondTile reloaded at 0x18C2BF36 */
    countOf63 = TileIs(thirdValue, 0x63) + TileIs(*secondTile, 0x63) + TileIs(firstValue, 0x63);
    /* 0x18C2BF48..0x18C2BF52: ebp = a4; *distinctFlag = 0 */
    *distinctFlag = 0;

    /* 0x18C2BF5A..0x18C2BF64: pairCount = countOf63 + countOf62 + countOf61 + countOf60 (eax); exactly two tile values take the pair path */
    pairCount = countOf63 + countOf62 + countOf61 + countOf60;
    if (pairCount != 2)
        goto normalizeAndCompare;

    /* 0x18C2BF66..0x18C2BF83: the new tile value: 0x63 if countOf63 > 0, else 0x62 if countOf62 > 0, else 0x60 + (countOf61 > 0) */
    if (countOf63 > 0)
        tile = 0x63;                           /* 0x18C2BF6A */
    else if (countOf62 > 0)
        tile = 0x62;                           /* 0x18C2BF75 */
    else
        tile = 0x60 + (countOf61 > 0 ? 1 : 0); /* 0x18C2BF7C..0x18C2BF83: xor eax; test ecx; setg; add 0x60 */

    /* 0x18C2BF86..0x18C2BFA4: *firstTile must be in range, then *secondTile */
    if (!TileInRange(*firstTile))
        goto storeThirdAndSecond;
    if (!TileInRange(*secondTile))
        goto storeThirdAndFirst;

    /* 0x18C2BFA6..0x18C2BFAE */
    *secondTile = tile;
    *firstTile = tile;
    return (uint32_t)tile;

storeThirdAndFirst:
    /* 0x18C2BFAF..0x18C2BFBB: *thirdTile = tile; *firstTile = tile */
    *thirdTile = tile;
    *firstTile = tile;
    return (uint32_t)tile;

storeThirdAndSecond:
    /* 0x18C2BFBC..0x18C2BFCC: *thirdTile = tile; *secondTile = tile */
    *thirdTile = tile;
    *secondTile = tile;
    return (uint32_t)tile;

normalizeAndCompare:
    /* 0x18C2BFCD..0x18C2BFE1: firstNormalized = normalized *firstTile (esi) */
    firstNormalized = TileNormalize(*firstTile);
    /* 0x18C2BFE6..0x18C2BFFA: secondNormalized = normalized *secondTile (eax) */
    secondNormalized = TileNormalize(*secondTile);
    /* 0x18C2BFFF..0x18C2C013: thirdNormalized = normalized *thirdTile (edx) */
    thirdNormalized = TileNormalize(*thirdTile);

    /* 0x18C2C018..0x18C2C023: first == second; then second == third; then third == 0x63 */
    if (firstNormalized != secondNormalized)
        goto compareThirdWithSecond;
    if (secondNormalized != thirdNormalized)
        goto compareThirdWithFirst;
    if (thirdNormalized != 0x63)
        goto compareThirdWithSecond;
    goto uniformTile;                           /* all three 0x63: the table path at 0x18C2C025 */

compareThirdWithSecond:
    /* 0x18C2C062..0x18C2C068: third == second -> store */
    if (thirdNormalized == secondNormalized)
        goto storeNormalized;

compareThirdWithFirst:
    /* 0x18C2C06A..0x18C2C070: third == first -> store */
    if (thirdNormalized == firstNormalized)
        goto storeNormalized;

    /* 0x18C2C072..0x18C2C078 (fall-through when none is equal): first == second -> store; otherwise the all-distinct path */
    if (firstNormalized == secondNormalized)
        goto storeNormalized;

    /* 0x18C2C07A: all three distinct */
    /* 0x18C2C07C: *distinctFlag = 1 (ebp = a4) */
    *distinctFlag = 1;
    /* 0x18C2C080..0x18C2C098: entryIndex = 39 * byte[0x18C3386F] + byte[0x18C3386D]; ebx = 0x18C76C18 + 4 * entryIndex */
    entryIndex = 39 * (int32_t)TextureKindByte(7) + (int32_t)TextureKindByte(5);
    entry = byteTable + 4 * entryIndex;
    /* 0x18C2C09A..0x18C2C0A1: ecx = 0, edi = 0 */
    plusOne = 0;
    baseTerm = 0;
    /* 0x18C2C0A3..0x18C2C0A7: cmp byte ptr [a5], cl (cl = 0); jne 0x18C2C142 */
    selectLow = selectByte & 0xFFu;
    if (selectLow != 0)
        goto selectedOrder;

    /* 0x18C2C0AD..0x18C2C0C1: firstNormalized == 0x10 */
    if (firstNormalized != 0x10)
        goto firstNot10;
    /* 0x18C2C0B2..0x18C2C0BC: secondNormalized == 0x30 and thirdNormalized == 0x63 gives ecx = 2 */
    if (secondNormalized != 0x30)
        goto first10SecondNot30;
    if (thirdNormalized != 0x63)
        goto lookupTriple;
    baseTerm = 2;
    goto lookupTriple;

firstNot10:
    /* 0x18C2C0C3..0x18C2C0D0: firstNormalized == 0x30; secondNormalized == 0x63 and thirdNormalized == 0x10 gives ecx = 4 */
    if (firstNormalized != 0x30)
        goto firstNot30;
    if (secondNormalized != 0x63)
        goto first30SecondNot63;
    if (thirdNormalized != 0x10)
        goto lookupTriple;
    baseTerm = 4;
    goto lookupTriple;

first30SecondNot63:
    /* 0x18C2C0D9..0x18C2C0E8: firstNormalized == 0x30, secondNormalized == 0x10 and thirdNormalized == 0x63: edi = 1, ecx = 2 */
    if (secondNormalized != 0x10)
        goto lookupTriple;
    if (thirdNormalized != 0x63)
        goto lookupTriple;
    plusOne = 1;
    baseTerm = 2;
    goto lookupTriple;

first10SecondNot30:
    /* 0x18C2C0EF..0x18C2C0FE: firstNormalized == 0x10, secondNormalized == 0x63 and thirdNormalized == 0x30: edi = 1, ecx = 4 */
    if (secondNormalized != 0x63)
        goto lookupTriple;
    if (thirdNormalized != 0x30)
        goto lookupTriple;
    plusOne = 1;
    baseTerm = 4;
    goto lookupTriple;

firstNot30:
    /* 0x18C2C105..0x18C2C114: firstNormalized == 0x63, secondNormalized == 0x30 and thirdNormalized == 0x10: edi = 1 (ecx stays 0) */
    if (firstNormalized != 0x63)
        goto lookupTriple;
    if (secondNormalized != 0x30)
        goto lookupTriple;
    if (thirdNormalized != 0x10)
        goto lookupTriple;
    plusOne = 1;
    /* falls to 0x18C2C119 */

lookupTriple:
    /* 0x18C2C119..0x18C2C141: tableIndex = byte[e+1] + 4 * (byte[e] + plusOne); offsetIndex = baseTerm + 6 * tableIndex;
     * eax = 3 * offsetIndex; *out = 8 * eax + 0x18CA08C8 (= 24 * offsetIndex + base); return eax (= 3 * offsetIndex) */
    tableIndex = (uint32_t)entry[1] + 4u * ((uint32_t)entry[0] + plusOne);
    offsetIndex = baseTerm + 6u * tableIndex;
    result = 3u * offsetIndex;
    *out = 8u * result + GFX_ADDR(S4R_vertexTemplates);
    return result;

selectedOrder:
    /* 0x18C2C142..0x18C2C1AB: the non-zero select byte: eax = 1, 3 or 5 */
    if (firstNormalized != 0x10)
        goto selFirstNot10;
    if (secondNormalized != 0x30)
        goto selFirst10SecondNot30;
    if (thirdNormalized != 0x63)
        goto selOtherOrder;
    selectBase = 1;
    goto selLookup;

selFirstNot10:
    /* 0x18C2C158..0x18C2C15B */
    if (firstNormalized != 0x30)
        goto selFirstNot30;
    /* 0x18C2C15D..0x18C2C167 */
    if (secondNormalized != 0x63)
        goto selFirst30SecondNot63;
    if (thirdNormalized != 0x10)
        goto selOtherOrder;
    selectBase = 3;
    goto selLookup;

selFirst30SecondNot63:
    /* 0x18C2C16E..0x18C2C178: firstNormalized == 0x30, secondNormalized == 0x10, thirdNormalized == 0x63: edi = 1, eax = 1 */
    if (secondNormalized != 0x10)
        goto selOtherOrder;
    if (thirdNormalized != 0x63)
        goto selOtherOrder;
    plusOne = 1;
    selectBase = plusOne;
    goto selLookup;

selFirst10SecondNot30:
    /* 0x18C2C181..0x18C2C18B: firstNormalized == 0x10, secondNormalized == 0x63, thirdNormalized == 0x30: edi = 1, eax = 3 */
    if (secondNormalized != 0x63)
        goto selOtherOrder;
    if (thirdNormalized != 0x30)
        goto selOtherOrder;
    plusOne = 1;
    selectBase = 3;
    goto selLookup;

selFirstNot30:
    /* 0x18C2C197..0x18C2C1A6: firstNormalized == 0x63, secondNormalized == 0x30, thirdNormalized == 0x10: edi = 1 (eax falls to 5) */
    if (firstNormalized != 0x63)
        goto selOtherOrder;
    if (secondNormalized != 0x30)
        goto selOtherOrder;
    if (thirdNormalized != 0x10)
        goto selOtherOrder;
    plusOne = 1;
    /* falls to 0x18C2C1AB */

selOtherOrder:
    /* 0x18C2C1AB: eax = 5 */
    selectBase = 5;

selLookup:
    /* 0x18C2C1B0..0x18C2C1C1: tableIndex = byte[e+1] + 4 * (byte[e] + plusOne); offsetIndex = selectBase + 6 * tableIndex */
    tableIndex = (uint32_t)entry[1] + 4u * ((uint32_t)entry[0] + plusOne);
    offsetIndex = selectBase + 6u * tableIndex;
    goto storeTableEntry;

uniformTile:
    /* 0x18C2C025..0x18C2C05D: textureKind = byte[0x18C33868]; the table entry is 0x18C76C18 + 160 * textureKind; selectLow = a5 & 0xFF.
     * eax = selectLow + 6 * (byte[e+1] + 4 * byte[e]) */
    textureKind = (uint32_t)TextureKindByte(0);
    entry = byteTable + 160u * textureKind;
    selectLow = selectByte & 0xFFu;
    tableIndex = (uint32_t)entry[1] + 4u * (uint32_t)entry[0];
    offsetIndex = selectLow + 6u * tableIndex;
    /* falls to 0x18C2C1C4 */

storeTableEntry:
    /* 0x18C2C1C4..0x18C2C1D8: *out = 24 * offsetIndex + 0x18CA08C8, eax = that value; ret */
    result = 24u * offsetIndex + GFX_ADDR(S4R_vertexTemplates);
    *out = result;
    return result;

storeNormalized:
    /* 0x18C2C1D9..0x18C2C1E3: *firstTile = firstNormalized (esi); *secondTile = secondNormalized (eax); *thirdTile = thirdNormalized (edx); return secondNormalized */
    *firstTile = firstNormalized;
    *secondTile = secondNormalized;
    *thirdTile = thirdNormalized;
    return (uint32_t)secondNormalized;
}

/* hook entry of 0x18C2BE80 */
uint32_t CC_CDECL S4R_TileTriple_Resolve(int32_t *firstTile, int32_t *secondTile, int32_t *thirdTile, uint8_t *distinctFlag,
                                         uint32_t selectByte, uint32_t *out)
{
    return TileTriple::Resolve(firstTile, secondTile, thirdTile, distinctFlag, selectByte, out);
}

} // namespace engine::gfxengine::landscape
