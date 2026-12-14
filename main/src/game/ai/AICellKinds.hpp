/* game/ai/AICellKinds.hpp - the kinds of map cells, as the AI tests them.
   A cell's kind is the byte at +1 of its 4-byte record in the cell records (the pointer at 0x6829A0, the record of cell c at
   c * 4).
   Only the kinds with a known name are listed. Rock (0x20) is the kind the geologist's search looks for (MapCellKindIs20).
   Its name comes from that use and from the rock next to the towers; it has not yet been checked against the rendered tile.
   Other kinds are not named: they are to be found by sampling the map's kind bytes, not guessed. */
#ifndef S4R_AICELLKINDS_HPP
#define S4R_AICELLKINDS_HPP

#include "msvc6.h"

namespace game::ai {

enum class CellKind : uint8_t {
    Rock = 0x20, /* the geologists' target (MapCellKindIs20, 0x508180) */
};

} /* namespace game::ai */

#endif
