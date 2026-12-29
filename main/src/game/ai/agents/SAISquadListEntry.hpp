/* game/ai/SAISquadListEntry.hpp - SAISquadListEntry */
#ifndef S4R_GAME_AI_SAISQUADLISTENTRY_HPP
#define S4R_GAME_AI_SAISQUADLISTENTRY_HPP

#include <stdint.h>

namespace game::ai::agents {

struct SAISquadListEntry {
    uint32_t id;      /* +0: the object id (its value is read by 0x508230) */
    uint32_t value;   /* +4: the value stored with the entry; the refresh removes the entry when the id's value differs */
    uint32_t third;   /* +8: a count the squad tick reads (and stores as the table entry's +8 in the first pass) */
};
static_assert(sizeof(game::ai::agents::SAISquadListEntry) == 12, "SAISquadList entry size");

} /* namespace game::ai::agents */

#endif
