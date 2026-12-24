/*
 * CSettlers_LoadRole.cpp - CSettlers::LoadRole (0x4563B0, cdecl): the settler role of a kind read from a stream. The
 * squad leader has its own reader (0x45D2E0, not rebuilt: it reads through 0x4089C0 and casts to CSquadLeaderRole).
 */
#include "s4.h"
#include "game/simulation/CSettlers.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/RttiTypes.hpp"
#include "msvc6_runtime.hpp"
#include "BBSupportImports.h"

namespace game::simulation {

using game::roles::SettlerRoleId;

game::roles::ISettlerRole *CSettlers::LoadRole(msvc6::IStream &stream, int kind)
{
    const void *type = nullptr;
    switch (static_cast<SettlerRoleId>(kind)) {
    case SettlerRoleId::CARRIER:         type = RttiTypes::CCarrierRole(); break;
    case SettlerRoleId::DIGGER:          type = RttiTypes::CDiggerRole(); break;
    case SettlerRoleId::BUILDER:         type = RttiTypes::CBuilderRole(); break;
    case SettlerRoleId::HOUSE_WORKER:    type = RttiTypes::CHouseWorkerRole(); break;
    case SettlerRoleId::FREE_WORKER:     type = RttiTypes::CFreeWorkerRole(); break;
    case SettlerRoleId::SOLDIER:         type = RttiTypes::CSoldierRole(); break;
    case SettlerRoleId::HUNTER:          type = RttiTypes::CHunterRole(); break;
    case SettlerRoleId::PRIEST:          type = RttiTypes::CPriestRole(); break;
    case SettlerRoleId::SABOTEUR:        type = RttiTypes::CSaboteurRole(); break;
    case SettlerRoleId::PIONEER:         type = RttiTypes::CPioneerRole(); break;
    case SettlerRoleId::GEOLOGIST:       type = RttiTypes::CGeologistRole(); break;
    case SettlerRoleId::GARDENER:        type = RttiTypes::CGardenerRole(); break;
    case SettlerRoleId::DARK_GARDENER:   type = RttiTypes::CDarkGardenerRole(); break;
    case SettlerRoleId::MUSHROOM_FARMER: type = RttiTypes::CMushroomFarmerRole(); break;
    case SettlerRoleId::SHAMAN:          type = RttiTypes::CShamanRole(); break;
    case SettlerRoleId::SLAVE:           type = RttiTypes::CSlaveRole(); break;
    case SettlerRoleId::FLEE:            type = RttiTypes::CFleeRole(); break;
    case SettlerRoleId::THIEF:           type = RttiTypes::CThiefRole(); break;
    case SettlerRoleId::DONKEY:          type = RttiTypes::CDonkeyRole(); break;
    case SettlerRoleId::DOOR:            type = RttiTypes::CDoorRole(); break;
    case SettlerRoleId::TOWER_SOLDIER:   type = RttiTypes::CTowerSoldier(); break;
    case SettlerRoleId::HJB:             type = RttiTypes::CHJBRole(); break;
    case SettlerRoleId::SQUAD_LEADER: {
        using LoadSquadLeaderFn = game::roles::ISettlerRole *(CC_CDECL *)(msvc6::IStream *);
        return reinterpret_cast<LoadSquadLeaderFn>(0x0045D2E0)(&stream);
    }
    default:
        /* kind 6 (planter) and every kind outside 1..0x18 */
        if (BBSupportDbgReportF(1, "D:\\Src\\SOURCESAFE\\SETTLERS4PROJECT\\S4_MAIN\\MapObjects\\Settler\\SettlerMgr.cpp",
                                0x6BF, "Can't load settler role %d", kind) == 1)
            __debugbreak();
        return nullptr;
    }
    /* a reference cast: a failure throws std::bad_cast */
    return static_cast<game::roles::ISettlerRole *>(
        msvc6::RTDynamicCast(S4R_PersistenceRegistry_ReadObject(&stream), 0, RttiTypes::CPersistence(), type, 1));
}

}

/* 0x4563B0 (plain ret) */
game::roles::ISettlerRole *CC_CDECL S4R_CSettlers_LoadRole(msvc6::IStream *stream, int kind)
{
    game::roles::ISettlerRole *role = game::simulation::CSettlers::LoadRole(*stream, kind);
    S4R_NO_TAIL_JUMP();
    return role;
}
