/* game/cheats/ChatCheats.hpp - the cheats typed into the chat of a running game */
#pragma once

#include "game/cheats/NonOriginalCheatsFlag.hpp"
#include "game/cheats/PlayerManacoptersFlag.hpp"
#include "msvc6.h"

namespace game::simulation {
class ObjectBase;
}

namespace game::states::game {
class CStateGame;
}

namespace game::cheats {

/* No class of the original: the cheat part of the chat case of CStateGame::HandleEvent and the function at 0x4C70D0
   (the name is a guess from the job). */
class ChatCheats final {
public:
    /* a chat line that starts with '!'. False: it is no cheat of this game and is sent as chat (a network game) */
    static bool HandleLine(::game::states::game::CStateGame &state, const msvc6::MsvcString &line);
    /* 0x4C70D0 (thiscall on CStateGame, not read; ret 0x10): the commands that need "!incubation2"; destroys the text */
    static void Command(msvc6::MsvcString text);
#if S4R_NON_ORIGINAL_CHEATS
    /* not in the original (the cheat "!tugurium"): true when new building sites, those of AI players too, need no
       construction */
    static bool BuildsInstantly() { return s_instantBuilding; }
    /* not in the original (the cheat "!god"): true when the object takes no damage: the mode is on and the object is a
       soldier, specialist, vehicle or tower of the local player */
    static bool HasGodMode(const ::game::simulation::ObjectBase &object);
#endif
    /* the toggles off: a new game, or the cheats switched off */
    static void ResetToggles()
    {
#if S4R_NON_ORIGINAL_CHEATS
        s_instantBuilding = false;
        s_godMode = false;
#endif
    }

private:
#if S4R_PLAYER_MANACOPTERS
    /* not in the original (the cheat "!manacopter") */
    static void SpawnManacopter();
#endif
#if S4R_NON_ORIGINAL_CHEATS
    /* not in the original (the cheat "!menuman") */
    static void SpawnMenuman();
#endif

#if S4R_NON_ORIGINAL_CHEATS
    static inline bool s_instantBuilding = false;
    static inline bool s_godMode = false;
#endif
};

} /* namespace game::cheats */

void CC_THISCALL S4R_ChatCheats_Command(::game::states::game::CStateGame *self, msvc6::MsvcString text);
