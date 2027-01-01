/**
 * @file ScriptFlyingNatives.cpp
 * @brief two Lua script commands about the flying entities (namespace game::script): 0x487320 and 0x4873C0
 * @details
 *   Both select the holder of the script manager (0x7792A0, +0x0C) before each argument check and read (ScriptIntArgument.hpp).
 *   Both are cdecl with a plain ret.
 *
 *   0x487320 (three arguments): the three numbers are read in order and passed to FlyingEntityBuckets::Spawn (0x46F280, rebuilt)
 *   on the list at 0x732BC0 as Spawn(kind 1, lo = argument 1, hi = argument 2, owner = argument 3, flag 1).
 *
 *   0x4873C0 (two arguments): the numbers are read in order. The id is the list's last spawned id (the dword at 0x732BC0), and its
 *   object is taken from the object table (CObjectList) only when the kind byte is 0x40 (ObjectKind::FlyingEntity), else null
 *   (0x46F3B0, a helper that is not rebuilt; the lookup is written here). Then IFlyingEntity::SetTarget(argument 1, argument 2) runs
 *   on that object. The original does not test the object for null: a null object gets the same write to its fields as in the original.
 */

#include "msvc6.h"
#include "game/simulation/ObjectIds.hpp"
#include "game/objects/IFlyingEntity.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/FlyingEntityBuckets.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptFlyingNatives.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/SLuaHolder.hpp"

namespace game::script {

namespace {

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C) */
SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

/* 0x46F3B0 (thiscall with one stack argument, ecx not read; ret 4): the object table entry of the id, or null when its kind byte
   (+0x0A) is not 0x40 (ObjectKind::FlyingEntity). The table is CObjectList (0x738A4C); the id is not range-checked here. */
game::simulation::ObjectBase *FlyingEntityOfId(uint32_t id)
{
    game::simulation::ObjectBase *const object = game::simulation::CObjectList::Instance()[id];
    if (object != nullptr && object->kind == game::simulation::ObjectKind::FlyingEntity) {
        return object;
    }
    return nullptr;
}

}

/* 0x487320 (cdecl, plain ret, three Lua arguments): see the file header */
void CC_CDECL S4R_LuaSpawnFlyingEntity(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int32_t lo = ReadIntArgument(holder, 1);
    const int32_t hi = ReadIntArgument(holder, 2);
    const int32_t owner = ReadIntArgument(holder, 3);
    (void)game::simulation::FlyingEntityBuckets::Instance().Spawn(1, static_cast<uint32_t>(lo), static_cast<uint32_t>(hi), owner, 1);
}

/* 0x4873C0 (cdecl, plain ret, two Lua arguments): see the file header */
void CC_CDECL S4R_LuaSetFlyingTarget(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int32_t x = ReadIntArgument(holder, 1);
    const int32_t y = ReadIntArgument(holder, 2);
    const uint32_t id = game::simulation::FlyingEntityBuckets::Instance().lastSpawnedId;
    game::simulation::IFlyingEntity *const entity =
        reinterpret_cast<game::simulation::IFlyingEntity *>(FlyingEntityOfId(id));
    if (entity != nullptr) /* bug of the original fixed: no null test */
        entity->SetTarget(static_cast<uint32_t>(x), static_cast<uint32_t>(y));
}

}
