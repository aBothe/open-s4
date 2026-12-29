/* game/ecosector/CEcoSiteCandidate.hpp - CEcoSiteCandidate (provisional name): the 8-byte item CEcoManager::StepSiteSearch
   collects per kind: a packed position and the result of the site search there. Namespace game::ecosector. */
#ifndef S4R_CECOSITECANDIDATE_HPP
#define S4R_CECOSITECANDIDATE_HPP

#include <stdint.h>
#include "game/buildings/LevellingRating.hpp"

namespace game::ecosector {

struct CEcoSiteCandidate {
    uint32_t position; /* +0x00: (y << 16) + x */
    buildings::LevellingRating score; /* +0x04: the result of CBuildingLists::FindSite427610 */
    uint8_t  pad05[3];
};
static_assert(sizeof(CEcoSiteCandidate) == 8, "CEcoSiteCandidate size");

} /* namespace game::ecosector */

#endif
