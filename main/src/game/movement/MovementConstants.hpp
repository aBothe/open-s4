/* game/movement/MovementConstants.hpp - the constants that the walkers' scan files share (namespace game::movement).
   The scan spiral is a table of 4-byte entries (dx one byte before the entry, dy at the entry, both signed). The scan loops
   walk the entries with the address a from kSpiralScanBegin to kSpiralScanEnd (not included): 721 entries. The addresses
   are the original's; the spiral comments that name 466 entries are older and wrong. */
#ifndef S4R_GAME_MOVEMENT_MOVEMENTCONSTANTS_HPP
#define S4R_GAME_MOVEMENT_MOVEMENTCONSTANTS_HPP

#include "msvc6.h"

namespace game {
namespace movement {

/* the scan spiral (0x005F8131 to 0x005F8C75), used by CWalking, CWalkingCatapult and CWalkingShip scans */
static inline const uint32_t kSpiralScanBegin = EXE_ADDRESS(0x005F8131u);
static inline const uint32_t kSpiralScanEnd = EXE_ADDRESS(0x005F8C75u);

} /* namespace movement */
} /* namespace game */

#endif
