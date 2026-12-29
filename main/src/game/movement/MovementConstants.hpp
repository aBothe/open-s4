/* game/movement/MovementConstants.hpp - the constants that the walkers' scan files share (namespace game::movement).
   The scans walk the first kSpiralScanCount steps of the spiral table (game::map::NeighbourStrides::RingSteps()): 721
   entries; the spiral comments that name 466 entries are older and wrong. */
#ifndef S4R_GAME_MOVEMENT_MOVEMENTCONSTANTS_HPP
#define S4R_GAME_MOVEMENT_MOVEMENTCONSTANTS_HPP

#include "game/map/NeighbourStrides.hpp"

namespace game {
namespace movement {

/* the steps of the scan spiral, used by CWalking, CWalkingCatapult and CWalkingShip scans */
static constexpr int kSpiralScanCount = game::map::NeighbourStrides::kSpiralStepCount;

} /* namespace movement */
} /* namespace game */

#endif
