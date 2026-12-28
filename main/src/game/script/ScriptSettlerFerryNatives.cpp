/**
 * @file ScriptSettlerFerryNatives.cpp
 * @brief Lua script command "AddSettlersToFerry" (namespace game::script): 0x47FC10
 * @details
 *   Three integer arguments are read the usual way, in this order: the object id (edi), the kind (ebp), the count (ebx).
 *   The count is raised to 1 when it is below 1.
 *   The vehicle: an id above the last object id (0x778A50, unsigned) or an empty entry gives no object. Otherwise the object
 *   of the id (0x738A4C) is taken when its kind byte is 2 or 4. The object is then cast with __RTDynamicCast (0x5B03B0) from
 *   CVehicle (0x62C198) to the ferry type (0x62A028). The cast runs even without an object, as the original does; a null
 *   result ends the command.
 *   The kind must be 1 to 66 (0x43 exclusive) and its byte in the table 0x72E0B4 must be nonzero; otherwise the command ends.
 *   The owner is the high nibble of the ferry's byte at +0x20. Then, count times, the loop is:
 *     - CJobGate::CanAdd(1, kind) (0x466C10, on the ferry) must be true, else the loop ends;
 *     - CSettlers::AddSettler(1, 1, owner, kind, 0) (0x4551D0, the settler manager at 0x72C450) returns the new object's index;
 *     - CJobGate::Assign(index) (0x466350, on the ferry) must be true, else the loop ends.
 *   The command pushes nothing.
 */

#include "engine/ExeImage.hpp"
#include "s4.h"
#include "msvc6_runtime.hpp"
#include "game/CPlayerManager.hpp"
#include "game/RttiTypes.hpp"
#include "game/jobs/CJobGate.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/objects/TypeByteTable.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/ScriptSettlerFerryNatives.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CSettlers.hpp"

namespace game::script {

namespace {

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C) */
SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

/* the ferry ship type descriptor (0x62A028; the cast target of the command) */
const void *FerryType()
{
    return reinterpret_cast<const void *>(EXE_ADDRESS(0x0062A028u));
}

/* the vehicle of the id: the object of the id when its id is at most the last id and its kind byte is 2 or 4, else null */
game::simulation::ObjectBase *VehicleOfId(uint32_t id)
{
    if (id > static_cast<uint32_t>(game::simulation::CObjectList::LastId())) {
        return nullptr;
    }
    game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
    if (obj == nullptr) {
        return nullptr;
    }
    if (obj->kind == game::simulation::ObjectKind::Vehicle || obj->kind == game::simulation::ObjectKind::VehicleAlt) {
        return obj;
    }
    return nullptr;
}

}

/* 0x47FC10 (cdecl, plain ret; Lua name "AddSettlersToFerry"): see the file header. */
void CC_CDECL S4R_LuaAddSettlersToFerry(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int32_t objectId = ReadIntArgument(holder, 1);
    const int32_t kind = ReadIntArgument(holder, 2);
    const int32_t count = ReadIntArgument(holder, 3);

    const int32_t total = count < 1 ? 1 : count;

    game::simulation::ObjectBase *vehicle = VehicleOfId(static_cast<uint32_t>(objectId));
    const void *ferry = msvc6::RTDynamicCast(vehicle, 0, game::RttiTypes::CVehicle(), FerryType(), 0);
    if (ferry == nullptr) {
        return;
    }
    if (kind < 1 || kind >= 0x43) {
        return;
    }
    if (game::simulation::TypeByteTable::Entries()[kind] == 0) {
        return;
    }

    const uint32_t owner = static_cast<uint32_t>(static_cast<const uint8_t *>(ferry)[0x20]) >> 4;
    game::jobs::CJobGate *gate = reinterpret_cast<game::jobs::CJobGate *>(const_cast<void *>(ferry));
    for (int32_t i = 0; i < total; ++i) {
        if (!gate->CanAdd(1u, static_cast<uint32_t>(kind))) {
            return;
        }
        const uint32_t index = game::simulation::CSettlers::Instance().AddSettler(1u, 1u, owner, static_cast<uint32_t>(kind), 0);
        if (!gate->Assign(index)) {
            return;
        }
    }
}

}
