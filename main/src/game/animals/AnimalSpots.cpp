/**
 * @file AnimalSpots.cpp
 * @brief map tests of the animals (free functions)
 * @details
 *   0x416110 (`IsCell10`: the cell's terrain nibble is 0x10), 0x4160A0 (`HasNeighbourCell10`: the cell and one of its twelve neighbours; the neighbour indices are not range checked, kept as in the original), 0x40EA80 (`IsAnimalTypeId`: 0xB8..0xBC). Checked: 1228 neighbour tests in a Romans 1 run, identical traces.
 *
 *   `src/game/animals/AnimalSpots.cpp` (update)
 *   also 0x50E010 (`MatchesCell`, cdecl): the cell tests 1..16 of the placement (value thresholds at 0x805E38/48/70, flags, the object type 0xB8..0xBC in the 16x16 block of a cell). The cell records are 0x2A bytes at 0x7DB3A8. Checked: 5331 calls in a Romans 1 start (784 with test 12), identical trace. Also 0x4177B0 (`CellIsFree`: no flag bit 0, no object, the short at 0x681E08 zero) and 0x417760 (`CountCellGroups`, the shorts of three records at 0x9A4684; meaning not known). Checked: 33 and 2 calls in a Romans 1 run, identical trace.
 */

/*
 * AnimalSpots.cpp - the map tests of the animal manager (AnimalSpots.hpp): 0x416110, 0x4160A0 and 0x40EA80.
 * The map: the cells at 0x6829A0 (a pointer, four bytes per cell; the flag byte at +1), the width at 0x6829A8.
 */
#include "game/movement/WalkCellList.hpp"
#include "game/CellOffsetTable.hpp"
#include "game/movement/WalkTablesMemory.hpp"
#include "msvc6.h"
#include "game/map/MapSector.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/CellObjectRecord.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/animals/AnimalSpots.hpp"
#include "game/simulation/CObjectList.hpp"
#include "engine/CellKind.hpp"
#include "game/animals/CellValueThresholds.hpp"

using game::simulation::CObjectList;

namespace game {
namespace animals {

#define NEIGHBOUR_OFFSETS (::game::CellOffsetTable::Spiral() + 0x1C) /* twelve (dx, dy) pairs, four bytes each */

/* 0x416110 (stdcall, two arguments) */
bool IsCell10(int x, int y)
{
    return engine::IsInGroup(game::map::Landscape::Get().KindAt(game::map::Landscape::Get().Size() * y + x), engine::CellKind::Grass);
}

/* 0x4160A0 (stdcall, two arguments) */
bool HasNeighbourCell10(int x, int y)
{
    if (!IsCell10(x, y))
        return false;
    for (const int8_t *p = NEIGHBOUR_OFFSETS; p < NEIGHBOUR_OFFSETS + 12 * 4; p += 4) {
        int idx = (int)p[0] + x + ((int)p[1] + y) * game::map::Landscape::Get().Size();
        if (engine::IsInGroup(game::map::Landscape::Get().KindAt(idx), engine::CellKind::Grass))
            return true;
    }
    return false;
}

/* the cell array at 0x6829A0 (four bytes per cell: the terrain byte at +1, the flag byte at +2), its width at 0x6829A8
   and the cell count (the limit of the indices) at 0x6829AC */
static const uint8_t *CellBytes() { return game::map::Landscape::Get().Bytes(); }
static int CellWidth() { return game::map::Landscape::Get().Size(); }
static int CellLimit() { return game::movement::WalkTables::CellLimit(); }
static uint8_t TerrainNibble(int idx) { return (uint8_t)(CellBytes()[idx * 4 + 1] & 0xF0); }

/* 0x416310 (stdcall, two arguments: x, y; ret 8): the cell (x, y) is open (no terrain nibble, flag 0x20 clear) and one of
   its twelve neighbours (0x66E708) with an index below the limit is open too (the neighbour index is not checked
   against the width; the original's unsigned compare with 0x6829AC only) */
bool HasOpenNeighbour(int x, int y)
{
    int width = CellWidth();
    const uint8_t *bytes = CellBytes();
    int idx = y * width + x;
    if (TerrainNibble(idx) != 0 || (bytes[idx * 4 + 2] & 0x20) != 0)
        return false;
    for (const int8_t *p = NEIGHBOUR_OFFSETS; p < NEIGHBOUR_OFFSETS + 12 * 4; p += 4) {
        int n = (int)p[0] + x + ((int)p[1] + y) * width;
        if ((unsigned)n < (unsigned)CellLimit() && TerrainNibble(n) == 0 && (bytes[n * 4 + 2] & 0x20) == 0)
            return true;
    }
    return false;
}

/* 0x416190 (stdcall, two arguments: x, y; ret 8): the cell (x, y) is not flagged 4 (the byte array at 0x681CF0) and
   its terrain nibble is 0x10, 0x20 or 0x70; then a neighbour (0x66E708) inside the map (both coordinates below the
   width) with one of those terrain nibbles. Their meaning is not known. */
bool HasNeighbourInTerrainSet(int x, int y)
{
    int width = CellWidth();
    int idx = y * width + x;
    if (game::map::Landscape::Get().CellFlags()[idx] & 4)
        return false;
    uint8_t t = TerrainNibble(idx);
    if (t != 0x10 && t != 0x20 && t != 0x70)
        return false;
    for (const int8_t *p = NEIGHBOUR_OFFSETS; p < NEIGHBOUR_OFFSETS + 12 * 4; p += 4) {
        int nx = (int)p[0] + x;
        int ny = (int)p[1] + y;
        if ((unsigned)nx < (unsigned)width && (unsigned)ny < (unsigned)width) {
            uint8_t nt = TerrainNibble(ny * width + nx);
            if (nt == 0x10 || nt == 0x20 || nt == 0x70)
                return true;
        }
    }
    return false;
}

/* 0x40EA80 (stdcall, one argument) */
bool IsAnimalTypeId(int id)
{
    return id == 0xB8 || id == 0xB9 || id == 0xBA || id == 0xBB || id == 0xBC;
}


/* 0x50E010 (cdecl, three arguments): the cell (x, y) is of the kind test (1..16; 0 and the others are false).
   The cell records are 0x2A bytes each at 0x7DB3A8 (the value at +0x0E, the flags at +0x27, bytes at +0x20 and +0x21);
   tests 1..4 compare the value with three thresholds (0x805E38, 0x805E48, 0x805E70), 9 is a map object at 0x9A4698,
   12 looks at the 16x16 block of the cell for an animal object (type 0xB8..0xBC). Cells outside 0..63 are false. */


static uint16_t CellValue(int idx) { return game::map::MapSector::Table()[idx].value; }
static uint8_t CellFlags(int idx)  { return game::map::MapSector::Table()[idx].flags; }

bool MatchesCell(int test, int x, int y)
{
    if ((unsigned)x > 0x3F || (unsigned)y > 0x3F)
        return false;
    int idx = y * 0x40 + x;
    switch (test) {
    case 1:
        return CellValue(idx) < CellValueThresholds::ThreshB();
    case 2:
        return CellValue(idx) < CellValueThresholds::ThreshC() && CellValueThresholds::ThreshB() <= (int)CellValue(idx);
    case 3:
        return CellValue(idx) < CellValueThresholds::ThreshA() && CellValueThresholds::ThreshC() <= (int)CellValue(idx);
    case 4:
        return CellValueThresholds::ThreshA() <= (int)CellValue(idx);
    case 5:
        return (CellFlags(idx) & 0x40) != 0;
    case 6:
        return (CellFlags(idx) & 0x20) != 0;
    case 7:
        return (CellFlags(idx) & 0x02) != 0;
    case 8:
        return game::map::MapSector::Table()[idx].level > 100;
    case 9:
        return game::map::CellObjectRecord::At(static_cast<uint32_t>(idx)).firstObjectId != 0;
    case 0xC: {
        /* any cell of the 16x16 block of (x, y) with an animal object on it */
        for (int col = 0; col < 0x10; col++) {
            for (int row = 0; row < 0x10; row++) {
                int mapIdx = (row + y * 0x10) * game::map::Landscape::Get().Size() + col + x * 0x10;
                unsigned id = ::game::map::Landscape::Get().ObjectStore()[mapIdx];
                if (id != 0 && CObjectList::Instance()[id] != 0) {
                    uint16_t type = CObjectList::Instance()[id]->type;
                    if (IsAnimalTypeId(type))
                        return true;
                }
            }
        }
        return false;
    }
    case 0xD:
        return (CellFlags(idx) & 0x02) != 0 && game::map::MapSector::Table()[idx].weight[0] != 0;
    case 0xE:
        return (CellFlags(idx) & 0x04) != 0;
    case 0xF:
        return (CellFlags(idx) & 0x08) != 0;
    case 0x10:
        return (CellFlags(idx) & 0x10) != 0;
    default:
        return false;
    }
}



/* 0x4177B0 (stdcall, one argument: the cell index): the cell is free for an animal: flag bit 0 clear, no object
   on it (the id table at 0x6829A4) and the short at 0x681E08 is zero */
bool CellIsFree(int idx)
{
    return ((game::map::Landscape::Get().CellFlags())[idx] & 1) == 0 && ::game::map::Landscape::Get().ObjectStore()[idx] == 0 && ::game::map::Landscape::Get().CellWords()[idx] == 0;
}

/* 0x417760 (stdcall, two arguments): the cell (x, y) and the two cells after it (the records of 0x14 bytes at
   0x9A4684) count the non-zero shorts of their three entries: the entry one row up (-0x280 shorts), the cell
   itself and the entry one row down (+0x280 shorts). Their meaning is not known. */
int CountCellGroups(int x, int y)
{
    int count = 0;
    /* five entries per cell; 320 entries are one row of cells */
    const ::game::movement::WalkCellList *rec = ::game::movement::WalkTables::CellLists() + (y * 0x40 + x) * 5 - 3;
    for (int k = 0; k < 3; k++) {
        if (rec[-320].head != 0)
            count++;
        if (rec[0].head != 0)
            count++;
        if (rec[320].head != 0)
            count++;
        rec += 5;
    }
    return count;
}

}
}

/* the hook entries */
bool CC_STDCALL S4R_IsCell10(int x, int y) { return game::animals::IsCell10(x, y); }
bool CC_STDCALL S4R_HasNeighbourCell10(int x, int y) { return game::animals::HasNeighbourCell10(x, y); }
bool CC_STDCALL S4R_HasOpenNeighbour(int x, int y) { return game::animals::HasOpenNeighbour(x, y); }
bool CC_STDCALL S4R_HasNeighbourInTerrainSet(int x, int y) { return game::animals::HasNeighbourInTerrainSet(x, y); }
bool CC_STDCALL S4R_IsAnimalTypeId(int id) { return game::animals::IsAnimalTypeId(id); }
uint8_t CC_CDECL S4R_MatchesCell(int test, int x, int y) { return game::animals::MatchesCell(test, x, y) ? 1 : 0; }
bool CC_STDCALL S4R_CellIsFree(int idx) { return game::animals::CellIsFree(idx); }
int CC_STDCALL S4R_CountCellGroups(int x, int y) { return game::animals::CountCellGroups(x, y); }
