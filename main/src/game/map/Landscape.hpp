/* game/map/Landscape.hpp - the map's per-cell tables: the cell array (MapCell.hpp) and the word tables beside it, read through
   their pointer globals each time (the original's pointers can be replaced when a map is loaded). */
#ifndef S4R_GAME_LANDSCAPE_HPP
#define S4R_GAME_LANDSCAPE_HPP

#include "game/map/LandscapeState.hpp"
#include "game/map/CTilingState.hpp"
#include "game/map/TileRecord.hpp"
#include "msvc6.h"
#include "game/map/MapCell.hpp"
#include "game/map/MapPosition.hpp"
#include "game/map/CellIndex.hpp"
#include "game/map/CellSearchKind.hpp"

namespace game::map {

/* The landscape: the cell array at the pointer 0x6829A0. One static instance (Landscape::Get()); it holds no state of its own,
   because the array pointer is read from its global on every call (the original replaces the pointer when a map loads).
   Every access to the array goes through here, so the address is named in one place. The byte and dword views are the same
   memory as the records. */
class Landscape {
public:
    /* the landscape: a view with no data members, so Get() is free; each accessor reads the globals when it is called */
    static Landscape Get()
    {
        return Landscape();
    }

    /* the map size in cells, the global at 0x6829A8: the map is square, so this is both the width (the row stride) and the
       height. Read and written on every call (the release zeroes it). */
    static int32_t &SizeGlobal()
    {
        return ::game::map::LandscapeState::Instance().mapSize;
    }

    int Size() const
    {
        return SizeGlobal();
    }

    /* the array of records */
    MapCell *&Cells() const
    {
        return ::game::map::LandscapeState::Instance().cells;
    }

    /* the flag byte of a terrain kind: the table at 0x681CF8 (one byte per kind, read by the tiling, the dark tribe and the building site) */
    static uint8_t KindFlags(uint32_t kind)
    {
        return ::game::map::LandscapeState::Instance().kindFlags[kind];
    }

    /* 0x4A5080 (cdecl, two stack arguments: the terrain kind and the transition 0 to 5; plain ret; static): the place of the
       kind in the four steps of a terrain transition (0 to 3), or kNoTransitionStep when the kind is not one of them.
       Transition 4 answers 0 for every kind, a transition above 5 answers kNoTransitionStep. The caller is SpreadTransition
       (0x4A4EF0); the name is a guess. (Landscape_Transition.cpp) */
    static int32_t TransitionStep(uint32_t kind, uint32_t transition);
    static constexpr int32_t kNoTransitionStep = 4;

    /* 0x4A4EF0 (cdecl, four stack arguments: x, y, level, transition; ret 0; eax result; recursive; the name is a guess): at level
       3, the offsets of the scan table (0x66E6EC, up to the word at 0x66E5CA inclusive) are walked; a free in-map neighbour whose
       TransitionStep is 4 stops the scan at the next in-map neighbour. For level 1 to 3 without that, the centre cell's step is
       the result when it is at least level; else transition 4 calls the goal finder (slot 4, x, y, 1), the others set the cell
       kind and tile, remove the deco object and update the world position. Then the six neighbours (0x5F7F68) recurse with
       level - 1; the result is the last recursive call's. (Landscape_Transition.cpp) */
    static int32_t SpreadTransition(int32_t x, int32_t y, int32_t level, int32_t transition);

    /* the terrain kind of a cell */
    engine::CellKind KindAt(uint32_t cell) const
    {
        return Cells()[cell].kind;
    }

    /* the same array as bytes (record * 4 + byte) and as dwords (one per cell) */
    uint8_t *Bytes() const
    {
        return reinterpret_cast<uint8_t *>(Cells());
    }

    uint32_t *Dwords() const
    {
        return reinterpret_cast<uint32_t *>(Cells());
    }

    /* the record of a cell */
    MapCell &At(map::CellIndex cell) const
    {
        return Cells()[static_cast<uint32_t>(cell)];
    }

    /* the object store: a pointer at 0x6829A4 to one word per cell, the id of the object on the cell (the index of the object
       table). Used by the minimap callback and by the cell queries (MapCells.cpp, CDecoObject). */
    uint16_t *&ObjectStore() const
    {
        return ::game::map::LandscapeState::Instance().cellWords;
    }

    /* the cell words: a pointer at 0x681E08 to one word per cell. Read as the object id of a cell by the render and the
       object code, and as a cost or flag word by the walkers and the pathfinder (the same table has both uses). */
    uint16_t *&CellWords() const
    {
        return ::game::map::LandscapeState::Instance().passWords;
    }

    /* a word per cell at the pointer 0x68299C: the catapult path classes pass a cell whose word minus one is below 0xBFFF, and
       CHJBRole::FindKeyCell prefers a cell with a nonzero word. The name is a guess. */
    uint16_t *&PassWords() const
    {
        return ::game::map::LandscapeState::Instance().objectStore;
    }

    /* the cell flags: a pointer at 0x681CF0 to one byte per cell (the cell index is y * Size() + x; bit 0 blocked, bit 2 and
       bit 4 are used by the AI and the animals; the readers name the bits) */
    uint8_t *&CellFlags() const
    {
        return ::game::map::LandscapeState::Instance().cellFlags;
    }

    /* the tile of a cell: a pointer at 0x681DFC to one word per cell, the index of the cell's TileRecord */
    uint16_t *&TileIds() const
    {
        return ::game::map::LandscapeState::Instance().tileIds;
    }

    /* the level byte of a cell: a pointer at 0x681E0C to one byte per cell (low nibble: the level; high nibble set: fixed) */
    uint8_t *&LevelBytes() const
    {
        return ::game::map::LandscapeState::Instance().levelBytes;
    }

    /* a second flag byte per cell: a pointer at 0x681E04 (the path search and the settlers' steps read it; 0x7 marks a
       cell that holds a pile). The name is a guess: the bits are not all known. */
    uint8_t *&StepFlags() const
    {
        return ::game::map::LandscapeState::Instance().stepFlags;
    }

    /* the ship word of a cell: a pointer (0xA094C8 in the original) to one word per cell (bits 8 to 15 mark coast and ship state, the low
       byte is the step cost). A reference, because CShipRegistry sets and clears the pointer. */
    uint16_t *&ShipWords() const
    {
        static uint16_t *words{};
        return words;
    }

    /* the territory of a cell: a pointer at 0x9A4124 to one word per cell, an index into the territory records */
    uint16_t *TerritoryIndex() const
    {
        return ::game::map::CTilingState::Instance().tileIdGrids[0];
    }

    /* the player slot that owns a cell's territory, from the cell's TileRecord */
    unsigned OwnerSlot(unsigned cell) const
    {
        return ::game::map::TileRecord::At(TerritoryIndex()[cell]).OwningPlayer();
    }

    /* 0x523700 (stdcall, two arguments x, y; ret 8; eax result): the sector of the cell's tile, the low word of the tile's
       sector dword (+4 of its record). The cell is y * Size() + x; the name is a guess from the callers (AIMapCells, CAIDarkTribe). */
    uint32_t SectorAt(uint32_t x, uint32_t y) const
    {
        const uint32_t cell = static_cast<uint32_t>(Size()) * y + x;
        return ::game::map::TileRecord::At(TerritoryIndex()[cell]).Sector();
    }

    /* the index of the cell at a position: y * the map width + x (the position is in whole cells). This is what the walker and the
       role code compute as y * width + x. */
    map::CellIndex Index(map::MapPosition p) const
    {
        return map::GridIndex(static_cast<uint32_t>(p.X()), static_cast<uint32_t>(p.Y()), static_cast<uint32_t>(Size()));
    }

    /* 0x4019E0 (cdecl, one argument: the cell index; ret 0): the ground of a cell changes over time. The cell's kind byte (byte +1
       of its record) must have the high nibble 0x10. The step byte of the cell (StepFlags) counts up in its high five bits; at
       0x50 under the mask 0xF8 it becomes (byte & 0xF9) | 1 and, when the graphics engine's CanChangeGround (column, row, 0x1C) allows it, the kind becomes 0x1C
       and UpdateWorldPosition runs. Then, when the step byte masked with 0xF8 is 0x78, the same with 0x1D. The name is a guess.
       The file is Landscape.cpp. */
    static void UpdateCellGround(int32_t cell);

    /* 0x401AD0 (cdecl, one argument: the cell index; ret 0): the sibling of UpdateCellGround. The step byte's high five bits count
       down (wrapping), and the kinds 0x1C (for the masked byte 0x50) and 0x10 (for 0x30) are set when CanChangeGround allows it.
       The name is a guess. The file is Landscape.cpp. */
    static void UpdateCellGroundDown(int32_t cell);

    /* 0x401BD0 (cdecl, two stack arguments: the cell index, then the terrain kind; ret 0; eax is left as the cell index, see
       S4R_Landscape_SetCellKind). Sets the kind byte (byte +1 of the record) to the kind's low byte. Bit 0 of the cell flag byte
       (CellFlags) follows bit 0x10 of KindFlags(kind). The step byte (StepFlags) becomes (v & 0xFB) | 3 when bit 0x04 of KindFlags
       is set, else (v & 0xFA) | 2; for the kinds 0x1C and 0x1D its bits 0x07 are then cleared. The name is a guess. The file is
       Landscape_SetCellKind.cpp. */
    static void SetCellKind(uint32_t cell, uint32_t kind);

    /* 0x437B10 (cdecl, one argument: the cell index; ret 0; ecx is not used): the largest of three height differences around the
       cell, each the absolute difference of the heights (MapCell::height) of two cells: the west and east neighbours, the cells one
       row above and below (Size() is the row stride), and the diagonal pair one step beyond those. The result is an int. */
    static int32_t MaxSlopeAt(int32_t cell);

    /* 0x437EE0 (cdecl, two arguments x, y; ret 0). The name is a guess. -1 when the cell's kind high nibble is 0x10, its slope
       (MaxSlopeAt) is above 7, the low nibble of byte +2 of its record is at least 8, and none of the seven neighbour offsets
       (0x66E6EC, dx and dy as signed bytes) has a flag bit of 0x7F in CellFlags; otherwise 0. */
    static int32_t SteepFreeCell(int32_t x, int32_t y);

    /* 0x438040 (cdecl, two arguments x, y; ret 0). The name is a guess. -1 when the kind high nibble is 0x10, the slope is 7 or
       less, the kind byte is not 0x40, and the seven neighbours are free (as SteepFreeCell); otherwise 0. */
    static int32_t FlatFreeCell(int32_t x, int32_t y);

    /* 0x4381A0 (cdecl, two arguments x, y; ret 0). The name is a guess. -1 when the kind high nibble is 0x40, the slope is 7 or
       less, the kind byte is not 0x1D, and the seven neighbours are free; otherwise 0. */
    static int32_t FlatFreeCellNibble40(int32_t x, int32_t y);

    /* 0x438300 (cdecl, two arguments x, y; ret 0). The name is a guess. -1 when the kind high nibble is 0x10, the slope is 7 or
       less, the kind byte is not 0x1D, and the seven neighbours are free; otherwise 0. */
    static int32_t FlatFreeCellNot1D(int32_t x, int32_t y);

    /* 0x438460 (cdecl, two arguments x, y; ret 0). The name is a guess. 0 when CellFlags has no bit 4 at the cell; otherwise -1 when
       CDecoObjects::TestKindCells (x, y, kind 0xD4, 0, 0) is true, else 0. */
    static int32_t DecoKindD4Cell(int32_t x, int32_t y);

    /* 0x416280 (stdcall, two arguments x, y; ret 8; bool in al). The name is a guess. True when the cell (x, y) is free (its kind
       nibble of the second byte is 0 or 0x30 and bit 0x20 of the third byte is clear) and one of the twelve offsets of 0x66E708
       (dx, dy as signed bytes) reaches a cell that is free the same way. The cell index is y * width + x, the neighbour's is
       x + dx + (y + dy) * width, and it counts only below the count at 0x6829AC (no check of x against the width: bug of the original kept). */
    static bool FreeCellWithFreeNeighbour(int32_t x, int32_t y);

    /* 0x4384A0 (cdecl, two arguments x, y; ret 0). The name is a guess. The object id of the cell (ObjectStore) when that object's
       byte +0xA is 0x20, its word +0xC is 0xD4, 0xD5 or 0xD6, its dword +0x14 has 0x2000000 and its byte +0x44 is set; otherwise 0. */
    static int32_t DecoObjectD4To6At(int32_t x, int32_t y);

    /* 0x438500 (cdecl, two arguments x, y; ret 0). The name is a guess. The object id of the cell (ObjectStore) when CellFlags has no
       bit 0x20 there, the object's byte +0xA is 0x20, its word +0xC is 0xD9 and its dword +0x14 has 0x2000000; otherwise 0. */
    static int32_t DecoObjectD9At(int32_t x, int32_t y);

    /* 0x438570 (cdecl, two arguments x, y; ret 0). The name is a guess. One step of the random generator (CGameType::NextRandom); its
       upper word modulo 3 is the last argument of TestKindCells (x, y, kind 0xD9, 0, that value). -1 when that is true, else 0. */
    static int32_t RandomDecoKindD9(int32_t x, int32_t y);

    /* 0x438690 (cdecl, two arguments x, y; ret 0). The name is a guess. The object id of the cell (CellWords) when that object's byte
       +0xA is 0x80, its word +0xC passes animals::KindFlag (equal to 1) and its dword +0x14 has 0x3000000; otherwise 0. */
    static int32_t HuntableObjectAt(int32_t x, int32_t y);

    /* 0x4386F0 (cdecl, two arguments x, y; ret 0). The name is a guess. 1 when the cell's kind high nibble is 0x60, else 0. */
    static int32_t KindNibble60(int32_t x, int32_t y);

    /* 0x438720 and 0x438750 (cdecl, two arguments x, y; ret 0; the same body at two addresses). The name is a guess. -1 when the
       level byte (LevelBytes) of the cell has the high nibble 0x10, else 0. */
    static int32_t LevelNibble10(int32_t x, int32_t y);

    /* 0x438780 (cdecl, two arguments x, y; ret 0). The name is a guess. -1 when the level byte's high nibble is 0x20, else 0. */
    static int32_t LevelNibble20(int32_t x, int32_t y);

    /* 0x4387B0 (cdecl, two arguments x, y; ret 0). The name is a guess. -1 when the level byte's high nibble is 0x40, else 0. */
    static int32_t LevelNibble40(int32_t x, int32_t y);

    /* 0x4387E0 (cdecl, two arguments x, y; ret 0). The name is a guess. -1 when the level byte's high nibble is 0x50, else 0. */
    static int32_t LevelNibble50(int32_t x, int32_t y);

    /* 0x438810 (cdecl, two arguments x, y; ret 0). The name is a guess. -1 when the cell flags (CellFlags) have the bit 0x04, else 0. */
    static int32_t CellFlag4Set(int32_t x, int32_t y);

    /* 0x438830 (cdecl, two arguments x, y; ret 0). The name is a guess. -1 when the cell flags (CellFlags) lack the bit 0x04, else 0. */
    static int32_t CellFlag4Clear(int32_t x, int32_t y);

    /* 0x5236E0 (stdcall, two arguments x and y; ret 8; returns the cell byte of CellFlags zero-extended). The index is y * Size() + x. */
    static uint32_t CellFlagAt(uint32_t x, uint32_t y);

    /* 0x438860 (cdecl, one argument: the index; ret 0; returns a pointer). The name is a guess: the search kind of an index from 1
       to 26, else the empty first one. */
    static const CellSearchKind &SearchKindOrNone(int32_t index);
    static constexpr int32_t kSearchKindCount = 27;
    static const CellSearchKind s_searchKinds[kSearchKindCount]; /* 0x629228 */

    /* 0x437C70 (cdecl, three arguments x, y and flags; ret 0; search kind 6, see SearchKindOrNone). The name is a
       guess. 0 when the cell word (CellWords) at x, y is nonzero. Else one draw of the generator (CGameType random): the value is the
       dword of the table 0x5C5FA4 at (seed >> 16) & 7 when the low nibble of flags is 0, else 1 when (seed & 0x30000) is 0 and 0
       otherwise. CDecoObjects::TestKindCells (x, y, kind 1, 0, value) must be true. The seven ring neighbours (WalkTables::RingOffsets,
       entries 0 to 6) must each have a kind byte whose high nibble is 0x10 and which is not 0x1D. -1 when all holds, else 0. */
    static int32_t DecoCellWithDraw(int32_t x, int32_t y, uint32_t flags);

    /* 0x437D40 (cdecl, the same arguments; ret 0; entry 7 of the same table). The sibling of DecoCellWithDraw: the neighbours' high
       nibble may also be 0x40. */
    static int32_t DecoCellWithDrawOr40(int32_t x, int32_t y, uint32_t flags);

    /* 0x4385C0 (cdecl, two arguments x, y; ret 0; entry 1 of the same table). The name is a guess. 0 when x - 2 or y - 2 is not below
       width - 4 (unsigned). Else the first of the 19 ring offsets (WalkTables::RingOffsets, entries 0 to 18) whose cell has a level byte
       (LevelBytes) from 1 to 15, a CellFlags bit 0x04 clear and a kind high nibble of 0 or 0x60 is taken: one draw is made; when the
       upper word of the new seed is below 0x547A the result is -1, else the level byte of that cell goes down by one and the result is
       1. 0 when no cell qualifies (no draw). */
    static int32_t TakeLevelCell(int32_t x, int32_t y);

    /* 0x437BA0 (cdecl, x and y; ret 0; returns the new object id, 0 when none). The name is a guess. The cell's flag byte has no 0x24
       bits, its level nibble is 0x70, and the object of the cell's id (no null check, as in the original) has buildOver set: a tree
       is constructed from that object (Landscape_Spawn.cpp). */
    static int32_t GrowTree(int32_t x, int32_t y);
    /* 0x437E10 (cdecl, x and y; ret 0; returns the id). The name is a guess. The flag byte has no 4 bit, the level nibble is 0x60, and
       the cell's object (null is 0) has buildOver set: a stone is constructed from it. */
    static int32_t GrowStone(int32_t x, int32_t y);
    /* 0x437F80 (cdecl, x and y; ret 0; returns the id). The name is a guess. No cell test: the cell's object is a deco object of type
       0xA2 with bit 25 and buildOver set: a plant is constructed from it. */
    static int32_t GrowPlantA2(int32_t x, int32_t y);
    /* 0x4380E0 (cdecl, x and y; ret 0; returns the id). The name is a guess. As GrowPlantA2, with the type 0xD1 or 0xD2. */
    static int32_t GrowPlantD1D2(int32_t x, int32_t y);
    /* 0x438240 (cdecl, x and y; ret 0; returns the id). The name is a guess. As GrowPlantA2, with the type 0xD3. */
    static int32_t GrowPlantD3(int32_t x, int32_t y);
    /* 0x4383A0 (cdecl, x and y; ret 0; returns the id). The name is a guess. As GrowPlantA2, with the type 0xFF. */
    static int32_t GrowPlantFF(int32_t x, int32_t y);
};

} /* namespace game::map */

/* 0x4A5080: the hook thunk of Landscape::TransitionStep */
int32_t CC_CDECL S4R_Landscape_TransitionStep(uint32_t kind, uint32_t transition);
/* 0x4A4EF0: the hook thunk of Landscape::SpreadTransition (cdecl, four arguments; eax result) */
int32_t CC_CDECL S4R_Landscape_SpreadTransition(int32_t x, int32_t y, int32_t level, int32_t transition);

/* the hook entry of Landscape::SectorAt (0x523700, stdcall, two arguments x, y; ret 8; eax result) */
uint32_t CC_STDCALL S4R_Landscape_SectorAt(uint32_t x, uint32_t y);

/* the hook entry of Landscape::UpdateCellGround (0x4019E0, cdecl, one argument; ret 0) */
void CC_CDECL S4R_Landscape_UpdateCellGround(int32_t cell);
/* the hook entry of Landscape::UpdateCellGroundDown (0x401AD0, cdecl, one argument; ret 0) */
void CC_CDECL S4R_Landscape_UpdateCellGroundDown(int32_t cell);
/* the hook entry of Landscape::SetCellKind (0x401BD0, cdecl, two arguments; ret 0). The original leaves the cell index in eax
   and no caller is known to read it; the entry returns it anyway, as the original's register would hold it. */
int32_t CC_CDECL S4R_Landscape_SetCellKind(int32_t cell, uint32_t kind);
/* the hook entry of Landscape::MaxSlopeAt (0x437B10, cdecl, one argument; ret 0) */
int32_t CC_CDECL S4R_Landscape_MaxSlopeAt(int32_t cell);
/* the hook entries of the functions added after MaxSlopeAt (cdecl, two arguments x, y; ret 0) */
int32_t CC_CDECL S4R_Landscape_SteepFreeCell(int32_t x, int32_t y);          /* 0x437EE0 */
int32_t CC_CDECL S4R_Landscape_FlatFreeCell(int32_t x, int32_t y);          /* 0x438040 */
int32_t CC_CDECL S4R_Landscape_FlatFreeCellNibble40(int32_t x, int32_t y);  /* 0x4381A0 */
int32_t CC_CDECL S4R_Landscape_FlatFreeCellNot1D(int32_t x, int32_t y);     /* 0x438300 */
int32_t CC_CDECL S4R_Landscape_DecoKindD4Cell(int32_t x, int32_t y);        /* 0x438460 */
int32_t CC_CDECL S4R_Landscape_DecoObjectD4To6At(int32_t x, int32_t y);     /* 0x4384A0 */
int32_t CC_CDECL S4R_Landscape_DecoObjectD9At(int32_t x, int32_t y);        /* 0x438500 */
int32_t CC_CDECL S4R_Landscape_RandomDecoKindD9(int32_t x, int32_t y);      /* 0x438570 */
int32_t CC_CDECL S4R_Landscape_DecoCellWithDraw(int32_t x, int32_t y, uint32_t flags);      /* 0x437C70 */
int32_t CC_CDECL S4R_Landscape_DecoCellWithDrawOr40(int32_t x, int32_t y, uint32_t flags);  /* 0x437D40 */
int32_t CC_CDECL S4R_Landscape_TakeLevelCell(int32_t x, int32_t y);                          /* 0x4385C0 */
/* the hook entries of the six spawn helpers (cdecl, two arguments x, y; ret 0; Landscape_Spawn.cpp) */
int32_t CC_CDECL S4R_Landscape_GrowTree(int32_t x, int32_t y);                             /* 0x437BA0 */
int32_t CC_CDECL S4R_Landscape_GrowStone(int32_t x, int32_t y);                            /* 0x437E10 */
int32_t CC_CDECL S4R_Landscape_GrowPlantA2(int32_t x, int32_t y);                          /* 0x437F80 */
int32_t CC_CDECL S4R_Landscape_GrowPlantD1D2(int32_t x, int32_t y);                        /* 0x4380E0 */
int32_t CC_CDECL S4R_Landscape_GrowPlantD3(int32_t x, int32_t y);                          /* 0x438240 */
int32_t CC_CDECL S4R_Landscape_GrowPlantFF(int32_t x, int32_t y);                          /* 0x4383A0 */
int32_t CC_CDECL S4R_Landscape_HuntableObjectAt(int32_t x, int32_t y);      /* 0x438690 */
int32_t CC_CDECL S4R_Landscape_KindNibble60(int32_t x, int32_t y);         /* 0x4386F0 */
int32_t CC_CDECL S4R_Landscape_LevelNibble10(int32_t x, int32_t y);        /* 0x438720 */
int32_t CC_CDECL S4R_Landscape_LevelNibble10B(int32_t x, int32_t y);       /* 0x438750 */
int32_t CC_CDECL S4R_Landscape_LevelNibble20(int32_t x, int32_t y);        /* 0x438780 */
int32_t CC_CDECL S4R_Landscape_LevelNibble40(int32_t x, int32_t y);        /* 0x4387B0 */
int32_t CC_CDECL S4R_Landscape_LevelNibble50(int32_t x, int32_t y);        /* 0x4387E0 */
int32_t CC_CDECL S4R_Landscape_CellFlag4Set(int32_t x, int32_t y);         /* 0x438810 */
int32_t CC_CDECL S4R_Landscape_CellFlag4Clear(int32_t x, int32_t y);       /* 0x438830 */
const game::map::CellSearchKind *CC_CDECL S4R_Landscape_SearchKindOrNone(int32_t index); /* 0x438860 */
uint32_t CC_STDCALL S4R_Landscape_CellFlagAt(uint32_t x, uint32_t y);     /* 0x5236E0 */
bool CC_STDCALL S4R_Landscape_FreeCellWithFreeNeighbour(int32_t x, int32_t y); /* 0x416280 (stdcall; ret 8) */

#endif
