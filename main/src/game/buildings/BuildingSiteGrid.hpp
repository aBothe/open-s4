/* game/buildings/BuildingSiteGrid.hpp - the levelling work of one construction site (an entry of CBuildingLists::siteGrids) */
#ifndef S4R_GAME_BUILDINGSITEGRID_HPP
#define S4R_GAME_BUILDINGSITEGRID_HPP

#include <stdint.h>

namespace game::buildings {

/* 0x427B40 takes a free slot of the player when a site is created (it fails when all are used) and stores, for each cell
   of the 31 x 31 square around the site whose map height differs from the wanted one, the wanted height (0: nothing to
   level there). CBuildingSiteRole keeps the slot number at +0x180; its release (0x42C600) clears the slot. */
struct BuildingSiteGrid {
    uint8_t used;                 /* +0 */
    uint8_t targetHeight[32][32]; /* +1: [x][y], the site's position at [15][15]; row and column 31 are not used */
};

static_assert(sizeof(BuildingSiteGrid) == 0x401, "BuildingSiteGrid is 0x401 bytes");

} /* namespace game::buildings */

#endif
