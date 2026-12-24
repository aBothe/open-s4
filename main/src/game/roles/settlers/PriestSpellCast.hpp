/* game/roles/settlers/PriestSpellCast.hpp - the record a priest spell function gets in ecx (built on the stack by
   CPriestRole::CastSpell, 0x4B6E50). The spell functions are the table of pointers at 0x5D79C8, indexed spell + 8 * race.
   The name of the type is a guess. */
#ifndef S4R_PRIESTSPELLCAST_HPP
#define S4R_PRIESTSPELLCAST_HPP

#include "msvc6.h"
#include "game/objects/ObjectFlags.hpp"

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

    /* 0x4B4DC0 (thiscall, five arguments; ret 0x14): the spiral search of radius tableValue around (x, y) over the settlers
       of the players in playerMask whose class bit is in classBits. A found settler without effectBit gets it, the message
       1 (time, id, 0, effectBit) goes to the object at CLogic +0x20 (slot 3) and, when unitEffect is not 0, that effect is
       placed on the cell; the scan stops after amount settlers. When one was affected and areaEffect is not 0, it is sent
       once at (x, y). The result is the number of settlers affected. */
    int32_t AffectInArea(uint32_t playerMask, uint32_t classBits, game::simulation::ObjectFlags effectBit, int32_t unitEffect,
                         int32_t areaEffect);

    /* 0x4B6260 (thiscall, no argument; ret 0; entry 5 of race 2 in the spell table): the spiral search of radius
       tableValue around (x, y) over the enemies with the class bit 8. Each found settler gets effect 0x38 on its position,
       is hidden and killed, and CAnimalManager::CountQuotaAndNotify runs for its cell; the scan stops after amount. The
       result is the number killed. The name is a guess. */
    int32_t TurnEnemiesIntoAnimals();
};

static_assert(sizeof(PriestSpellCast) == 0x24, "PriestSpellCast");

}
}
}

#endif
