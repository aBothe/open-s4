/* game/cheats/PlayerManacopters.hpp - not in the original: the manacopters that the cheat "!manacopter" gives the player,
   used as a flying passenger ship. Only manacopters with the flag Selectable are affected (the cheat sets it); those of
   the Dark Tribe AI and of scripts stay as they are. */
#ifndef S4R_PLAYERMANACOPTERS_HPP
#define S4R_PLAYERMANACOPTERS_HPP

#include "msvc6.h"
#include "game/cheats/PlayerManacoptersFlag.hpp"

#if S4R_PLAYER_MANACOPTERS

namespace game::simulation {
class CManakopter;
class ObjectBase;
}

namespace game::cheats {

class PlayerManacopters final {
public:
    /* the sight ring of a manacopter, as far as the vehicles see */
    static constexpr uint32_t kSightLevel = 0x19;

    /* how far above its cell the sprite is drawn, in screen units */
    static int SpriteLift(const simulation::ObjectBase &manacopter);
    /* true for a manacopter that the player can select and order */
    static bool IsPlayerManacopter(const simulation::ObjectBase &object);
    /* the id of the player's manacopter that is drawn at the map point (a click), or 0 */
    static uint32_t FindAt(int x, int y, unsigned player);
    /* the id of a manacopter of any player that is over the map cell (y * size + x), or 0: the minimap's colour of the cell */
    static uint32_t FindOverCell(unsigned cell);
    /* The move order of a selection to (x, y). The manacopters are handled here (fly, unload) and taken out of ids;
       units sent to a manacopter are noted as boarding and (x, y) becomes its cell. Returns the count of the ids left. */
    static uint32_t TakeMoveOrder(uint16_t *ids, uint32_t count, uint32_t &x, uint32_t &y, unsigned player);
    /* each logic step of a manacopter that stands at its target: the units that wait next to it board */
    static void OnLanded(simulation::CManakopter &manacopter);
    /* the manacopter is destroyed: it leaves the selection */
    static void OnDelete(const simulation::CManakopter &manacopter);
    /* true when the effect entry is the body of a selected manacopter of the local player; healthFrame then takes the frame of
       the health shown in the selection mark, as a ship's */
    static bool IsSelectedBody(uint32_t effectEntry, uint8_t &healthFrame);
    /* the unload button of the panel: true when the id is a player manacopter (it is then unloaded where possible) */
    static bool TakeUnload(uint32_t id);
    /* the id of the player's manacopter after this one in their list, from the start again at the end */
    static uint32_t NextAfter(uint32_t id, unsigned player);
    /* The info panel, the one of the ferry ship: counts the passengers of the selected manacopter and opens (refresh 0)
       or refreshes it. The signature is that of the panel refresh functions, which the logic calls again and again. */
    static void CC_CDECL ReportPanel(void *record, uint32_t refresh);

private:
    struct Boarding {
        uint32_t settlerId;
        uint32_t settlerSerial;
        uint32_t manacopterId;
    };

    static constexpr unsigned kCapacity = 8;
    static constexpr unsigned kMaxBoarding = 100;

    static void Unload(simulation::CManakopter &manacopter);
    static void Forget(uint32_t settlerId);
    static void Await(const simulation::ObjectBase &settler, uint32_t manacopterId);

    static inline Boarding s_boarding[kMaxBoarding] = {};
};

}

#endif
#endif
