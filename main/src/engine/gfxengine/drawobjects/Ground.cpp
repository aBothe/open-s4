/*
 * Ground.cpp - two pieces of DrawObjects (0x18C11BB0):
 *   RowHead (0x18C11EA3..0x18C11F77): the origin of a row (its parity, screen x, the column range of the row).
 *   Ground  (0x18C11F78..0x18C12480): one cell - the range check, the marker draw (object draw slot 4) and the
 *           ground-type cases of the kind switch, each ending in the slot 6 draw.
 *
 * GUESS: the names (the listing is the truth). The callees 0x18C15C70 (thiscall, three stack arguments, ret 0xC),
 * 0x18C15CA0 (cdecl, one argument) are called at their original addresses; the CRT calls rand (0x18C31070) and
 * srand (0x18C31074) are msvcrt's (GfxImports).
 *
 * The listing pushes the arguments of the draws in reverse order: the last push is the first argument. Each draw
 * below is written with the arguments in the order the callee reads them.
 */
#include <stddef.h>
#include <stdint.h>
#include "engine/gfxengine/GfxImports.hpp"
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/EngineSettings.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "msvc6.h"
#include "engine/gfxengine/CellFlagTable.hpp"
#include "engine/gfxengine/EngineCallbacks.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxHardwareState.hpp"
#include "engine/gfxengine/GfxMapCell.hpp"
#include "engine/gfxengine/LandscapeColourRamps.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"
#include "engine/gfxengine/drawobjects/Math.hpp"
#include "engine/gfxengine/drawobjects/Pieces.hpp"

namespace engine::gfxengine::drawobjects {
namespace {

/* the object draw slots (GfxHardwareState::ObjectProcs()[n]) that the cell draws use */
constexpr int kMarkerSlot = 4;  /* 0x18C7674C: the marker of a cell (flags3 bit 0x80) */
constexpr int kGroundSlot = 6;  /* 0x18C76754: the ground draw of the kind cases */

/* GfxMapCell::flags3 bit 0x80: the cell has a marker, drawn above the ground (GUESS: the name) */
constexpr uint8_t kMarkerBit = 0x80;

/* the draws as the listing calls them: cdecl, the caller removes its arguments (four for slot 4, five for slot 6) */
typedef uint8_t(CC_CDECL *Draw4Fn)(uint32_t a1, int32_t x, int32_t y, uint32_t info);
typedef uint8_t(CC_CDECL *Draw5Fn)(uint32_t a1, int32_t x, int32_t y, uint32_t info, uint32_t a5);

template <typename Fn>
Fn ObjectProc(int slot)
{
    return (Fn)(uintptr_t)GfxHardwareState::ObjectProcs()[slot];
}

/* 0x18C15C70: thiscall on LandscapeColourRamps (ecx), three stack arguments, ret 0xC */
typedef uint32_t(CC_THISCALL *LookupFn)(void *self, uint32_t arg1, uint32_t arg2, uint32_t arg3);

/* 0x18C15CA0: cdecl, one argument (a cell pointer); the result is compared as a signed value */
typedef uint32_t(CC_CDECL *FlagOfCellFn)(const GfxMapCell *cell);

/* the globals this part reads that have no accessor yet (addresses of GfxEngine.dll) */
/* 0x18C39008: cells per row (the row stride of the cell array) */
int32_t Stride()
{
    return GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x18));
}

/* 0x18C3900C: the cell array, four bytes a cell */
GfxMapCell *Cells()
{
    return GAME_VAR(GfxMapCell *, (GFX_ADDR(S4R_viewState) + 0x1C));
}

/* 0x18CA07F8: the map size in cells; the rows and the columns of the loops stay below it */
int32_t MapBound()
{
    return GAME_VAR(int32_t, (GFX_ADDR(S4R_scrollState) + 0x14));
}

/* 0x18C40950: a pointer to the tick counter; the listing reads it as an int */
int32_t TickCounter()
{
    return *static_cast<int32_t *>(EngineSettings::TickCounterAddress());
}

/* 0x18C3A510: the row limit below which the flag of the row is zero */
int32_t RowFlagLimit()
{
    return landscape::ColumnCount();
}

/* 0x18CA11F4: the source of CellFlagTable::Flag() for a row (FoggingState::Unk18CA11F4 names the same dword) */
uint32_t FlagSource()
{
    return GAME_VAR(uint32_t, (GFX_ADDR(S4R_landscapeState) + 0x2C));
}

/* 0x18C66544 + index: a divisor byte (GUESS: the wave steps). The index may be negative (the original adds it as a
 * 32-bit value) */
uint32_t DivisorAt(int32_t index)
{
    return GAME_VAR(uint8_t, (GFX_ADDR(S4R_objectRecords) + 0x678) + static_cast<uint32_t>(index));
}

/* the CRT imports of GfxEngine.dll, called through the IAT: 0x18C31070 is rand, 0x18C31074 is srand (MSVCRT) */
/* 0x18C31070 = rand: cdecl without arguments */
int32_t CrtRand()
{
    return engine::gfxengine::GfxImports::rand();
}

/* 0x18C31074 = srand: cdecl, one argument (the cell index), no result. The listing does not remove this argument in
 * one place (kinds 1 and 2 to 4 path) and removes it with the 0x18C15CA0 call in the other; the net stack is the same */
void CrtSrand(int32_t cellIndex)
{
    engine::gfxengine::GfxImports::srand(cellIndex);
}

/* the cell index: stride * row + column (the listing's imul and add) */
int32_t CellIndexOf(int32_t stride, int32_t row, int32_t column)
{
    return static_cast<int32_t>(static_cast<uint32_t>(stride) * static_cast<uint32_t>(row) + static_cast<uint32_t>(column));
}

/* 0x18C15C70 for a cell's flags3 byte: the colour lookup with the flag of CellFlagTable (flag, low three bits, the
 * next three bits, in that order: the listing pushes them in the reverse order) */
uint32_t ColourLookup(uint8_t flags3)
{
    const uint32_t b = flags3;
    return ((LookupFn)(uintptr_t)0x18C15C70)(static_cast<void *>(LandscapeColourRamps::Instance()), CellFlagTable::Flag(),
                                             b & 7u, (b >> 3) & 7u);
}

/* 0x18C15CA0 for the cell at a pointer: the low byte of its table entry (the listing compares it as signed) */
int32_t FlagOfCell(const GfxMapCell *cell)
{
    return static_cast<int32_t>(((FlagOfCellFn)(uintptr_t)0x18C15CA0)(cell));
}

/* the marker of one cell: slot 4, when the cell has the marker bit and its table value is above 0x3B (and the hardware
 * flag does not hold a cell of kind 8 or less) */
void DrawMarker(Frame &f, const GfxMapCell *cell)
{
    const uint32_t flags3 = cell->flags3;
    f.m58 = cell->height;
    const int32_t lift = HeightOffset(cell->height); /* ebx: the screen offset of the height */

    /* index = ((flags3 >> 3) & 7) + 8 * ((flags3 & 7) + (flag << 7)), the entry at 0x18C793DC + 8 * index */
    const uint32_t index = ((flags3 >> 3) & 7u) + 8u * ((flags3 & 7u) + (CellFlagTable::Flag() << 7));
    const uint32_t value = CellFlagTable::EntryWord(8u * index) & 0xFFu;

    if (value <= 0x3Bu) {
        return;
    }
    if ((LandscapeHwByte() & 0x40) != 0 && cell->byte1 <= 8) {
        return;
    }
    const int32_t owner = EngineCallbacks::OwnerId()(f.cellIndex); /* fastcall, the cell index in ecx */
    ObjectProc<Draw4Fn>(kMarkerSlot)(value, f.screenX, f.screenY - lift, static_cast<uint32_t>(owner));
}

/* kind 1 (switch target 0x18C123F0) */
void KindOne(Frame &f, int32_t px, int32_t py)
{
    const int32_t cellX = f.cellX;
    const int32_t row = f.row;
    if ((cellX & 2) == 2 && (row & 3) == 3) {
        return;
    }

    const int32_t index = CellIndexOf(Stride(), row, cellX);
    f.m58 = index;
    CrtSrand(index);
    const int32_t phase5 = CrtRand() % 5;
    const uint32_t slot = static_cast<uint32_t>(phase5 + 4); /* esi: a table index in 0..8 */
    const uint32_t divisor = DivisorAt(static_cast<int32_t>(slot));
    const uint32_t sum = static_cast<uint32_t>(row) + static_cast<uint32_t>(TickCounter());
    f.m24 = static_cast<int32_t>(sum % divisor);

    const int32_t value = FlagOfCell(Cells() + f.m58);
    if (value <= 0x3A) {
        return;
    }
    if ((Cells() + f.m58)->flags2 & 0x20) {
        return;
    }
    ObjectProc<Draw5Fn>(kGroundSlot)(static_cast<uint32_t>(value), static_cast<uint32_t>(px), static_cast<uint32_t>(py),
                                     slot, static_cast<uint32_t>(f.m24));
}

/* kinds 2 to 4 (switch target 0x18C12303) */
void KindTwoToFour(Frame &f, int32_t px, int32_t py)
{
    const int32_t cellX = f.cellX;
    const int32_t row = f.row;
    if ((cellX & 2) != 2) {
        return;
    }
    if ((row & 2) != 2) {
        return;
    }

    const int32_t index = CellIndexOf(Stride(), row, cellX);
    f.m4C = index;
    CrtSrand(index);
    f.m44 = CrtRand() % 6;
    if (f.m44 <= 2) {
        f.m44 = 2; /* jg keeps a remainder above 2, otherwise the value is 2 */
    }
    const uint32_t divisor = DivisorAt(f.m44);
    const uint32_t sum = static_cast<uint32_t>(row) + static_cast<uint32_t>(TickCounter());
    f.m24 = static_cast<int32_t>(sum % divisor);

    const int32_t value = FlagOfCell(Cells() + index); /* esi */
    if (value <= 0x3A) {
        return;
    }
    if (Cells()[index].flags2 & 0x20) {
        return;
    }
    if (cellX > 3 && FlagOfCell(Cells() + index - 3) <= 0x3A) {
        return;
    }

    const int32_t vw2 = MapViewGeometry::ViewWidth() * 2;
    if (f.m44 == 3) {
        ObjectProc<Draw5Fn>(kGroundSlot)(static_cast<uint32_t>(value), static_cast<uint32_t>(px - vw2),
                                         static_cast<uint32_t>(py), 3u, static_cast<uint32_t>(f.m24));
    } else {
        ObjectProc<Draw5Fn>(kGroundSlot)(static_cast<uint32_t>(value), static_cast<uint32_t>(px), static_cast<uint32_t>(py),
                                         static_cast<uint32_t>(f.m44), static_cast<uint32_t>(f.m24));
    }
}

/* kinds 5 to 7 (switch target 0x18C1209D) */
void KindFiveToSeven(Frame &f, int32_t px, int32_t py)
{
    const int32_t cellX = f.cellX;
    const int32_t row = f.row;
    const int32_t stride = Stride();
    if ((cellX & 2) != 2) {
        return;
    }
    if ((row & 3) != 3) {
        return;
    }

    const int32_t index = CellIndexOf(stride, row, cellX);
    CrtSrand(index);
    const int32_t phase6 = CrtRand() % 6;
    f.m58 = phase6;
    const uint32_t divisor = DivisorAt(phase6);
    const uint32_t sum = static_cast<uint32_t>(row) + static_cast<uint32_t>(TickCounter());
    f.m24 = static_cast<int32_t>(sum % divisor);

    f.m4C = static_cast<int32_t>(ColourLookup(Cells()[index].flags3));
    if (f.m4C <= 0x3A) {
        return;
    }
    if (Cells()[index].flags2 & 0x20) {
        return;
    }

    if (phase6 == 0) {
        if (cellX > stride - 13) {
            return;
        }
        if (row > stride - 8) {
            return;
        }
        if (cellX > 6 && static_cast<int32_t>(ColourLookup(Cells()[index - 6].flags3)) <= 0x3A) {
            return;
        }
        if (cellX < stride - 8 && static_cast<int32_t>(ColourLookup(Cells()[index + 8].flags3)) <= 0x3A) {
            return;
        }
        if (row < stride - 2 && static_cast<int32_t>(ColourLookup(Cells()[index + 2 * stride].flags3)) <= 0x3A) {
            return;
        }
    } else {
        if (cellX > 4 && static_cast<int32_t>(ColourLookup(Cells()[index - 4].flags3)) <= 0x3A) {
            return;
        }
        if (cellX < stride - 3 && static_cast<int32_t>(ColourLookup(Cells()[index + 3].flags3)) <= 0x3A) {
            return;
        }
        if (row < stride - 1 && FlagOfCell(Cells() + index + stride) <= 0x3A) {
            return;
        }
    }

    const int32_t vw2 = MapViewGeometry::ViewWidth() * 2;
    ObjectProc<Draw5Fn>(kGroundSlot)(static_cast<uint32_t>(f.m4C), static_cast<uint32_t>(px - vw2), static_cast<uint32_t>(py),
                                     static_cast<uint32_t>(f.m58), static_cast<uint32_t>(f.m24));
}

} /* namespace */

Step Pieces::RowHead(Frame &f)
{
    /* the listing keeps the view width in esi; the callers leave it in f.viewWidth (Setup and the loop tails) */
    const uint32_t viewWidth = static_cast<uint32_t>(f.viewWidth);
    const int32_t scrollFracX = MapViewGeometry::ScrollFracX();
    const int32_t scrollX = MapViewGeometry::ScrollX();
    const int32_t leftBorder = MapViewGeometry::LeftGuiBorderWidth();
    const int32_t row = f.row;

    const int32_t viewWidthHigh = static_cast<int32_t>(viewWidth) >> 16;                       /* sar ecx,16 */
    const int32_t thirtyHigh = static_cast<int32_t>(static_cast<uint32_t>(viewWidth * 30u)) >> 16; /* 30 * esi >> 16 */
    const uint32_t origin = static_cast<uint32_t>(leftBorder) - static_cast<uint32_t>(thirtyHigh) -
                            static_cast<uint32_t>(scrollFracX) - static_cast<uint32_t>(viewWidthHigh);

    if (row & 1) {
        f.parity = 1;
        f.m68 = viewWidthHigh;
        f.screenX = static_cast<int32_t>(origin << 16);
    } else {
        f.parity = 0;
        f.m68 = viewWidthHigh;
        f.screenX = static_cast<int32_t>((origin << 16) + static_cast<uint32_t>(f.halfCellOffset));
    }

    /* the flag of CellFlagTable for this row: 0 below the row limit */
    CellFlagTable::Flag() = FlagSource();
    if (row < RowFlagLimit()) {
        CellFlagTable::Flag() = 0;
    }

    /* (row - sign) / 2 for the half cell: the listing adds one to a negative row before the arithmetic shift */
    const int32_t adjusted = row < 0 ? row + 1 : row;
    const int32_t half = adjusted >> 1;
    const int32_t rowOffset = static_cast<int32_t>(static_cast<uint32_t>(row) * static_cast<uint32_t>(f.stride)) + scrollX;
    f.rowCellIndex = rowOffset + half - 30;
    const int32_t columnBase = scrollX + half - 30;

    if (row < 0) {
        return Step::NextRow;
    }
    if (row >= MapBound()) {
        return Step::NextRow;
    }
    f.column = columnBase;
    f.m70 = scrollX + half + f.columnSpan + 9;
    if (f.column >= f.m70) {
        return Step::RowExtras;
    }
    return Step::Cells;
}

Step Pieces::Ground(Frame &f)
{
    /* 0x18C11F78: the column of the cell and its range */
    f.cellX = f.column + f.parity;
    if (f.cellX < 0 || f.cellX >= MapBound()) {
        return Step::NextCell;
    }
    /* 0x18C11F98: the cell index and the cell pointer (the frame copy of the cell array base) */
    f.cellIndex = f.rowCellIndex + f.parity;
    f.cell = f.cells + f.cellIndex;
    GfxMapCell *cell = f.cell;

    if (cell->flags3 & kMarkerBit) {
        DrawMarker(f, cell);
    }

    /* 0x18C12047: the kind decision. The cell must lie inside the bounds of the draw (the stride is the bound) */
    const int32_t stride = Stride();
    const int32_t cellX = f.cellX;
    const int32_t row = f.row;
    if (cellX < 4 || row < 2 || cellX > stride - 7 || row > stride - 9) {
        return Step::Objects;
    }

    const int32_t px = f.screenX - MapViewGeometry::ViewWidth();
    const int32_t py = f.screenY - MapViewGeometry::ViewHeight();

    /* switch 0x18C15B34 on kind - 1: 0 -> kind 1, 1..3 -> kinds 2 to 4, 4..6 -> kinds 5 to 7; the rest draws nothing */
    const uint32_t kind = static_cast<uint32_t>(cell->byte1) - 1u;
    if (kind > 6) {
        return Step::Objects;
    }
    if (kind == 0) {
        KindOne(f, px, py);
    } else if (kind <= 3) {
        KindTwoToFour(f, px, py);
    } else {
        KindFiveToSeven(f, px, py);
    }
    return Step::Objects;
}

} /* namespace engine::gfxengine::drawobjects */
