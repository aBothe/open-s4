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
#include "game/CellOffsetTable.hpp"
#include "s4.h"
#include "game/map/Landscape.hpp"
#include "game/simulation/CObjectList.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/CGameType.hpp"
#include "game/animals/AnimalKind.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/movement/WalkTables.hpp"

namespace game::map {

namespace {

/* IGfxEngine::CanChangeGround: the column x, row y and the value z */
bool CanChangeGroundAt(int32_t x, int32_t y, int32_t z)
{
    return engine::IGfxEngine::Current()->CanChangeGround(x, y, z);
}

/* IGfxEngine::UpdateWorldPosition of one cell index */
void UpdateWorldPositionOf(int32_t cell)
{
    engine::IGfxEngine::Current()->UpdateWorldPosition(cell);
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

namespace {

/* the object table 0x738A4C: one pointer per object id. The fields read here, all of the original's records: byte +0xA (the
   class), word +0xC (the kind), dword +0x14 (flags), byte +0x44 (a flag byte). */
constexpr uint32_t kObjClassOffset = 0xA;
constexpr uint32_t kObjKindOffset = 0xC;
constexpr uint32_t kObjFlagsOffset = 0x14;
constexpr uint32_t kObjByte44Offset = 0x44;

const uint8_t *ObjectRecord(uint32_t id)
{
    return static_cast<const uint8_t *>(static_cast<const void *>(game::simulation::CObjectList::Instance()[id]));
}

uint8_t ObjClass(const uint8_t *rec)
{
    return rec[kObjClassOffset];
}

uint16_t ObjKind(const uint8_t *rec)
{
    return *reinterpret_cast<const uint16_t *>(rec + kObjKindOffset);
}

uint32_t ObjFlags(const uint8_t *rec)
{
    return *reinterpret_cast<const uint32_t *>(rec + kObjFlagsOffset);
}

/* the seven neighbour offsets 0x66E6EC (signed dx at +4i, dy at +4i+1): true when none of their cells has a flag bit of 0x7F
   in CellFlags. The cell of an offset is (y + dy) * width + x + dx, without bounds checks, as in the original. */
bool NeighboursFree(int32_t x, int32_t y)
{
    const Landscape land = Landscape::Get();
    const int32_t w = land.Size();
    const uint8_t *const flags = land.CellFlags();
    for (uint32_t i = 0; i < 7; ++i) {
        const int8_t dx = ::game::CellOffsetTable::StepDx(i);
        const int8_t dy = ::game::CellOffsetTable::StepDy(i);
        const int32_t index = (y + dy) * w + x + dx;
        if ((flags[index] & 0x7F) != 0)
            return false;
    }
    return true;
}

/* the dword table at 0x5C5FA4 (eight entries): the value of the draw of DecoCellWithDraw when the low nibble of its flags is 0 */
constexpr uint32_t kDecoDrawValues[8] = {0, 0, 1, 1, 1, 1, 1, 2};

/* the shared body of 0x437C70 and 0x437D40: the cell word must be zero; one draw; TestKindCells (x, y, 1, 0, value); then the seven
   ring neighbours, each with a kind high nibble of 0x10 (or 0x40 when allowForty) and a kind other than 0x1D. */
int32_t DecoCellWithDrawAt(int32_t x, int32_t y, uint32_t flags, bool allowForty)
{
    const Landscape land = Landscape::Get();
    const int32_t cell = y * land.Size() + x;
    if (land.CellWords()[cell] != 0)
        return 0;
    const uint32_t seed = game::CGameType::Current()->random.Step();
    const uint32_t value = (flags & 0xFu) == 0 ? kDecoDrawValues[(seed >> 16) & 7u] : ((seed & 0x30000u) == 0 ? 1u : 0u);
    if (!game::simulation::CDecoObjects::Instance().TestKindCells(x, y, 1u, 0u, value))
        return 0;
    const int32_t *const ring = game::movement::WalkTables::RingOffsets();
    const uint8_t *const bytes = land.Bytes();
    for (int i = 0; i < 7; ++i) {
        const uint32_t kind = bytes[(cell + ring[i]) * 4 + 1];
        const uint32_t high = kind & 0xF0u;
        const bool classOk = high == 0x10u || (allowForty && high == 0x40u);
        if (!classOk || kind == 0x1Du)
            return 0;
    }
    return -1;
}

} /* namespace */

/* 0x437EE0 (cdecl, x and y; ret 0; the name is a guess): see Landscape.hpp */
int32_t Landscape::SteepFreeCell(int32_t x, int32_t y)
{
    const Landscape land = Get();
    const int32_t cell = y * land.Size() + x;
    if ((land.Bytes()[cell * 4 + 1] & 0xF0u) != 0x10u)
        return 0;
    if (MaxSlopeAt(cell) <= 7)
        return 0;
    if ((land.Bytes()[cell * 4 + 2] & 0x0Fu) < 8u)
        return 0;
    return NeighboursFree(x, y) ? -1 : 0;
}

/* 0x438040 (cdecl, x and y; ret 0; the name is a guess): see Landscape.hpp */
int32_t Landscape::FlatFreeCell(int32_t x, int32_t y)
{
    const Landscape land = Get();
    const int32_t cell = y * land.Size() + x;
    if ((land.Bytes()[cell * 4 + 1] & 0xF0u) != 0x10u)
        return 0;
    if (MaxSlopeAt(cell) > 7)
        return 0;
    if (land.Bytes()[cell * 4 + 1] == 0x40u)
        return 0;
    return NeighboursFree(x, y) ? -1 : 0;
}

/* 0x4381A0 (cdecl, x and y; ret 0; the name is a guess): see Landscape.hpp */
int32_t Landscape::FlatFreeCellNibble40(int32_t x, int32_t y)
{
    const Landscape land = Get();
    const int32_t cell = y * land.Size() + x;
    if ((land.Bytes()[cell * 4 + 1] & 0xF0u) != 0x40u)
        return 0;
    if (MaxSlopeAt(cell) > 7)
        return 0;
    if (land.Bytes()[cell * 4 + 1] == 0x1Du)
        return 0;
    return NeighboursFree(x, y) ? -1 : 0;
}

/* 0x438300 (cdecl, x and y; ret 0; the name is a guess): see Landscape.hpp */
int32_t Landscape::FlatFreeCellNot1D(int32_t x, int32_t y)
{
    const Landscape land = Get();
    const int32_t cell = y * land.Size() + x;
    if ((land.Bytes()[cell * 4 + 1] & 0xF0u) != 0x10u)
        return 0;
    if (MaxSlopeAt(cell) > 7)
        return 0;
    if (land.Bytes()[cell * 4 + 1] == 0x1Du)
        return 0;
    return NeighboursFree(x, y) ? -1 : 0;
}

/* 0x437C70 (cdecl, x, y and flags; ret 0; the name is a guess): see Landscape.hpp */
int32_t Landscape::DecoCellWithDraw(int32_t x, int32_t y, uint32_t flags)
{
    return DecoCellWithDrawAt(x, y, flags, false);
}

/* 0x437D40 (cdecl, x, y and flags; ret 0; the name is a guess): see Landscape.hpp */
int32_t Landscape::DecoCellWithDrawOr40(int32_t x, int32_t y, uint32_t flags)
{
    return DecoCellWithDrawAt(x, y, flags, true);
}

/* 0x4385C0 (cdecl, x and y; ret 0; the name is a guess): see Landscape.hpp */
int32_t Landscape::TakeLevelCell(int32_t x, int32_t y)
{
    const Landscape land = Get();
    const uint32_t limit = static_cast<uint32_t>(land.Size()) - 4u;
    if (!(static_cast<uint32_t>(x - 2) < limit) || !(static_cast<uint32_t>(y - 2) < limit))
        return 0;
    const int32_t base = y * land.Size() + x;
    const int32_t *const ring = game::movement::WalkTables::RingOffsets();
    uint8_t *const levels = land.LevelBytes();
    const uint8_t *const flags = land.CellFlags();
    const uint8_t *const bytes = land.Bytes();
    for (int k = 0; k < 19; ++k) {
        const int32_t cell = base + ring[k];
        const uint32_t level = levels[cell];
        if (level - 1u > 14u)
            continue;
        if ((flags[cell] & 0x04u) != 0)
            continue;
        const uint32_t high = bytes[cell * 4 + 1] & 0xF0u;
        if (high != 0u && high != 0x60u)
            continue;
        const uint32_t seed = game::CGameType::Current()->random.Step();
        if ((seed & 0xFFFF0000u) < 0x547A0000u)
            return -1;
        levels[cell] = static_cast<uint8_t>(level - 1u);
        return 1;
    }
    return 0;
}

/* 0x438460 (cdecl, x and y; ret 0; the name is a guess): see Landscape.hpp */
int32_t Landscape::DecoKindD4Cell(int32_t x, int32_t y)
{
    const Landscape land = Get();
    const int32_t cell = y * land.Size() + x;
    if ((land.CellFlags()[cell] & 4u) == 0)
        return 0;
    return game::simulation::CDecoObjects::Instance().TestKindCells(x, y, 0xD4u, 0u, 0u) ? -1 : 0;
}

/* 0x4384A0 (cdecl, x and y; ret 0; the name is a guess): see Landscape.hpp */
int32_t Landscape::DecoObjectD4To6At(int32_t x, int32_t y)
{
    const Landscape land = Get();
    const uint32_t id = land.ObjectStore()[y * land.Size() + x];
    if (id == 0)
        return 0;
    const uint8_t *const rec = ObjectRecord(id);
    if (ObjClass(rec) != 0x20u)
        return 0;
    const uint16_t kind = ObjKind(rec);
    if (kind != 0xD4u && kind != 0xD5u && kind != 0xD6u)
        return 0;
    if ((ObjFlags(rec) & 0x2000000u) == 0)
        return 0;
    if (rec[kObjByte44Offset] == 0)
        return 0;
    return static_cast<int32_t>(id);
}

/* 0x438500 (cdecl, x and y; ret 0; the name is a guess): see Landscape.hpp */
int32_t Landscape::DecoObjectD9At(int32_t x, int32_t y)
{
    const Landscape land = Get();
    const int32_t cell = y * land.Size() + x;
    const uint32_t id = land.ObjectStore()[cell];
    if (id == 0)
        return 0;
    if ((land.CellFlags()[cell] & 0x20u) != 0)
        return 0;
    const uint8_t *const rec = ObjectRecord(id);
    if (ObjClass(rec) != 0x20u)
        return 0;
    if (ObjKind(rec) != 0xD9u)
        return 0;
    if ((ObjFlags(rec) & 0x2000000u) == 0)
        return 0;
    return static_cast<int32_t>(id);
}

/* 0x438570 (cdecl, x and y; ret 0; the name is a guess): see Landscape.hpp */
int32_t Landscape::RandomDecoKindD9(int32_t x, int32_t y)
{
    const uint32_t seed = game::CGameType::Current()->NextRandom();
    const uint32_t value = (seed >> 16) % 3u;
    return game::simulation::CDecoObjects::Instance().TestKindCells(x, y, 0xD9u, 0u, value) ? -1 : 0;
}

/* 0x438690 (cdecl, x and y; ret 0; the name is a guess): see Landscape.hpp */
int32_t Landscape::HuntableObjectAt(int32_t x, int32_t y)
{
    const Landscape land = Get();
    const uint32_t id = land.CellWords()[y * land.Size() + x];
    if (id == 0)
        return 0;
    const uint8_t *const rec = ObjectRecord(id);
    if (ObjClass(rec) != 0x80u)
        return 0;
    if (game::animals::KindFlag(static_cast<int>(ObjKind(rec))) != 1)
        return 0;
    if ((ObjFlags(rec) & 0x3000000u) == 0)
        return 0;
    return static_cast<int32_t>(id);
}

/* 0x4386F0 (cdecl, x and y; ret 0; the name is a guess): see Landscape.hpp */
int32_t Landscape::KindNibble60(int32_t x, int32_t y)
{
    const Landscape land = Get();
    const uint8_t kind = land.Bytes()[(y * land.Size() + x) * 4 + 1];
    return (kind & 0xF0u) == 0x60u ? 1 : 0;
}

/* 0x438720 and 0x438750 (cdecl, x and y; ret 0; the name is a guess): see Landscape.hpp */
int32_t Landscape::LevelNibble10(int32_t x, int32_t y)
{
    const Landscape land = Get();
    return (land.LevelBytes()[y * land.Size() + x] & 0xF0u) == 0x10u ? -1 : 0;
}

/* 0x438780 (cdecl, x and y; ret 0; the name is a guess): see Landscape.hpp */
int32_t Landscape::LevelNibble20(int32_t x, int32_t y)
{
    const Landscape land = Get();
    return (land.LevelBytes()[y * land.Size() + x] & 0xF0u) == 0x20u ? -1 : 0;
}

/* 0x4387B0 (cdecl, x and y; ret 0; the name is a guess): see Landscape.hpp */
int32_t Landscape::LevelNibble40(int32_t x, int32_t y)
{
    const Landscape land = Get();
    return (land.LevelBytes()[y * land.Size() + x] & 0xF0u) == 0x40u ? -1 : 0;
}

/* 0x4387E0 (cdecl, x and y; ret 0; the name is a guess): see Landscape.hpp */
int32_t Landscape::LevelNibble50(int32_t x, int32_t y)
{
    const Landscape land = Get();
    return (land.LevelBytes()[y * land.Size() + x] & 0xF0u) == 0x50u ? -1 : 0;
}

/* 0x438810 (cdecl, x and y; ret 0; the name is a guess): see Landscape.hpp. The original tests the bit with and/neg/sbb. */
int32_t Landscape::CellFlag4Set(int32_t x, int32_t y)
{
    const Landscape land = Get();
    return (land.CellFlags()[y * land.Size() + x] & 0x04u) != 0 ? -1 : 0;
}

/* 0x438830 (cdecl, x and y; ret 0; the name is a guess): see Landscape.hpp. The inverse of CellFlag4Set. */
int32_t Landscape::CellFlag4Clear(int32_t x, int32_t y)
{
    const Landscape land = Get();
    return (land.CellFlags()[y * land.Size() + x] & 0x04u) == 0 ? -1 : 0;
}

/* 0x629228: the exe's function pointers are the rebuilt entries here */
const CellSearchKind Landscape::s_searchKinds[Landscape::kSearchKindCount] = {
    {nullptr, 0, 0, 0},
    {reinterpret_cast<const void *>(&::S4R_Landscape_TakeLevelCell), 0, 0, 0},
    {reinterpret_cast<const void *>(&::S4R_Landscape_FlatFreeCell), 1, 0, 0},
    {reinterpret_cast<const void *>(&::S4R_Landscape_GrowPlantD1D2), 1, 0, 0},
    {reinterpret_cast<const void *>(&::S4R_Landscape_FlatFreeCellNibble40), 1, 0, -1},
    {reinterpret_cast<const void *>(&::S4R_Landscape_GrowPlantD3), 1, 0, -1},
    {reinterpret_cast<const void *>(&::S4R_Landscape_DecoCellWithDraw), 1, -1, -1},
    {reinterpret_cast<const void *>(&::S4R_Landscape_DecoCellWithDrawOr40), 1, -1, -1},
    {reinterpret_cast<const void *>(&::S4R_Landscape_GrowTree), 1, 1, 1},
    {reinterpret_cast<const void *>(&::S4R_Landscape_SteepFreeCell), 1, -1, -1},
    {reinterpret_cast<const void *>(&::S4R_Landscape_GrowPlantA2), 1, 1, 1},
    {reinterpret_cast<const void *>(&::S4R_Landscape_RandomDecoKindD9), 1, 0, -1},
    {reinterpret_cast<const void *>(&::S4R_Landscape_DecoObjectD9At), 1, 0, 1},
    {reinterpret_cast<const void *>(&::S4R_Landscape_DecoKindD4Cell), 1, 0, -1},
    {reinterpret_cast<const void *>(&::S4R_Landscape_DecoObjectD4To6At), 1, 0, -1},
    {reinterpret_cast<const void *>(&::S4R_Landscape_GrowStone), 1, 2, 2},
    {reinterpret_cast<const void *>(&::S4R_Landscape_HuntableObjectAt), 1, 0, 0},
    {reinterpret_cast<const void *>(&::S4R_Landscape_KindNibble60), 1, 0, 0},
    {reinterpret_cast<const void *>(&::S4R_Landscape_LevelNibble10), 0, 0, 0},
    {reinterpret_cast<const void *>(&::S4R_Landscape_LevelNibble20), 0, 0, 0},
    {reinterpret_cast<const void *>(&::S4R_Landscape_LevelNibble10B), 0, 0, 0},
    {reinterpret_cast<const void *>(&::S4R_Landscape_LevelNibble50), 0, 0, 0},
    {reinterpret_cast<const void *>(&::S4R_Landscape_LevelNibble40), 0, 0, 0},
    {reinterpret_cast<const void *>(&::S4R_Landscape_CellFlag4Set), 0, 0, 0},
    {reinterpret_cast<const void *>(&::S4R_Landscape_CellFlag4Clear), 0, 0, 0},
    {reinterpret_cast<const void *>(&::S4R_Landscape_FlatFreeCellNot1D), 1, 0, -1},
    {reinterpret_cast<const void *>(&::S4R_Landscape_GrowPlantFF), 1, 0, -1},
};

/* 0x438860 (cdecl, one argument; ret 0): see Landscape.hpp. */
const CellSearchKind &Landscape::SearchKindOrNone(int32_t index)
{
    if (index <= 0 || index >= kSearchKindCount)
        return s_searchKinds[0];
    return s_searchKinds[index];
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

/* the hook entries of DecoCellWithDraw (0x437C70), DecoCellWithDrawOr40 (0x437D40) and TakeLevelCell (0x4385C0) */
int32_t CC_CDECL S4R_Landscape_DecoCellWithDraw(int32_t x, int32_t y, uint32_t flags)
{
    const int32_t result = game::map::Landscape::DecoCellWithDraw(x, y, flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_DecoCellWithDrawOr40(int32_t x, int32_t y, uint32_t flags)
{
    const int32_t result = game::map::Landscape::DecoCellWithDrawOr40(x, y, flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_TakeLevelCell(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::TakeLevelCell(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the hook entries of the functions after MaxSlopeAt (cdecl, two arguments x and y; ret 0) */
int32_t CC_CDECL S4R_Landscape_SteepFreeCell(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::SteepFreeCell(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_FlatFreeCell(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::FlatFreeCell(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_FlatFreeCellNibble40(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::FlatFreeCellNibble40(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_FlatFreeCellNot1D(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::FlatFreeCellNot1D(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_DecoKindD4Cell(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::DecoKindD4Cell(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_DecoObjectD4To6At(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::DecoObjectD4To6At(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_DecoObjectD9At(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::DecoObjectD9At(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_RandomDecoKindD9(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::RandomDecoKindD9(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_HuntableObjectAt(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::HuntableObjectAt(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_KindNibble60(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::KindNibble60(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_LevelNibble10(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::LevelNibble10(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x438750: the same body as 0x438720 */
int32_t CC_CDECL S4R_Landscape_LevelNibble10B(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::LevelNibble10(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_LevelNibble20(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::LevelNibble20(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_LevelNibble40(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::LevelNibble40(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_LevelNibble50(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::LevelNibble50(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_CellFlag4Set(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::CellFlag4Set(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_CellFlag4Clear(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::CellFlag4Clear(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

const game::map::CellSearchKind *CC_CDECL S4R_Landscape_SearchKindOrNone(int32_t index)
{
    const game::map::CellSearchKind *const result = &game::map::Landscape::SearchKindOrNone(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x523700: the hook thunk of Landscape::SectorAt (stdcall, two arguments; ret 8; eax result) */
uint32_t CC_STDCALL S4R_Landscape_SectorAt(uint32_t x, uint32_t y)
{
    const uint32_t result = game::map::Landscape::Get().SectorAt(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}
