/*
 * RebuiltGfxEngine_Coordinates.cpp - the map and screen coordinate exports of GfxEngine.dll (image base 0x18C00000).
 *
 *   GetClosestMapPoint(int x, int y)                                  0x18C05E30  stdcall member, ret 0xC, returns int
 *   GetClosestMapPoint(int x, int y, int &mapX, int &mapY)            0x18C05E60  stdcall member, ret 0x14, returns int
 *   GetClosestMapPointOutsideMap(int x, int y, int &mapX, int &mapY)  0x18C05E90  stdcall member, ret 0x14, returns int
 *   GetScreenOffsetsByMapIndices(int x, int y, int &offX, int &offY)  0x18C06910  static stdcall, ret 0x10, returns int
 *   GetScreenOffsetsByMapIndices(int index, int &offX, int &offY)     0x18C06980  static stdcall, ret 0xC, returns int
 *   ConvertRgbToHicol(int r, int g, int b)                            0x18C06B60  static stdcall, ret 0xC, returns uint16
 *   ConvertMapPositionToWorldScreenOffsets(int x, int y, float &, float &) 0x18C07A80  stdcall member, ret 0x14
 *   ConvertMapPositionToWorldScreenOffsets(int x, int y, int &, int &)     0x18C07B20  stdcall member, ret 0x14
 *   SetDarkLand(int x, int y, uint32_t flag)                          0x18C07BE0  stdcall member, ret 0x10
 *
 * The 'this' argument of the stdcall members is the first stack argument and is not used by any body.
 *
 * Original helpers that stay original (called at their addresses):
 *   0x18C05EC0  closest map point core: cdecl, 5 arguments (x, y, int *mapX, int *mapY, int outsideMap), returns int
 *   0x18C06760  screen offset of a map cell: cdecl, 4 arguments (x, y, int *offX, int *offY), writes both outputs
 *   0x18C02280  dark land cell: cdecl, 5 arguments (x, y, flag, int *outFlag, int *outRow), writes both outputs
 *
 * Floating point: the x87 chains of 0x18C07A80 and 0x18C06B60 are inline asm with the original's instructions (the same
 * operands, the same order, fistp for the conversions), so the control word of the process applies as in the original.
 * Where the original keeps an integer in a 16-bit register (the fistp low word), the port keeps the same low word.
 */
#include "s4.h"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"

namespace engine::gfxengine {

namespace {

/* globals (absolute addresses; the image base is fixed) */
inline int32_t &ColourClassGlobal() { return GAME_VAR(int32_t, 0x18C39024); }   /* 1 = 555 colours, else 565 (GetGfxMode) */
inline int32_t &CellScreenScale() { return GAME_VAR(int32_t, 0x18C40938); }    /* the scale of the integer map position */
inline int32_t &DeltaRowLow() { return GAME_VAR(int32_t, 0x18C39080); }        /* the lowest row of the delta draw */
inline int32_t &DeltaRowHigh() { return GAME_VAR(int32_t, 0x18C39084); }       /* the highest row of the delta draw */
inline uint8_t &DeltaRowsDirty() { return GAME_VAR(uint8_t, 0x18C3906C); }     /* set by the dark land change */
inline int32_t ScreenWidthLimit() { return GAME_VAR(int32_t, 0x18C38FD8); }    /* the render width (RenderConfig().width) */
inline int32_t ScreenHeightLimit() { return GAME_VAR(int32_t, 0x18C38FDC); }   /* the render height (RenderConfig().height) */

/* 0x18C05EC0: the closest map point core (cdecl, ret 0) */
typedef int32_t(CC_CDECL *ClosestMapPointCoreFn)(int32_t x, int32_t y, int32_t *mapX, int32_t *mapY, int32_t outsideMap);
inline int32_t ClosestMapPointCore(int32_t x, int32_t y, int32_t *mapX, int32_t *mapY, int32_t outsideMap)
{
    return ((ClosestMapPointCoreFn)0x18C05EC0)(x, y, mapX, mapY, outsideMap);
}

/* 0x18C06760: the screen offset of the cell (x, y) (cdecl, ret 0) */
typedef void(CC_CDECL *ScreenOffsetOfCellFn)(int32_t x, int32_t y, int32_t *offX, int32_t *offY);
inline void ScreenOffsetOfCell(int32_t x, int32_t y, int32_t *offX, int32_t *offY)
{
    ((ScreenOffsetOfCellFn)0x18C06760)(x, y, offX, offY);
}

/* 0x18C02280: a dark land cell change (cdecl, ret 0) */
typedef void(CC_CDECL *DarkLandCellFn)(int32_t x, int32_t y, uint32_t flag, int32_t *outFlag, int32_t *outRow);
inline void DarkLandCell(int32_t x, int32_t y, uint32_t flag, int32_t *outFlag, int32_t *outRow)
{
    ((DarkLandCellFn)0x18C02280)(x, y, flag, outFlag, outRow);
}

/* the result of GetScreenOffsetsByMapIndices for the offsets X, Y the helper wrote (0x18C06910 and 0x18C06980):
 * 1 when a value is negative or past the render size, 3 when both are inside it */
int32_t ScreenOffsetStatus(int32_t X, int32_t Y)
{
    if ((X | Y) < 0)
        return 1;
    if (X >= ScreenWidthLimit())
        return 1;
    if (Y >= ScreenHeightLimit())
        return 1;
    return 3;
}

/* the byte of the map cell (x, y) in the cell array (4 bytes per cell, the byte of its first field); the caller has
 * checked 0 <= x, y < the map size */
uint8_t MapCellByte(int32_t x, int32_t y)
{
    const int32_t width = LayerMapSize();
    const uint32_t index = static_cast<uint32_t>(width * y + x);
    const uint8_t *cells = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(LayerCells()));
    return cells[index * 4u];
}

/* one channel of ConvertRgbToHicol: fild v; fmul k; fistp qword; the low word of the result (mov ax, word ptr [esp]).
 * The fistp rounds with the control word of the process, as the original does. */
uint32_t ScaleChannelWord(int32_t v, float k)
{
    int64_t prod;
    __asm__ volatile("fildl  %[v]\n\t"
                     "fmuls  %[k]\n\t"
                     "fistpll %[prod]\n\t"
                     : [prod] "=m"(prod)
                     : [v] "m"(v), [k] "m"(k)
                     : "st", "memory");
    return static_cast<uint16_t>(static_cast<uint64_t>(prod));
}

} /* namespace */

/* 0x18C05E30 (stdcall member, ret 0xC): the closest map point of (x, y); the outputs of the core are not used */
int RebuiltGfxEngine::GetClosestMapPoint(int x, int y)
{
    int32_t mapX = 0;
    int32_t mapY = 0;
    return ClosestMapPointCore(x, y, &mapX, &mapY, 0);
}

/* 0x18C05E60 (stdcall member, ret 0x14): the closest map point of (x, y), written to mapX and mapY */
int RebuiltGfxEngine::GetClosestMapPoint(int x, int y, int &mapX, int &mapY)
{
    return ClosestMapPointCore(x, y, &mapX, &mapY, 0);
}

/* 0x18C05E90 (stdcall member, ret 0x14): the same as 0x18C05E60 with the core's flag 1 (outside the map allowed) */
int RebuiltGfxEngine::GetClosestMapPointOutsideMap(int x, int y, int &mapX, int &mapY)
{
    return ClosestMapPointCore(x, y, &mapX, &mapY, 1);
}

/* 0x18C06910 (static stdcall, ret 0x10): the screen offsets of the map position (x, y) into offX and offY. Returns 0 when
 * x or y is negative or not below the map size; otherwise the helper 0x18C06760 runs and the status of the offsets is
 * returned (1 or 3, see ScreenOffsetStatus). */
int RebuiltGfxEngine::GetScreenOffsetsByMapIndices(int x, int y, int &offX, int &offY)
{
    if ((x | y) < 0)
        return 0;
    const int32_t mapSize = LayerMapSize();
    if (x >= mapSize || y >= mapSize)
        return 0;
    ScreenOffsetOfCell(x, y, &offX, &offY);
    return ScreenOffsetStatus(offX, offY);
}

/* 0x18C06980 (static stdcall, ret 0xC): the same for a cell index: x = index % mapSize, y = index / mapSize. Returns 0 for
 * an index outside 0 .. mapSize * mapSize - 1. */
int RebuiltGfxEngine::GetScreenOffsetsByMapIndices(int index, int &offX, int &offY)
{
    const int32_t mapSize = LayerMapSize();
    if (index < 0 || index >= mapSize * mapSize)
        return 0;
    const int32_t x = index % mapSize;
    const int32_t y = index / mapSize;
    ScreenOffsetOfCell(x, y, &offX, &offY);
    return ScreenOffsetStatus(offX, offY);
}

/* 0x18C06B60 (static stdcall, ret 0xC): a colour as a 16-bit pixel. The channels are r * 31/255 (red), g * 31/255 or
 * g * 63/255 (green, 565 only: the colour class at 0x18C39024 is not 1) and b * 31/255, each cut by fistp to its low word.
 * 555: ((r << 5) + g) << 5 + b; 565: ((r << 6) + g) << 5 + b. The original leaves the upper bits of eax unset (they are
 * garbage in the original); the result is the low word, which is what the callers use. */
uint16_t RebuiltGfxEngine::ConvertRgbToHicol(int r, int g, int b)
{
    const float k5 = GAME_VAR(float, 0x18C331A4); /* 31/255 */
    const float k6 = GAME_VAR(float, 0x18C331A0); /* 63/255 */
    const uint32_t wr = ScaleChannelWord(r, k5);
    uint32_t value;
    if (ColourClassGlobal() == 1) {
        const uint32_t wg = ScaleChannelWord(g, k5);
        const uint32_t wb = ScaleChannelWord(b, k5);
        value = (((wr << 5) + wg) << 5) + wb;
    } else {
        const uint32_t wg = ScaleChannelWord(g, k6);
        const uint32_t wb = ScaleChannelWord(b, k5);
        value = (((wr << 6) + wg) << 5) + wb;
    }
    return static_cast<uint16_t>(value);
}

/* 0x18C07A80 (stdcall member, ret 0x14): the world screen offsets of the map position (x, y) as floats.
 * tmp = the cell's byte * 1.65 * 0.75 cut to an integer (0 outside the map or without cells);
 *   offsetX = (x - 0.5 * y) * 24.0;  offsetY = y * 12.0 - tmp.
 * The x87 instructions are those of the original (fild, fmul, fistp, fisub, fsubp st(1), fstp dword). */
void RebuiltGfxEngine::ConvertMapPositionToWorldScreenOffsets(int x, int y, float &offsetX, float &offsetY)
{
    int32_t tmp = 0;
    const int32_t mapSize = LayerMapSize();
    if (x >= 0 && y >= 0 && x < mapSize && y < mapSize && LayerCells() != 0) {
        tmp = MapCellByte(x, y);
        int64_t prod;
        __asm__ volatile("fildl  %[v]\n\t"
                         "fmuls  %[k1]\n\t"
                         "fmuls  %[k2]\n\t"
                         "fistpll %[prod]\n\t"
                         : [prod] "=m"(prod)
                         : [v] "m"(tmp), [k1] "m"(GAME_VAR(float, 0x18C333F0)), [k2] "m"(GAME_VAR(float, 0x18C33468))
                         : "st", "memory");
        tmp = static_cast<int32_t>(prod); /* mov edx,[esp+4]: the low dword */
    }
    const int32_t xv = x;
    const int32_t yv = y;
    float ox;
    float oy;
    __asm__ volatile("fildl  %[y]\n\t"
                     "fmuls  %[k12]\n\t"
                     "fisubl %[tmp]\n\t"
                     "fstps  %[oy]\n\t"
                     "fildl  %[x]\n\t"
                     "fildl  %[y]\n\t"
                     "fmuls  %[k05]\n\t"
                     ".byte 0xDE, 0xE9\n\t" /* fsubp st(1), st: st(1) = st(1) - st(0), pop (x - 0.5 * y) */
                     "fmuls  %[k24]\n\t"
                     "fstps  %[ox]\n\t"
                     : [ox] "=m"(ox), [oy] "=m"(oy)
                     : [x] "m"(xv), [y] "m"(yv), [tmp] "m"(tmp), [k12] "m"(GAME_VAR(float, 0x18C331B4)),
                       [k05] "m"(GAME_VAR(float, 0x18C331B8)), [k24] "m"(GAME_VAR(float, 0x18C33464))
                     : "st", "st(1)", "st(2)", "memory");
    offsetX = ox;
    offsetY = oy;
}

/* 0x18C07B20 (stdcall member, ret 0x14): the same position as integers, with the cell's term in integers:
 * term = ((cell byte * scale) * 3 * 64) >> 16 (0 outside the map or without cells; scale at 0x18C40938);
 *   offsetX = 24 * (x - y / 2)  (C division, truncating);  offsetY = 12 * y - term. */
void RebuiltGfxEngine::ConvertMapPositionToWorldScreenOffsets(int x, int y, int &offsetX, int &offsetY)
{
    int32_t term = 0;
    const int32_t mapSize = LayerMapSize();
    if (x >= 0 && y >= 0 && x < mapSize && y < mapSize && LayerCells() != 0) {
        const uint32_t v = MapCellByte(x, y);
        uint32_t t = v * static_cast<uint32_t>(CellScreenScale()); /* imul ecx,[0x18c40938] */
        t = (t * 3u) << 6;                                         /* lea edx,[ecx+ecx*2]; shl edx,6 */
        term = static_cast<int32_t>(t) >> 16;                      /* sar edx,16 */
    }
    const uint32_t uy = static_cast<uint32_t>(y);
    offsetY = static_cast<int32_t>(uy * 12u - static_cast<uint32_t>(term));
    offsetX = static_cast<int32_t>(static_cast<uint32_t>(24) * static_cast<uint32_t>(x - y / 2));
}

/* 0x18C07BE0 (stdcall member, ret 0x10): the dark land change of the cell (x, y). Nothing happens without a cell array.
 * Otherwise 0x18C02280 changes the cell and returns two values through its pointers (the flag and the row, which the
 * original keeps in the caller's argument slots); the delta row range [0x18C39080, 0x18C39084] takes the lowest flag
 * value and the highest row, and the redraw byte at 0x18C3906C is set. The third argument is the dword the original
 * passes on: the export's declared type is bool, the game passes 0 or 1. */
void RebuiltGfxEngine::SetDarkLand(int x, int y, uint32_t flag)
{
    if (LayerCells() == 0)
        return;
    int32_t outFlag = static_cast<int32_t>(flag);
    int32_t outRow = y;
    DarkLandCell(x, y, flag, &outFlag, &outRow);
    if (outFlag < DeltaRowLow())
        DeltaRowLow() = outFlag;
    if (outRow > DeltaRowHigh())
        DeltaRowHigh() = outRow;
    DeltaRowsDirty() = 1;
}

} /* namespace engine::gfxengine */
