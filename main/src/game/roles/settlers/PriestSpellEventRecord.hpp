/* game/roles/settlers/PriestSpellEventRecord.hpp - the 36-byte record that the priest spell event 0x4B7850 builds on the stack
 * and passes (thiscall, no stack arguments) to the handler of its (race, spell) pair from the table at 0x5D79C8.
 * The names are guesses from the listing: the record is only used by S4R_PriestSpellEvent_4B7850 and its handlers. */
#ifndef S4R_PRIESTSPELLEVENTRECORD_HPP
#define S4R_PRIESTSPELLEVENTRECORD_HPP

#include <stddef.h>
#include <stdint.h>

namespace game {
namespace roles {
namespace settlers {

struct PriestSpellEventRecord {
    uint32_t player;         /* +0x00: the player (1-based), the low byte of the event's first value (arg4) */
    uint32_t race;           /* +0x04: the race of the player (CPlayerInfo +4) */
    uint32_t argHighWord;    /* +0x08: the high word of arg4 */
    uint32_t lowWordArg5;    /* +0x0C: the low word of arg5 */
    uint32_t clampedValue;   /* +0x10: the value at row race, index 2 + spell, clamped to 0..30 */
    uint32_t amount;         /* +0x14: CPriestRole::SpellAmount(race, spell) (draws a random number) */
    uint32_t duration;       /* +0x18: CPriestRole::SpellDuration(race, spell) */
    uint32_t highWordArg5;   /* +0x1C: the high word of arg5 */
    uint32_t objectId;       /* +0x20: the object id of the event (the first argument of 0x4B7850) */
};

static_assert(sizeof(PriestSpellEventRecord) == 0x24, "PriestSpellEventRecord is 36 bytes");
static_assert(offsetof(PriestSpellEventRecord, race) == 0x04, "PriestSpellEventRecord::race");
static_assert(offsetof(PriestSpellEventRecord, clampedValue) == 0x10, "PriestSpellEventRecord::clampedValue");
static_assert(offsetof(PriestSpellEventRecord, duration) == 0x18, "PriestSpellEventRecord::duration");
static_assert(offsetof(PriestSpellEventRecord, objectId) == 0x20, "PriestSpellEventRecord::objectId");

}
}
}

#endif
