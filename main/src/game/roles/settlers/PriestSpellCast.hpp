/* game/roles/settlers/PriestSpellCast.hpp - the record a priest spell function gets in ecx (built on the stack by
   CPriestRole::CastSpell, 0x4B6E50). The spell functions are the table of pointers at 0x5D79C8, indexed spell + 8 * race.
   The name of the type is a guess. */
#ifndef S4R_PRIESTSPELLCAST_HPP
#define S4R_PRIESTSPELLCAST_HPP

#include "config/SpellConfigs.hpp"
#include "config/ConfigVariables.hpp"
#include "msvc6.h"
#include "game/objects/ObjectFlags.hpp"
#include "game/CellOffsetTable.hpp"
#include "game/map/Landscape.hpp"

namespace config {
class TStaticConfigIntArray;
}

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

    /* The other entries of the spell table (all thiscall, no argument, ret 0; the race/spell index is spell + 8 * race). A zero
       result makes CastSpell drop the cast. All the method names are guesses from what the bodies do. */

    /* 0x4B4ED0 (the dark tribe's unused slots): returns 0 */
    int32_t NoSpell();
    /* 0x4B4EE0 (spell 0; PriestSpellCast_Goods.cpp): puts piles of the race's present goods on free cells around (x, y) */
    int32_t CreatePresents();
    /* 0x4B5180 (spell 1): piles of the race's source good become the destination good */
    int32_t ConvertGoods();
    /* 0x4B5340 (spell 3; PriestSpellCast_Land.cpp): turns the first fitting terrain around (x, y); returns the code that is sent
       to the object at CLogic +0x20, or -1 */
    int32_t ConvertTerrain();
    /* 0x4B5500 (Roman spell 2): raises the amount of the water cells (fish) */
    int32_t AddFish();
    /* 0x4B59B0 (Roman spell 7): raises the amount of the rock cells (ore) */
    int32_t AddOre();
    /* 0x4B56E0 (Roman spell 4; PriestSpellCast_Units.cpp): flag bit 21 on the own team's units */
    int32_t MarkOwnUnitsBit21();
    /* 0x4B5700 (Roman spell 5): damages enemy units */
    int32_t StrikeWithLightning();
    /* 0x4B5830 (Roman spell 6): enemy soldiers become the caster's */
    int32_t ConvertEnemySoldiers();
    /* 0x4B5BA0 (Viking spell 2): creates animals of kind 5 on free grass cells */
    int32_t SummonAnimals();
    /* 0x4B5D10, 0x4B5D30, 0x4B5D50 (Viking spells 4 to 6): AffectInArea with the flags Stunned, SettlerTask and Bit22 */
    int32_t StunEnemies();
    int32_t MarkOwnUnitsBit20();
    int32_t MarkEnemiesBit22();
    /* 0x4B5D70 (Viking spell 7): the first fitting finished building around (x, y) */
    int32_t StrikeBuilding();
    /* 0x4B5EA0 (Mayan spell 2; PriestSpellCast_Land.cpp): flag bit 20 on the plants */
    int32_t MarkPlants();
    /* 0x4B5FE0 (Mayan spell 4): moves the enemies around the casting priest to the place around (x, y) */
    int32_t TeleportEnemies();
    /* 0x4B6370 (Mayan spell 6): the own soldiers go up one level */
    int32_t UpgradeSoldiers();
    /* 0x4B6550 (Mayan spell 7): puts deco objects of kind 0x29 on random cells around (x, y) */
    int32_t PlantDecorations();
    /* 0x4B6710 (Dark Tribe spell 2): the deco manager's cell update on each cell around (x, y) */
    int32_t UpdateDecoArea();
    /* 0x4B67C0 (Dark Tribe spell 7): the goods of the pile at (x, y) go to the player's manakopter hall */
    int32_t TeleportPile();
    /* 0x4B6950 (Trojan spell 2; PriestSpellCast_Goods.cpp): fills the output piles of the own mines */
    int32_t FillMinePiles();
    /* 0x4B6A40 (Trojan spell 4): the own military buildings, for `time` */
    int32_t ShieldMilitaryBuildings();
    /* 0x4B6B00 (Trojan spell 5): flag bit 27 on the caster's own units */
    int32_t MarkOwnPlayerUnitsBit27();
    /* 0x4B6B30 (Trojan spell 6): enemy soldiers become carriers and their weapon drops as a pile */
    int32_t DisarmEnemies();
    /* 0x4B6CF0 (Trojan spell 7): a reveal record at (x, y) for the fog */
    int32_t RevealArea();

    /* 0x4B73E0 (cdecl, three arguments: race, the out pointers of the source and the target good; ret 0; the original leaves
       the target pointer in eax, see the hook): the source and target goods of ConvertGoods for the race. A race of 5 or more
       gives 0 for both; a value of GOOD_END or more (unsigned compare) becomes 0. */
    static void GetConvertGoods(uint32_t race, int32_t *source, int32_t *target);

private:
    /* slot 3 of the object at CLogic +0x20 (thiscall, five arguments); the message numbers' meaning is not known
       (PriestSpellCast_Units.cpp) */
    static void SendLogicMessage(int32_t message, int32_t a, uint32_t b, uint32_t c, uint32_t d);

    /* Calls visit(x, y, cell) for the cells on the map of the ring steps 0 .. LastStepOfRing(radius) around (startX, startY),
       until it returns false. The original inlines this loop in the spells (the map size is read at every step). */
    template <typename Visit> static void ForEachCell(int32_t startX, int32_t startY, uint32_t radius, Visit visit)
    {
        const int32_t last = game::CellOffsetTable::LastStepOfRing(radius);
        const int8_t *steps = game::CellOffsetTable::Steps();
        for (int32_t index = 0; index <= last; ++index) {
            const int32_t cellX = startX + steps[4 * index - 1];
            const int32_t cellY = startY + steps[4 * index];
            const uint32_t size = static_cast<uint32_t>(game::map::Landscape::Get().Size());
            if (static_cast<uint32_t>(cellX) >= size || static_cast<uint32_t>(cellY) >= size)
                continue;
            if (!visit(cellX, cellY, static_cast<int32_t>(size) * cellY + cellX))
                break;
        }
    }

    /* The tables of five pointers (by race) to the config int arrays of the section "MAGIC" (value i of an array is
       m_values[i]): PresentGoods, PresentChances, PresentAmounts, ConvertGood*Src / Dst and Terrain*Src / Dst */
    typedef config::TStaticConfigIntArray *const *ConfigByRace;
    static ConfigByRace PresentGoods() { return reinterpret_cast<ConfigByRace>(0x005D793Cu); }
    static ConfigByRace PresentChances() { return reinterpret_cast<ConfigByRace>(0x005D7950u); }
    static ConfigByRace PresentAmounts() { return reinterpret_cast<ConfigByRace>(0x005D7964u); }
    static ConfigByRace ConvertGoodSources() { return reinterpret_cast<ConfigByRace>(0x005D7978u); }
    static ConfigByRace ConvertGoodTargets() { return reinterpret_cast<ConfigByRace>(0x005D798Cu); }
    static ConfigByRace TerrainSources() { return reinterpret_cast<ConfigByRace>(0x005D79A0u); }
    static ConfigByRace TerrainTargets() { return reinterpret_cast<ConfigByRace>(0x005D79B4u); }
    /* the values of "LightningBoltDamageMin" and "LightningBoltDamageMax" (the CConfigVar objects at 0x795828 and 0x7957C8) */
    static int32_t LightningBoltDamageMin() { return ::config::ConfigVariables::Value(::config::ConfigVariable::MAGIC_LightningBoltDamageMin); }
    static int32_t LightningBoltDamageMax() { return ::config::ConfigVariables::Value(::config::ConfigVariable::MAGIC_LightningBoltDamageMax); }
    /* value 7 of the array "SpellDurationsTrojan" */
    static int32_t RevealDuration() { return ::config::SpellConfigs::SpellDurationsTrojan().m_values[7]; }
};

static_assert(sizeof(PriestSpellCast) == 0x24, "PriestSpellCast");

}
}
}

#endif
