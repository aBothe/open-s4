/* game/roles/settlers/PriestSpellCast.hpp - the record a priest spell function gets in ecx (built on the stack by
   CPriestRole::CastSpell, 0x4B6E50). The spell functions are the table of pointers at 0x5D79C8, indexed spell + 8 * race.
   The name of the type is a guess. */
#ifndef S4R_PRIESTSPELLCAST_HPP
#define S4R_PRIESTSPELLCAST_HPP

#include "msvc6.h"

namespace game {
namespace roles {
namespace settlers {

struct PriestSpellCast {
    int32_t player;     /* +0x00 */
    int32_t race;       /* +0x04 */
    int32_t x;          /* +0x08 */
    int32_t y;          /* +0x0C */
    int32_t tableValue; /* +0x10: the entry of the table at 0x5D78EC, clamped to 0..30 */
    int32_t amount;     /* +0x14: CPriestRole::SpellAmount */
    int32_t time;       /* +0x18: CPriestRole::SpellDuration */
    uint32_t flags;     /* +0x1C */
    int32_t id;         /* +0x20 */
};

static_assert(sizeof(PriestSpellCast) == 0x24, "PriestSpellCast");

}
}
}

#endif
