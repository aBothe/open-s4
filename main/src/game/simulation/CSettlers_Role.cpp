/**
 * @file CSettlers_Role.cpp
 * @brief CSettlers
 * @details
 *   `src/game/simulation/CSettlers_Role.cpp` (with `CSettlers.hpp`)
 *   `CSettlers::CreateRole` (0x455E70, stdcall, the settler role of a player and index). Hooked. The first rebuild read the role type at 11 bytes per entry; the original reads it at 44 bytes per entry (it computes 11 * k and then reads `[eax * 4 + 0x72E148]`), so it read other bytes and took the default case. That null role caused the earlier romans1 crash at 0x453330 in the settler creation 0x453180. Verified: the romans1, vikings1 and mayans1 seed traces are identical with the hook on and off (7/7 each; one vikings1 run showed 6/7 from harness timing and passed on re-run), and a romans1 mission run reaches the game without a crash. Constructors not rebuilt: 0x452C70, 0x44A1D0, 0x45B200, 0x452940, 0x450DA0, 0x44C8D0, 0x44B5B0, 0x450550, 0x459AF0, 0x45A270, 0x45D7F0, 0x448050, 0x45D170. The default case's report and debugger break are not reproduced.
 */

/* game/simulation/CSettlers_Role.cpp - CSettlers::CreateRole (0x455E70, stdcall: the player and the settler index as stack
   arguments; ret 8). It creates the role object of the settler index of the player: the role type is the byte at
   0x72E148 + (index + player * 0x46) * 44 (the original computes 11 * k and then reads [eax * 4 + 0x72E148], so the
   row stride is 44 bytes; the first rebuild used 11 and read the wrong rows); each type gets a block of its size from the game's heap (game_new), then its
   class is constructed in place (the original inlines the constructors of four of them). An empty allocation returns null.
   Not reproduced: the default case (no role for the type) reports through the trace and the debug report, then the
   original breaks into the debugger (int3) when the report says so; here it only reports and returns null. The EH frame
   of the original is not reproduced, as in the other functions. */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/simulation/CSettlers.hpp"
#include "game/roles/settlers/CBuilderRole.hpp"
#include "game/roles/settlers/CCarrierRole.hpp"
#include "game/roles/settlers/CDarkGardenerRole.hpp"
#include "game/roles/settlers/CPriestRole.hpp"
#include "game/roles/settlers/CHunterRole.hpp"
#include "game/roles/settlers/CHouseWorkerRole.hpp"
#include "game/roles/settlers/CDiggerRole.hpp"
#include "game/roles/settlers/CDonkeyRole.hpp"
#include "game/roles/settlers/CFreeWorkerRole.hpp"
#include "game/roles/settlers/CGardenerRole.hpp"
#include "game/roles/settlers/CGeologistRole.hpp"
#include "game/roles/settlers/CMushroomFarmerRole.hpp"
#include "game/roles/settlers/CPioneerRole.hpp"
#include "game/roles/settlers/CSaboteurRole.hpp"
#include "game/roles/settlers/CShamanRole.hpp"
#include "game/roles/settlers/CSlaveRole.hpp"
#include "game/roles/settlers/CSoldierRole.hpp"
#include "game/roles/settlers/CSquadLeaderRole.hpp"
#include "game/roles/settlers/CThiefRole.hpp"
#include "game/roles/ISelectableSettlerRole.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "game/roles/GoalTable.hpp"

namespace game::simulation {

using game::roles::SettlerRoleId;

#define ROLE_ROW_STRIDE     44

/* 0x455E70 (stdcall, two stack arguments; ret 8) */
void *CSettlers::CreateRole(int player, int index)
{
    uint8_t type = game::roles::GoalTable::Table()[(index + player * 0x46) * ROLE_ROW_STRIDE];
    void *obj;

    switch (static_cast<SettlerRoleId>(type)) {
    case SettlerRoleId::CARRIER:
        obj = game_new(0x38);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CCarrierRole(game::roles::ISettlerRole::Created{});
    case SettlerRoleId::DIGGER:
        obj = game_new(0x30);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CDiggerRole(game::roles::ISettlerRole::Created{});
    case SettlerRoleId::BUILDER:
        obj = game_new(0x30);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CBuilderRole(game::roles::ISettlerRole::Created{});
    case SettlerRoleId::HOUSE_WORKER:
        obj = game_new(0x34);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CHouseWorkerRole(game::roles::ISettlerRole::Created{});
    case SettlerRoleId::FREE_WORKER:
        obj = game_new(0x38);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CFreeWorkerRole(game::roles::ISettlerRole::Created{});
    case SettlerRoleId::SOLDIER:
        obj = game_new(100);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CSoldierRole(game::roles::ISettlerRole::Created{});
    case SettlerRoleId::HUNTER:
        obj = game_new(0x30);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CHunterRole(game::roles::ISettlerRole::Created{});
    case SettlerRoleId::PRIEST:
        obj = game_new(0x40);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CPriestRole(game::roles::ISettlerRole::Created{});
    case SettlerRoleId::SABOTEUR:
        obj = game_new(0x68);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CSaboteurRole(game::roles::ISettlerRole::Created{});
    case SettlerRoleId::PIONEER:
        obj = game_new(0x4C);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CPioneerRole(game::roles::ISettlerRole::Created{});
    case SettlerRoleId::GEOLOGIST:
        obj = game_new(0x54);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CGeologistRole(game::roles::ISettlerRole::Created{});
    case SettlerRoleId::GARDENER:
        obj = game_new(0x54);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CGardenerRole(game::roles::ISettlerRole::Created{});
    case SettlerRoleId::DARK_GARDENER:
        obj = game_new(0x50);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CDarkGardenerRole(game::roles::ISettlerRole::Created{});
    case SettlerRoleId::MUSHROOM_FARMER:
        obj = game_new(0x30);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CMushroomFarmerRole(game::roles::ISettlerRole::Created{});
    case SettlerRoleId::SHAMAN:
        obj = game_new(0x74);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CShamanRole(game::roles::ISettlerRole::Created{});
    case SettlerRoleId::SLAVE:
        obj = game_new(0x38);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CSlaveRole(game::roles::ISettlerRole::Created{});
    case SettlerRoleId::THIEF:
        obj = game_new(0x44);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CThiefRole(game::roles::ISettlerRole::Created{});
    case SettlerRoleId::DONKEY:
        obj = game_new(0x7C);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CDonkeyRole(game::roles::ISettlerRole::Created{});
    case SettlerRoleId::SQUAD_LEADER:
        obj = game_new(0x74);
        if (obj == nullptr) break;
        return ::new (obj) game::roles::settlers::CSquadLeaderRole(game::roles::ISettlerRole::Created{});
    default:
        /* no role for the type: the original reports it (the trace 0x4F69B0 and the debug report) and breaks into the
           debugger when the report says so; neither is reproduced here, the function returns null */
        return nullptr;
    }
    return nullptr;
}

}

void *CC_STDCALL S4R_CSettlers_CreateRole(int player, int index)
{
    return game::simulation::CSettlers::CreateRole(player, index);
}
