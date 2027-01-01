/*
 * CSettlers_LoadRole.cpp - CSettlers::LoadRole (0x4563B0, cdecl): the settler role of a kind read from a stream. The
 * squad leader has its own reader (CSquadLeaderRole::ReadFromStream, 0x45D2E0).
 */
#include "msvc6.h"
#include "game/simulation/CSettlers.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/settlers/CSquadLeaderRole.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/roles/CHJBRole.hpp"
#include "game/roles/settlers/CSoldierRole.hpp"
#include "BBSupportImports.h"

namespace game::simulation {

using game::roles::SettlerRoleId;

game::roles::ISettlerRole *CSettlers::LoadRole(io::stream::TextReader &stream, int kind)
{
    const SettlerRoleId wanted = static_cast<SettlerRoleId>(kind);
    switch (wanted) {
    case SettlerRoleId::SQUAD_LEADER:
        return game::roles::settlers::CSquadLeaderRole::ReadFromStream(stream);
    case SettlerRoleId::PLANTER:
        break;
    default:
        if (kind < static_cast<int>(SettlerRoleId::CARRIER) || kind > static_cast<int>(SettlerRoleId::HJB))
            break;
        /* the original casts the object to the kind's class at run time (a reference cast: a failure throws
           std::bad_cast). The classes have no runtime type data, so the role's ids are compared; a failure here
           returns null. */
        game::roles::ISettlerRole *const role =
            static_cast<game::roles::ISettlerRole *>(S4R_PersistenceRegistry_ReadObject(&stream));
        if (role == nullptr)
            return nullptr;
        const SettlerRoleId found = static_cast<SettlerRoleId>(role->VirtualRoleId());
        bool fits;
        if (wanted == SettlerRoleId::HJB) /* the HJB role answers with the squad leader's role id */
            fits = role->VirtualTypeId() == CHJBRole::GlobalReturned();
        else if (wanted == SettlerRoleId::SOLDIER) /* and the classes derived from the soldier's */
            fits = game::roles::settlers::CSoldierRole::IsSoldierRoleId(found);
        else
            fits = found == wanted;
        return fits ? role : nullptr;
    }
    /* kind 6 (planter) and every kind outside 1..0x18 */
    if (BBSupportDbgReportF(1, "MapObjects\\Settler\\SettlerMgr.cpp",
                            0x6BF, "Can't load settler role %d", kind) == 1)
        __debugbreak();
    return nullptr;
}

}

/* 0x4563B0 (plain ret) */
game::roles::ISettlerRole *CC_CDECL S4R_CSettlers_LoadRole(io::stream::TextReader *stream, int kind)
{
    game::roles::ISettlerRole *role = game::simulation::CSettlers::LoadRole(*stream, kind);
    S4R_NO_TAIL_JUMP();
    return role;
}
