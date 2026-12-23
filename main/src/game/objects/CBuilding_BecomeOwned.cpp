/**
 * @file CBuilding_BecomeOwned.cpp
 * @brief CBuilding (the building object, RTTI)
 * @details
 *   `src/game/objects/CBuilding_BecomeOwned.cpp` (with `CBuilding.hpp`)
 *   `CBuilding::BecomeOwned` (0x41F3D0): the building is finished as an owned one, see the header comment.
 */

/* game/objects/CBuilding_BecomeOwned.cpp - CBuilding::BecomeOwned (0x41F3D0; thiscall, no arguments; ret 0).
   Read to the last ret (0x41F56F). The original's fs:[0] frame (handler 0x5B22C8, FuncInfo 0x60E438 with no try block) is not
   reproduced: its one unwind action destroys the temporary holder of the new role ({owned flag, pointer}); the holder's flag is
   moved into roleOwned on the normal path, so the holder destroys nothing there. Its self-assignment test compares the address of
   roleOwned with the address of the holder on the stack, which are never equal, so it is left out. */
#include "s4.h"
#include "game/objects/CBuilding.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/CPlayerManager.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/roles/IBuildingRole.hpp"

namespace game::simulation {

void CBuilding::BecomeOwned()
{
    const uint32_t player = Player();
    const int32_t kind = static_cast<int32_t>(type);

    /* AddToCounter (0x426250) with (player, type, owned, delta): owned 0 goes down by one, owned 1 goes up by one */
    game::buildings::CBuildingLists::Instance().AddToCounter(static_cast<int>(player), static_cast<int>(kind), 0u, -1);
    game::buildings::CBuildingLists::Instance().AddToCounter(static_cast<int>(player), static_cast<int>(kind), 1u, 1);

    /* the statistic at 0x795938: 0x4B92C0 (rebuilt) and 0x4B9420 (not rebuilt; thiscall, three arguments, ret 0xC; its eax is the
       address of the counter it changed and is not used here) */
    S4R_Add4B92C0(&game::statistics::CStatistic::Instance(), static_cast<int32_t>(player), kind, 1);
    ((void (CC_THISCALL *)(void *, int32_t, int32_t, int32_t))0x004B9420)(&game::statistics::CStatistic::Instance(),
                                                                           static_cast<int32_t>(player), kind, 1);

    /* the AI manager (g_pAI at 0x65F01C) gets its slot 11 (CAIMain::Event) with the event 6, the player (as a position word)
       and the object's id */
    game::ai::CAIMain::Current()->Event(6, game::map::MapPosition(static_cast<int>(player)), static_cast<int>(id), 0);

    /* the role of the building type from the factory 0x424AF0 (cdecl; type, race, flag 0) */
    game::roles::IBuildingRole *const newRole = reinterpret_cast<game::roles::IBuildingRole *>(
        static_cast<uintptr_t>(S4R_CBuildingLists_CreateRole424AF0(static_cast<int32_t>(buildingType),
                                                                   static_cast<uint32_t>(Race()), 0u)));

    /* the holder assignment: the old role is released (its slot 2 with flag 1) when it is owned and differs from the new one;
       the owned flag takes "the new role is not null" when they differ, and becomes 1 when they are equal and the new role is not null */
    game::roles::IBuildingRole *const oldRole = role;
    if (oldRole != newRole) {
        if (roleOwned != 0 && oldRole != nullptr)
            ((void (CC_THISCALL *)(void *, unsigned))VFUNC(oldRole, 2))(oldRole, 1);
        roleOwned = (newRole != nullptr) ? 1 : 0;
    } else if (newRole != nullptr) {
        roleOwned = 1;
    }
    role = newRole;

    /* the role's slot 6 gets the building; as in the original, no null test (the factory gives a role) */
    ((void (CC_THISCALL *)(void *, CBuilding *))VFUNC(role, 6))(role, this);

    /* bit 16 (a new owned building) */
    AddFlag(ObjectFlags::Bit16);

    /* type 0x22 (the message of the player's own building): shown to the local player, in the colour of the player's record */
    if (buildingType == 0x22 && Player() == static_cast<unsigned>(game::CPlayerManager::LocalPlayer())) {
        const uint32_t ownPlayer = Player();
        const int32_t packed = static_cast<int32_t>(pos);
        game::CTextMsgHandler::ShowMessageAtFmt(0x1FD, game::CPlayerManager::Info(static_cast<int>(ownPlayer)).colour,
                                                static_cast<int>(static_cast<uint32_t>(packed) & 0xFFFFu), packed >> 16, 0, 0);
    }
}

} /* namespace game::simulation */

/* the hook entry (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CBuilding_BecomeOwned41F3D0(game::simulation::CBuilding *self)
{
    self->BecomeOwned();
    S4R_NO_TAIL_JUMP();
}
