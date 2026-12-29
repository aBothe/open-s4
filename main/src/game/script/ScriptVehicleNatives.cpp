/**
 * @file ScriptVehicleNatives.cpp
 * @brief Lua script commands about the vehicles and the ferries (namespace game::script): 0x4808A0 "AddVehicle"
 * @details
 *   AddVehicle (0x4808A0) reads seven integer arguments, each with the holder select and the argument check, in this order:
 *     1 x, 2 y, 3 player, 4 kind, 5 sub, 6 slot39Argument, 7 notifyAi.
 *   The placement kind is 5 when kind is 0x406, else kind. Then the tests, in this order, each failing to the push of 0:
 *     - x and y are both below the map size (0x6829A8, unsigned);
 *     - the player is 1 to 8 (unsigned, minus one) with a team above 0 (0x8076DC);
 *     - the placement kind is 1 to 5 (signed);
 *     - util::PointAcceptedForKind (0x46C1F0, stdcall: x, y, placement kind) answers nonzero.
 *   Then AddToOwnerBucket (0x46BD00, thiscall on the pool at 0x731EF8, six stack arguments: x, y, player, kind, sub, 0) returns the
 *   new object id. That id is the result; it is pushed as a number, also when it is 0 or below.
 *   When the id is positive, the object of the id (0x738A4C) gets its virtual slot 39 (thiscall, one argument slot39Argument; ret 4), and
 *   when notifyAi is 1 the AI manager (0x65F01C) gets CallEvent(0x19, player, id, 1) (virtual slot 11).
 */

#include "game/simulation/OwnerTables.hpp"
#include "game/RingStepTable.hpp"
#include "s4.h"
#include "msvc6_runtime.hpp"
#include "game/CPlayerManager.hpp"
#include "game/RttiTypes.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/jobs/CJobGate.hpp"
#include "game/map/HexDistance.hpp"
#include "game/map/NeighbourWalk.hpp"
#include "game/ai/CFlaggedKindCursor.hpp"
#include "game/script/ScriptArgChecks.hpp"
#include "util/CStdCargoCounter.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/simulation/KindHeadTable.hpp"
#include "game/map/Landscape.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/ScriptVehicleNatives.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/simulation/AddToOwnerBucket.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "lua/LuaCore.hpp"
#include "util/PointAcceptedForKind.hpp"
#include "game/objects/CastEntity.hpp"
#include "game/objects/CVehicle.hpp"

namespace game::script {

namespace {

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C) */
SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

/* the object pool of the vehicles (0x731EF8), the `this` of AddToOwnerBucket */
void *VehiclePool()
{
    return static_cast<void *>(&game::simulation::OwnerTables::Instance());
}

}

/* 0x4808A0 (cdecl, plain ret; Lua name "AddVehicle"): see the file header. */
void CC_CDECL S4R_LuaAddVehicle(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int32_t x = ReadIntArgument(holder, 1);
    const int32_t y = ReadIntArgument(holder, 2);
    const int32_t player = ReadIntArgument(holder, 3);
    const int32_t kind = ReadIntArgument(holder, 4);
    const int32_t sub = ReadIntArgument(holder, 5);
    const int32_t slot39Argument = ReadIntArgument(holder, 6);
    const int32_t notifyAi = ReadIntArgument(holder, 7);

    int32_t result = 0;
    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
    const int32_t placementKind = kind == 0x406 ? 5 : kind;

    const bool inside = static_cast<uint32_t>(x) < size && static_cast<uint32_t>(y) < size;
    const bool playerOk = static_cast<uint32_t>(player) - 1u <= 7u && game::CPlayerManager::Team(player) > 0;
    const bool kindOk = placementKind >= 1 && placementKind < 6;
    if (inside && playerOk && kindOk && util::PointAcceptedForKind(static_cast<uint32_t>(x), static_cast<uint32_t>(y),
                                                                  static_cast<uint32_t>(placementKind)) != 0) {
        result = static_cast<int32_t>(game::simulation::AddToOwnerBucket(VehiclePool(), static_cast<uint32_t>(x),
                                                                         static_cast<uint32_t>(y), static_cast<uint32_t>(player),
                                                                         static_cast<uint32_t>(kind), static_cast<uint32_t>(sub), 0u));
        if (result > 0) {
            game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[static_cast<uint32_t>(result)];
            static_cast<game::simulation::CVehicle *>(obj)->VirtualAddByte6B(static_cast<uint32_t>(slot39Argument)); /* slot 39 */
            if (notifyAi == 1) {
                game::ai::CAIMain::Current()->CallEvent(0x19u, player, result, 1);
            }
        }
    }

    holder->Select();
    lua::PushNumber(static_cast<double>(result));
}

namespace {

/* the vehicle of an id for the ferry commands: the object of the id when the id is at most the last id and the object's kind byte
   is 2 or 4 (vehicles), else null */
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

/* 0x480AB0 (cdecl, plain ret; Lua name "AddWheelerToFerry"; two arguments: the object id and the kind). The kind is the placement
   kind 5 when it is 0x406, else the kind. The vehicle of the id is cast to the ferry type (RTDynamicCast, from CVehicle to 0x62A028;
   the cast runs even without a vehicle). The kind must be 4 or 0x406. CJobGate::CanAdd(4, placement kind) on the ferry must pass.
   Then AddToOwnerBucket (0x46BD00, pool 0x731EF8) adds a vehicle with pairA -1, pairB 0, the ferry's owner (high nibble of +0x20),
   counter kind = kind, product kind 0 and weight flag 0; the new id goes to CJobGate::Assign on the ferry (0x466350). Pushes nothing. */
void CC_CDECL S4R_LuaAddWheelerToFerry(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int32_t objectId = ReadIntArgument(holder, 1);
    const int32_t kind = ReadIntArgument(holder, 2);

    const int32_t placementKind = kind == 0x406 ? 5 : kind;
    const void *ferry = game::simulation::CastEntity(VehicleOfId(static_cast<uint32_t>(objectId)), game::RttiTypes::CFerryShip());
    if (ferry == nullptr) {
        return;
    }
    if (kind != 4 && kind != 0x406) {
        return;
    }

    game::jobs::CJobGate *gate = reinterpret_cast<game::jobs::CJobGate *>(const_cast<void *>(ferry));
    const uint32_t owner = static_cast<uint32_t>(static_cast<const uint8_t *>(ferry)[0x20]) >> 4;
    if (!gate->CanAdd(4u, static_cast<uint32_t>(placementKind))) {
        return;
    }
    const uint32_t index = game::simulation::AddToOwnerBucket(VehiclePool(), 0xFFFFFFFFu, 0u, owner, static_cast<uint32_t>(kind), 0u, 0u);
    (void)gate->Assign(index);
}

/* 0x480CD0 (cdecl, plain ret; Lua name "AmountInArea"): see the header. The walk starts at the list head of the kind and player and
   follows each vehicle's next id (+0x2A) while it is nonzero. A walked id whose object is not a vehicle (kind byte 2 or 4) ends the
   walk: the original reads a field of a null object there, which this port does not repeat. */
void CC_CDECL S4R_LuaVehicleAmountInArea(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int32_t player = ReadIntArgument(holder, 1);
    const int32_t kind = ReadIntArgument(holder, 2);
    const int32_t x = ReadIntArgument(holder, 3);
    const int32_t y = ReadIntArgument(holder, 4);
    const int32_t radius = ReadIntArgument(holder, 5);

    int32_t count = 0;
    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
    const bool inside = static_cast<uint32_t>(x) < size && static_cast<uint32_t>(y) < size;
    const bool playerOk = static_cast<uint32_t>(player) - 1u <= 7u && game::CPlayerManager::Team(player) > 0;
    const bool kindOk = kind >= 1 && kind < 6;
    const bool radiusOk = radius >= 0 && radius <= 50;
    if (inside && playerOk && kindOk && radiusOk) {
        uint32_t id = game::simulation::KindHeadTable::Head(static_cast<uint32_t>(kind), static_cast<uint32_t>(player));
        while (id != 0) {
            game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
            if (obj == nullptr || (obj->kind != game::simulation::ObjectKind::Vehicle &&
                                   obj->kind != game::simulation::ObjectKind::VehicleAlt)) {
                break;
            }
            const int32_t dx = static_cast<int32_t>(obj->pos.x) - x;
            const int32_t dy = static_cast<int32_t>(obj->pos.y) - y;
            if (game::map::HexDistance(dx, dy) <= radius) {
                ++count;
            }
            id = obj->nextId;
        }
    }

    holder->Select();
    lua::PushNumber(static_cast<double>(count));
}

/* 0x481280 (cdecl, plain ret; Lua name "KillVehicles"): see the header. */
void CC_CDECL S4R_LuaKillVehicles(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int32_t player = ReadIntArgument(holder, 1);
    const int32_t type = ReadIntArgument(holder, 2);
    const int32_t x = ReadIntArgument(holder, 3);
    const int32_t y = ReadIntArgument(holder, 4);
    const int32_t radius = ReadIntArgument(holder, 5);
    const int32_t hideFlag = ReadIntArgument(holder, 6);

    if (static_cast<uint32_t>(player) - 1u > 7u || game::CPlayerManager::Team(player) <= 0) {
        return;
    }
    if (type < 1 || type >= 6) {
        return;
    }
    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
    if (static_cast<uint32_t>(x) >= size || static_cast<uint32_t>(y) >= size) {
        return;
    }
    if (radius < 0 || radius > 50) {
        return;
    }

    game::map::NeighbourWalk walk = {0, x, y, static_cast<int32_t>(*reinterpret_cast<const uint16_t *>(::game::RingStepTable::Bytes(0x06u) + 4u * static_cast<uint32_t>(radius)))};
    int32_t cellX = 0;
    int32_t cellY = 0;
    while (walk.Step(&cellX, &cellY)) {
        const uint32_t cellIndex = static_cast<uint32_t>(cellY) * size + static_cast<uint32_t>(cellX);
        const uint16_t id = game::map::Landscape::Get().ObjectStore()[cellIndex];
        if (id == 0) {
            continue;
        }
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
        if (obj == nullptr || (obj->kind != game::simulation::ObjectKind::Vehicle &&
                               obj->kind != game::simulation::ObjectKind::VehicleAlt)) {
            continue;
        }
        const uint32_t flags = static_cast<uint32_t>(obj->flags);
        if ((flags & 0x02000000u) == 0) {
            continue;
        }
        if (static_cast<int32_t>(obj->Player()) != player || static_cast<int32_t>(obj->type) != type) {
            continue;
        }
        if (hideFlag == 0) {
            obj->flags = static_cast<game::simulation::ObjectFlags>(flags & ~0x00000100u);
        }
        game::simulation::CMapObjectMgr::Current()->Kill(id, 0);
    }
}

/* 0x481020 (cdecl, plain ret; Lua name "GetFerryCargoInArea"): see the header. */
void CC_CDECL S4R_LuaGetFerryCargoInArea(void)
{
    static const char kFunctionName[] = "Vehicles.GetFerryCargoInArea";
    SLuaHolder *holder = CurrentLuaHolder();
    const uint32_t player = static_cast<uint32_t>(ReadIntArgument(holder, 1));
    const int32_t x = ReadIntArgument(holder, 2);
    const int32_t y = ReadIntArgument(holder, 3);
    const int32_t radius = ReadIntArgument(holder, 4);

    CStdCargoCounter counter;
    counter.ClearAll();

    if (game::script::ScriptArgChecks::PlayerHasTeam(kFunctionName, player) &&
        game::script::ScriptArgChecks::CellInMap(kFunctionName, static_cast<uint32_t>(x), static_cast<uint32_t>(y)) &&
        game::script::ScriptArgChecks::RadiusPositive(kFunctionName, radius)) {
        game::ai::CFlaggedKindCursor cursor = {player, 2u, nullptr};
        game::simulation::ObjectBase *obj = cursor.NextFlagged();
        while (obj != nullptr) {
            const int32_t dx = static_cast<int32_t>(obj->pos.x) - x;
            const int32_t dy = static_cast<int32_t>(obj->pos.y) - y;
            if (game::map::HexDistance(dx, dy) <= radius) {
                /* slot 45: the counter's address goes as the slot's dword */
                static_cast<game::simulation::CVehicle *>(obj)->VirtualSlot45(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&counter)));
            }
            // the walk continues from the cursor's current object, skipping objects without the flags 0x3000000
            for (;;) {
                game::simulation::ObjectBase *cur = cursor.current;
                obj = cur == nullptr ? nullptr : game::simulation::CObjectList::Instance()[cur->nextId];
                cursor.current = obj;
                if (obj == nullptr) {
                    break;
                }
                if ((static_cast<uint32_t>(obj->flags) & 0x03000000u) != 0) {
                    break;
                }
            }
        }
    }

    /* the six pushes of 0x4811A7..0x481218 read counter +0x14, +0x18, +0x1C, +0x20, +0x24, +0x28: the first fild runs before the
       `sub esp,8` at 0x4811AD, and esp stays lowered by 8 until 0x481220, so the later offsets are 4 bytes apart from +0x14 */
    const double values[6] = {
        static_cast<double>(counter.count14), static_cast<double>(counter.count18), static_cast<double>(counter.count1C),
        static_cast<double>(counter.count20), static_cast<double>(counter.count24), static_cast<double>(counter.count28),
    };
    for (double value : values) {
        holder->Select();
        lua::PushNumber(value);
    }
}

}
