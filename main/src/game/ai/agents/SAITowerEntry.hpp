/* game/ai/agents/SAITowerEntry.hpp - SAITowerEntry: an entry of the tower list of an AI owner (the owner at +0xA14 holds the
   head). The layout is a guess from the walk of the tower occupation tick (CAIAgentTowerOccupation.cpp): the word at +0 is the
   entry's id, the word at +2 its count (the key of the lookup 0x508400), the next entry at +0x10. Namespace game::ai::agents. */
#ifndef S4R_SAITOWERENTRY_HPP
#define S4R_SAITOWERENTRY_HPP

#include "msvc6.h"

namespace game::ai::agents {

struct SAITowerEntry {
    uint16_t        id;              /* +0x00 */
    uint16_t        count;           /* +0x02 */
    uint8_t         reserved04[0x0C];/* +0x04 to +0x0F: not read by the tick */
    SAITowerEntry  *next;            /* +0x10 */
};

static_assert(offsetof(SAITowerEntry, id) == 0x00, "SAITowerEntry layout");
static_assert(offsetof(SAITowerEntry, count) == 0x02, "SAITowerEntry layout");
static_assert(offsetof(SAITowerEntry, next) == 0x10, "SAITowerEntry layout");

} /* namespace game::ai::agents */

#endif
