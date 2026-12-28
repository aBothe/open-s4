/* game/map/EcoSectorCells.hpp - EcoSectorCells (the name is a guess; the table is the global at 0x8F3E0C): the cell count of
   each eco sector, one EcoSector per eco sector id. The ids 1 to 0x3FFF are used (PositionOfEcoSector, 0x522DF0); the table
   has 0x4000 entries, which RebuildSectors (0x520B30) sets to -1, and NegativeOrZeroTable8F3E0C (0x522DC0) reads for an
   argument below 0x4000. CountSectors (0x520AB0) adds one per cell with that eco sector. Namespace game::map. */
#ifndef S4R_GAME_MAP_ECOSECTORCELLS_HPP
#define S4R_GAME_MAP_ECOSECTORCELLS_HPP

#include "msvc6.h"
#include "game/map/EcoSector.hpp"

namespace game::map {

class EcoSectorCells {
public:
    /* the table's address in S4_Main.exe; 0x4000 EcoSector entries */
    static inline const uintptr_t kAddress = EXE_ADDRESS(0x008F3E0C);
    static constexpr uint32_t kEntryCount = 0x4000;

    /* the entry of an eco sector id; the caller checks the id, as the original does */
    static EcoSector &At(uint32_t id) { return reinterpret_cast<EcoSector *>(kAddress)[id]; }

    /* the dword of eco sector id at kAddress + 4 * id, the cell count the tiling code adds to and subtracts from (CTiling.cpp
       uses this 4-byte stride; the name is by use) */
    static uint32_t &CellCountWord(uintptr_t id) { return GAME_VAR(uint32_t, kAddress + 4u * id); }

    /* every entry to -1 (unused), the first step of RebuildSectors */
    static void MarkAllUnused()
    {
        for (uint32_t id = 0; id < kEntryCount; ++id) {
            At(id).SetCellCount(-1);
        }
    }
};

}

#endif
