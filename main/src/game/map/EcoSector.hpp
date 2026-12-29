/* game/map/EcoSector.hpp - EcoSector (no RTTI, the name is a guess): one entry of the table of cell counts of the eco
   sectors at 0x8F3E0C, one dword per eco sector id. It is not the game's CEcoSector object (the objects by id are at
   0x7798A4, see game/ecosector/CEcoSector.hpp); the name is the entry's. Namespace game::map. */
#ifndef S4R_GAME_MAP_ECOSECTOR_HPP
#define S4R_GAME_MAP_ECOSECTOR_HPP

#include <stdint.h>

namespace game::map {

struct EcoSector {
    /* the number of cells of the eco sector: -1 for an unused id (RebuildSectors sets it), 0 when none is counted yet */
    int32_t CellCount() const { return cellCount_; }
    void SetCellCount(int32_t count) { cellCount_ = count; }
    /* one more cell of the eco sector (CountSectors, 0x520AB0) */
    void AddCell() { cellCount_ += 1; }
    /* one cell less of the eco sector (a cell leaves it, 0x521xxx) */
    void RemoveCell() { cellCount_ -= 1; }

private:
    int32_t cellCount_; /* +0x00 */
};
static_assert(sizeof(EcoSector) == 4, "EcoSector is one dword of the table at 0x8F3E0C");

}

#endif
