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
 * The classes behind them: MapProjection (cell and screen positions; 0x18C06760, 0x18C05EC0), DarkLandMap (0x18C02280),
 * HicolColour, and the globals in MapViewGeometry and DeltaRows. The rebuilt helpers are called through their original
 * entry addresses (hooked), so that a hook left out runs the original.
 *
 * Floating point: the x87 chains of 0x18C07A80 and 0x18C06B60 are inline asm with the original's instructions (the same
 * operands, the same order, fistp for the conversions), so the control word of the process applies as in the original.
 * Where the original keeps an integer in a 16-bit register (the fistp low word), the port keeps the same low word.
 */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/DarkLandMap.hpp"
#include "engine/gfxengine/DeltaRows.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/HicolColour.hpp"
#include "engine/gfxengine/MapProjection.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"

namespace engine::gfxengine {

/* 0x18C05E30 (stdcall member, ret 0xC): the closest map point of (x, y); the outputs of the core are not used */
int RebuiltGfxEngine::GetClosestMapPoint(int x, int y)
{
    int32_t mapX = 0;
    int32_t mapY = 0;
    return MapProjection::ClosestMapPointAtEntry(x, y, &mapX, &mapY, 0);
}

/* 0x18C05E60 (stdcall member, ret 0x14): the closest map point of (x, y), written to mapX and mapY */
int RebuiltGfxEngine::GetClosestMapPoint(int x, int y, int &mapX, int &mapY)
{
    return MapProjection::ClosestMapPointAtEntry(x, y, &mapX, &mapY, 0);
}

/* 0x18C05E90 (stdcall member, ret 0x14): the same as 0x18C05E60 with the core's flag 1 (outside the map allowed) */
int RebuiltGfxEngine::GetClosestMapPointOutsideMap(int x, int y, int &mapX, int &mapY)
{
    return MapProjection::ClosestMapPointAtEntry(x, y, &mapX, &mapY, 1);
}

/* 0x18C06910 (static stdcall, ret 0x10): the screen offsets of the map position (x, y) into offX and offY. Returns 0 when
 * x or y is negative or not below the map size; otherwise the helper 0x18C06760 runs and the status of the offsets is
 * returned (1 or 3, see MapProjection::ScreenOffsetStatus). */
int RebuiltGfxEngine::GetScreenOffsetsByMapIndices(int x, int y, int &offX, int &offY)
{
    if ((x | y) < 0)
        return 0;
    const int32_t mapSize = LayerMapSize();
    if (x >= mapSize || y >= mapSize)
        return 0;
    MapProjection::ScreenOffsetOfCellAtEntry(x, y, &offX, &offY);
    return MapProjection::ScreenOffsetStatus(offX, offY);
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
    MapProjection::ScreenOffsetOfCellAtEntry(x, y, &offX, &offY);
    return MapProjection::ScreenOffsetStatus(offX, offY);
}

/* 0x18C06B60 (static stdcall, ret 0xC): a colour as a 16-bit pixel. The channels are r * 31/255 (red), g * 31/255 or
 * g * 63/255 (green, 565 only: the colour class at 0x18C39024 is not 1) and b * 31/255, each cut by fistp to its low word.
 * 555: ((r << 5) + g) << 5 + b; 565: ((r << 6) + g) << 5 + b. The original leaves the upper bits of eax unset (they are
 * garbage in the original); the result is the low word, which is what the callers use. */
uint16_t RebuiltGfxEngine::ConvertRgbToHicol(int r, int g, int b)
{
    return HicolColour::FromRgb(r, g, b);
}

/* 0x18C07A80 (stdcall member, ret 0x14): the world screen offsets of the map position (x, y) as floats.
 * cellHeightLift = the cell's byte * 1.65 * 0.75 cut to an integer (0 outside the map or without cells);
 *   offsetX = (x - 0.5 * y) * 24.0;  offsetY = y * 12.0 - cellHeightLift.
 * The x87 instructions are those of the original (fild, fmul, fistp, fisub, fsubp st(1), fstp dword). */
// Origin (inferred): compiler-generated from ordinary C++: frame-based x87 with stack temporaries (fild, fmul, fadd,
// fstp dword), globals read directly, no MMX, no pushal.
// Float to int: fistp under the process control word 0x0C7F that WinMain sets (24-bit precision, RC chop), so the
// conversion truncates. The DLL imports no _ftol (checked).
// Listing of 0x18C07A80 below. The int version at 0x18C07B20 has no x87 instruction.
// Original 0x18C07A80-0x18C07B12, 43 instructions:
//   18C07A80  sub esp, 8
//   18C07A83  mov ecx, dword ptr [esp + 0x10]
//   18C07A87  mov edx, dword ptr [esp + 0x14]
//   18C07A8B  mov eax, ecx
//   18C07A8D  push esi
//   18C07A8E  or eax, edx
//   18C07A90  mov dword ptr [esp + 4], 0
//   18C07A98  jl 0x18c07adb
//   18C07A9A  mov eax, dword ptr [0x18c39008]
//   18C07A9F  cmp ecx, eax
//   18C07AA1  jge 0x18c07adb
//   18C07AA3  cmp edx, eax
//   18C07AA5  jge 0x18c07adb
//   18C07AA7  mov esi, dword ptr [0x18c3900c]
//   18C07AAD  test esi, esi
//   18C07AAF  je 0x18c07adb
//   18C07AB1  imul eax, edx
//   18C07AB4  add eax, ecx
//   18C07AB6  xor ecx, ecx
//   18C07AB8  mov cl, byte ptr [esi + eax*4]
//   18C07ABB  mov dword ptr [esp + 4], ecx
//   18C07ABF  fild dword ptr [esp + 4]             ; x87: int to float
//   18C07AC3  fmul dword ptr [0x18c333f0]          ; x87: arithmetic
//   18C07AC9  fmul dword ptr [0x18c33468]          ; x87: arithmetic
//   18C07ACF  fistp qword ptr [esp + 4]            ; x87: float to int, rounded by the control word
//   18C07AD3  mov edx, dword ptr [esp + 4]
//   18C07AD7  mov dword ptr [esp + 4], edx
//   18C07ADB  fild dword ptr [esp + 0x18]          ; x87: int to float
//   18C07ADF  mov eax, dword ptr [esp + 0x20]
//   18C07AE3  mov ecx, dword ptr [esp + 0x1c]
//   18C07AE7  pop esi
//   18C07AE8  fld st(0)                            ; x87: float move
//   18C07AEA  fmul dword ptr [0x18c331b4]          ; x87: arithmetic
//   18C07AF0  fisub dword ptr [esp]                ; x87: arithmetic
//   18C07AF4  fstp dword ptr [eax]                 ; x87: float move
//   18C07AF6  fild dword ptr [esp + 0x10]          ; x87: int to float
//   18C07AFA  fxch st(1)                           ; x87: float move
//   18C07AFC  fmul dword ptr [0x18c331b8]          ; x87: arithmetic
//   18C07B02  fsubp st(1)                          ; x87: arithmetic
//   18C07B04  fmul dword ptr [0x18c33464]          ; x87: arithmetic
//   18C07B0A  fstp dword ptr [ecx]                 ; x87: float move
//   18C07B0C  add esp, 8
//   18C07B0F  ret 0x14
void RebuiltGfxEngine::ConvertMapPositionToWorldScreenOffsets(int x, int y, float &offsetX, float &offsetY)
{
    int32_t cellHeightLift = 0;
    const int32_t mapSize = LayerMapSize();
    if (x >= 0 && y >= 0 && x < mapSize && y < mapSize && LayerCells() != 0) {
        cellHeightLift = MapProjection::CellHeight(x, y);
        int64_t prod;
        __asm__ volatile("fildl  %[v]\n\t"
                         "fmuls  %[k1]\n\t"
                         "fmuls  %[k2]\n\t"
                         "fistpll %[prod]\n\t"
                         : [prod] "=m"(prod)
                         : [v] "m"(cellHeightLift), [k1] "m"(MapViewGeometry::ScreenScaleFactor()), [k2] "m"(ConstantC1())
                         : "st", "memory");
        cellHeightLift = static_cast<int32_t>(prod); /* mov edx,[esp+4]: the low dword */
    }
    const int32_t xv = x;
    const int32_t yv = y;
    float ox;
    float oy;
    __asm__ volatile("fildl  %[y]\n\t"
                     "fmuls  %[k12]\n\t"
                     "fisubl %[cellHeightLift]\n\t"
                     "fstps  %[oy]\n\t"
                     "fildl  %[x]\n\t"
                     "fildl  %[y]\n\t"
                     "fmuls  %[k05]\n\t"
                     ".byte 0xDE, 0xE9\n\t" /* fsubp st(1), st: st(1) = st(1) - st(0), pop (x - 0.5 * y) */
                     "fmuls  %[k24]\n\t"
                     "fstps  %[ox]\n\t"
                     : [ox] "=m"(ox), [oy] "=m"(oy)
                     : [x] "m"(xv), [y] "m"(yv), [cellHeightLift] "m"(cellHeightLift), [k12] "m"(ScreenRowFactor()),
                       [k05] "m"(HalfConstant()), [k24] "m"(ScreenColumnFactor())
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
        const uint32_t v = MapProjection::CellHeight(x, y);
        uint32_t t = v * static_cast<uint32_t>(MapViewGeometry::CellScreenScale()); /* imul ecx,[0x18c40938] */
        t = (t * 3u) << 6;                                         /* lea edx,[ecx+ecx*2]; shl edx,6 */
        term = static_cast<int32_t>(t) >> 16;                      /* sar edx,16 */
    }
    const uint32_t uy = static_cast<uint32_t>(y);
    offsetY = static_cast<int32_t>(uy * 12u - static_cast<uint32_t>(term));
    offsetX = static_cast<int32_t>(static_cast<uint32_t>(24) * static_cast<uint32_t>(x - y / 2));
}

/* 0x18C07BE0 (stdcall member, ret 0x10): the dark land change of the cell (x, y). Nothing happens without a cell array.
 * Otherwise 0x18C02280 changes the cell and returns the changed row range through its pointers (the original keeps both
 * in the caller's argument slots); the delta row range takes it and the redraw byte is set. The third argument is the
 * dword the original passes on: the export's declared type is bool, the game passes 0 or 1. */
void RebuiltGfxEngine::SetDarkLand(int x, int y, uint32_t flag)
{
    if (LayerCells() == 0)
        return;
    int32_t minRow = static_cast<int32_t>(flag);
    int32_t maxRow = y;
    DarkLandMap::SetCellAtEntry(x, y, flag, &minRow, &maxRow);
    if (minRow < DeltaRows::Min())
        DeltaRows::Min() = minRow;
    if (maxRow > DeltaRows::Max())
        DeltaRows::Max() = maxRow;
    DeltaRows::Changed() = 1;
}

} /* namespace engine::gfxengine */
