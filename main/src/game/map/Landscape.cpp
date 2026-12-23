/**
 * @file Landscape.cpp
 * @brief Landscape (Landscape.hpp): the ground update of one cell, 0x4019E0 (UpdateCellGround).
 * @details
 *   The graphics engine (IGfxEngine, the global at 0xA32A08) is called through the imports of GfxEngine.dll: CanChangeGround
 *   at 0x5C11F0 and UpdateWorldPosition at 0x5C1208, both stdcall members (the engine is the first stack argument).
 */

/*
 * Landscape.cpp - Landscape::UpdateCellGround, original 0x4019E0 (cdecl, one argument, ret 0). No EH frame.
 */
#include "s4.h"
#include "game/map/Landscape.hpp"
#include "engine/IGfxEngine.hpp"

namespace game::map {

namespace {

/* IGfxEngine::CanChangeGround (0x5C11F0, stdcall member: the engine, then column x, row y and the value z) */
bool CanChangeGroundAt(int32_t x, int32_t y, int32_t z)
{
    return ((bool(CC_STDCALL *)(engine::IGfxEngine *, int32_t, int32_t, int32_t))IAT_PTR(0x005C11F0))(engine::IGfxEngine::Current(), x, y, z);
}

/* IGfxEngine::UpdateWorldPosition (0x5C1208, stdcall member: the engine, then the cell index) */
void UpdateWorldPositionOf(int32_t cell)
{
    ((void(CC_STDCALL *)(engine::IGfxEngine *, int32_t))IAT_PTR(0x005C1208))(engine::IGfxEngine::Current(), cell);
}

} /* namespace */

/* 0x4019E0 (cdecl, one argument: the cell index; ret 0). The cell's kind byte (byte +1 of its 4-byte record) must have the high
   nibble 0x10, otherwise nothing happens. The step byte of the cell gets ((value >> 3) + 1) << 3 (8 bits) with its low three bits
   kept. Then:
     - when the byte masked with 0xF8 is 0x50, the byte becomes (byte & 0xF9) | 1; when CanChangeGround (column, row, 0x1C) is true, the cell's kind
       becomes 0x1C and UpdateWorldPosition runs with the cell;
     - then, when the byte masked with 0xF8 is 0x78, the masked byte is stored and the same with 0x1D.
   The column and the row come from the cell index and the map width (Size()). */
void Landscape::UpdateCellGround(int32_t cell)
{
    Landscape land = Get();
    if ((land.Bytes()[cell * 4 + 1] & 0xF0u) != 0x10u)
        return;

    uint8_t *const steps = land.StepFlags();
    const uint8_t step = steps[cell];
    /* the original's check against 0xF8 cannot be true: the value (step >> 3) is at most 31 */
    if ((step >> 3) >= 0xF8u)
        return;
    const uint8_t counted = static_cast<uint8_t>(static_cast<uint8_t>((step >> 3) + 1u) << 3);
    steps[cell] = static_cast<uint8_t>(counted | (step & 7u));

    const int32_t width = land.Size();
    const int32_t row = cell / width;
    const int32_t column = cell % width;

    if ((steps[cell] & 0xF8u) == 0x50u) {
        steps[cell] = static_cast<uint8_t>((steps[cell] & 0xF9u) | 1u);
        if (CanChangeGroundAt(column, row, 0x1C)) {
            land.Bytes()[cell * 4 + 1] = 0x1C;
            UpdateWorldPositionOf(cell);
        }
    }

    const uint8_t masked = static_cast<uint8_t>(steps[cell] & 0xF8u);
    if (masked != 0x78u)
        return;
    steps[cell] = masked;
    if (CanChangeGroundAt(column, row, 0x1D)) {
        land.Bytes()[cell * 4 + 1] = 0x1D;
        UpdateWorldPositionOf(cell);
    }
}

/* 0x401AD0 (cdecl, one argument: the cell index; ret 0; no ecx is read). The sibling of UpdateCellGround: the same kind byte test
   (high nibble 0x10, else nothing), but the step byte's high five bits go DOWN: ((step >> 3) + 0x1F) << 3 as bytes, with the low three
   bits kept; nothing happens when the high five bits are 0. Then, when the byte masked with 0xF8 is 0x50, the byte becomes
   (byte & 0xF9) | 1 and, when CanChangeGround (column, row, 0x1C) is true, the kind becomes 0x1C and UpdateWorldPosition runs. The
   byte is read again: when it masked with 0xF8 is 0x30, it becomes (byte & 0xFA) | 2 and, when CanChangeGround (column, row, 0x10)
   is true, the kind becomes 0x10 and UpdateWorldPosition runs. The column and the row come from the cell index and the width. */
void Landscape::UpdateCellGroundDown(int32_t cell)
{
    Landscape land = Get();
    if ((land.Bytes()[cell * 4 + 1] & 0xF0u) != 0x10u)
        return;

    uint8_t *const steps = land.StepFlags();
    const uint8_t step = steps[cell];
    if ((step >> 3) == 0)
        return;
    const uint8_t lowered = static_cast<uint8_t>(static_cast<uint8_t>((step >> 3) + 0x1Fu) << 3);
    steps[cell] = static_cast<uint8_t>(lowered | (step & 7u));

    const int32_t width = land.Size();
    const int32_t row = cell / width;
    const int32_t column = cell % width;

    if ((steps[cell] & 0xF8u) == 0x50u) {
        steps[cell] = static_cast<uint8_t>((steps[cell] & 0xF9u) | 1u);
        if (CanChangeGroundAt(column, row, 0x1C)) {
            land.Bytes()[cell * 4 + 1] = 0x1C;
            UpdateWorldPositionOf(cell);
        }
    }

    if ((steps[cell] & 0xF8u) == 0x30u) {
        steps[cell] = static_cast<uint8_t>((steps[cell] & 0xFAu) | 2u);
        if (CanChangeGroundAt(column, row, 0x10)) {
            land.Bytes()[cell * 4 + 1] = 0x10;
            UpdateWorldPositionOf(cell);
        }
    }
}

/* 0x437B10 (cdecl, one argument; ret 0): with w = Size() and h(k) the height byte of cell k, the three absolute differences
   a = |h(i-1) - h(i+1)|, b = |h(i-w) - h(i+w)| and c = |h(i-w-1) - h(i+w+1)| are computed (the original takes the signed
   value of each and its absolute value by the cdq and xor and sub sequence). The result is the largest of a, b and c: the
   original compares a with b, then the larger with c, and returns the larger value. */
int32_t Landscape::MaxSlopeAt(int32_t cell)
{
    Landscape land = Get();
    const MapCell *const cells = land.Cells();
    const int32_t w = land.Size();
    const auto height = [cells](int32_t k) { return static_cast<int32_t>(cells[k].height); };
    const auto gap = [&height](int32_t p, int32_t q) {
        const int32_t d = height(p) - height(q);
        return d < 0 ? -d : d;
    };
    const int32_t a = gap(cell - 1, cell + 1);
    const int32_t b = gap(cell - w, cell + w);
    const int32_t c = gap(cell - w - 1, cell + w + 1);
    const int32_t ab = (a < b) ? b : a;
    return (ab < c) ? c : ab;
}

} /* namespace game::map */

/* the hook entry of Landscape::UpdateCellGroundDown (0x401AD0, cdecl, one argument; ret 0) */
void CC_CDECL S4R_Landscape_UpdateCellGroundDown(int32_t cell)
{
    game::map::Landscape::UpdateCellGroundDown(cell);
    S4R_NO_TAIL_JUMP();
}

/* the hook entry of Landscape::MaxSlopeAt (0x437B10, cdecl, one argument; ret 0) */
int32_t CC_CDECL S4R_Landscape_MaxSlopeAt(int32_t cell)
{
    const int32_t result = game::map::Landscape::MaxSlopeAt(cell);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the hook entry of Landscape::UpdateCellGround (0x4019E0, cdecl, one argument; ret 0) */
void CC_CDECL S4R_Landscape_UpdateCellGround(int32_t cell)
{
    game::map::Landscape::UpdateCellGround(cell);
    S4R_NO_TAIL_JUMP();
}
