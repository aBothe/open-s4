/* game/movement/WalkTables.hpp - the global tables of the walkers, shared by CWalking.cpp and the kind overrides
   (CWalkingWorker, CWalkingCatapult, CWalkingShip). The owners of the tables are not known; the names are by use. */
#ifndef S4R_WALKTABLES_HPP
#define S4R_WALKTABLES_HPP

#include "game/CellOffsetTable.hpp"
#include "game/movement/WalkTablesMemory.hpp"
#include "game/movement/CWalkingCells.hpp"
#include "game/map/LandscapeState.hpp"
#include "msvc6.h"
#include "game/map/MapPosition.hpp"
#include "game/movement/WalkCellList.hpp"

namespace game::movement {

/* the cell tables: the original loads a POINTER from each address (mov eax, [0x681CF0]), so the tables are reached
   through it. Bit 0 of the byte is the blocked bit; the word is the cost (0 = closed). */
/* the record number by index (a pointer at 0x9A4124): RecordValue and RecordIndex read it by their argument, which
   is a walker index in the names of those methods; GoalCheck (slot 7) passes a cell index, so the table is per cell
   as far as the listing shows. The records are game::map::TileRecord */
/* the width of a row of the cell tables (in cells) */

struct WalkTables {
    /* 0x5F7FC8 (dwords, by direction): the six packed steps (y << 16 | x) of a goal, copied from the exe; the same address is
       the position deltas of the objects (CTiling::kDeltaTable holds the same six values) */
    static inline const int32_t kGoalSteps[6] = {1, 0x10001, 0x10000, -1, -0x10001, -0x10000};
    static const int32_t *GoalSteps() { return kGoalSteps; }

    /* 0x66E6EC (signed byte pairs): the spiral of SpreadJob, entry k is the step (dx, dy) at bytes 4k and 4k+1 (the copy in
       CellOffsetTable) */
    static const int8_t *Spiral() { return ::game::CellOffsetTable::Spiral(); }

    /* 0x681E20 (dwords): the six cell offsets of the neighbours of a cell (filled at run time by the walkers) */
    static const int *NearOffsets() { return ::game::map::LandscapeState::Instance().nearStrides; }
    /* 0x681E1C: the entry before NearOffsets (index k is NearOffsets()[k - 1]; GoalValue reads indexes 1 to 6) */
    static const int *NearOffsetsBefore() { return &::game::map::LandscapeState::Instance().beforeNearStrides; }

    /* 0x681E58 (dwords): the offsets of the second ring; entry k at 4k (271 entries in the coast and mark rings) */
    static const int *RingOffsets() { return ::game::map::LandscapeState::Instance().ringStrides; }

    /* 0x6829AC: the count of cells; a cell at or above it is not checked (scan, coast and mark) */
    static int &CellLimit() { return ::game::map::LandscapeState::Instance().cellCount; }

    /* 0x9A4174 (ints): by word at +0x0C, for flags with bit 2 or 6 */
    static const int *TypeValueA() { return WalkTablesMemory::Instance().typeValueA; }

    /* 0x9B8B90 (ints): by word at +0x0C, for flags with bit 0 */
    static int *TypeValueB() { return WalkTablesMemory::Instance().typeValueB; }

    /* 0x9B8CAC: by id, the position; the dword -1 (x and y 0xFFFF) when not registered */
    static game::map::MapPosition *IdPositions() { return reinterpret_cast<game::map::MapPosition *>(WalkTablesMemory::Instance().idPositions); }

    /* 0x9A4690: the cell lists, per cell and group a head id and a count (5 entries per cell) */
    static WalkCellList *CellLists() { return reinterpret_cast<WalkCellList *>(WalkTablesMemory::Instance().FirstCell()); }

    /* 0x820324 (shorts): nine shorts per cell */
    static int16_t *CellShorts() { return CWalkingCells::Table(); }

    /* 0x9F8CAC (dword): set to 1 by Initialize (the end of 0x525CE0), cleared by ReleaseCellReset. The original has no
       name; it is the dword just behind the id table 0x9B8CAC (0x10000 dwords). Nonzero means the cell influence
       table (CWalkingCells::Reset) has to be released first. */
    static uint32_t &CellResetPending()
    {
        static uint32_t value;
        return value;
    }

    /* 0x525D80 (cdecl, no arguments; plain ret): when a cell reset is pending, clears the cell influence flag
       (CWalkingCells::ClearResetFlag, 0x51BDF0) and the pending dword. */
    static void ReleaseCellReset();

    /* 0x525CE0 (cdecl, no arguments; plain ret): releases a pending cell reset, zeroes the table at 0x9A4190 (0x5280
       dwords) and the type table 0x9B8B90 (0x46 dwords), sets the id table 0x9B8CAC (0x10000 dwords) to -1, zeroes the
       6 dwords at 0x9A4174, fills 0x9B8B90 from the pair list at kPairListB and 0x9A4174 from the pair list at kPairListA
       (each record: key, value; a negative key ends the list), runs CWalkingCells::Reset and sets the pending dword to 1. */
    static void Initialize();
};

} /* namespace game::movement */

/* hook thunks of WalkTables.cpp */
void CC_CDECL S4R_WalkTables_ReleaseCellReset(); /* 0x525D80 */
void CC_CDECL S4R_WalkTables_Initialize();       /* 0x525CE0 */

#endif
