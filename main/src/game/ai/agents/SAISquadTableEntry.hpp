/* game/ai/SAISquadTableEntry.hpp - SAISquadTableEntry */
#ifndef S4R_GAME_AI_SAISQUADTABLEENTRY_HPP
#define S4R_GAME_AI_SAISQUADTABLEENTRY_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::ai::taskforce {
class CAITaskForce;
}

namespace game::ai::agents {

struct SAISquadTableEntry {
    uint16_t id;          /* +0: the object id (a word) */
    uint8_t  flags;       /* +2: bit 0 set by SetFlag (the table lookup of a node); bit 1 set by the tick for an order */
    uint8_t  reserved3;   /* +3 */
    uint32_t a;           /* +4: the first value (Add's second argument, kept as the larger of the two) */
    uint32_t b;           /* +8: the second value (Add's third argument) */
    uint32_t c;           /* +0xC: the third value (Add's fourth argument) */
    game::ai::taskforce::CAITaskForce *d; /* +0x10: the task force the tick stores for the entry */
};
static_assert(sizeof(game::ai::agents::SAISquadTableEntry) == 20, "SAISquadTable entry size");
static_assert(offsetof(game::ai::agents::SAISquadTableEntry, flags) == 0x02, "SAISquadTable layout");
static_assert(offsetof(game::ai::agents::SAISquadTableEntry, d) == 0x10, "SAISquadTable layout");

} /* namespace game::ai::agents */

#endif
