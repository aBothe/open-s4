/**
 * @file CSettlers_Add.cpp
 * @brief CSettlers::AddSettler (0x4551D0): the settler lookup and add of the settler manager (CSettlers, the object at 0x72C450)
 * @details
 *   Arguments (thiscall, ret 0x14): the cell x and y, the player, the kind and the count. The settler count (the word at +0x18,
 *   `settlerCount`) is raised first; from 0x7FFF on, the add is refused: the original reports "No more settler allowed!"
 *   (0x4F69B0, cdecl, not rebuilt, called at its address) and returns 0. The add returns the settler's id.
 *   Order kept from the original: role (a kind-1 settler in a cell of another player gets a flee role object of 0x2C bytes,
 *   `CFleeRole::Construct`; otherwise `CreateRole` with the first dword of the player record (0x7D19B4 + player * 48) and the kind;
 *   CreateRole is stdcall, ret 8, and the ecx it gets is ignored), id (`CObjectList::AllocId`), settler block (`CSettler::AllocBlock(0x68)`),
 *   `CLookupResult::TakeFrom`, `CSettler::CreateAndPlace` with the role taken from the lookup result, the kind's flags (0x72E0B4)
 *   decide `PlaceSettler` and the count > 0 event 0x14 to the AI (`S4R_CAIMain_Event`), then `CountSettler`. At the end the role
 *   is freed (slot 2 with 1) when the settler did not take it. The original's SEH frame is not reproduced (it has no cleanup of its own).
 *   Checked: checkrets 0 mismatches. The first build of the cell lookup read the table address instead of the pointer stored
 *   there (a crash in the game); fixed. romans1 seed trace: the tick lines 10 to 280 identical with the hook on and off, no crash
 *   (the two runs are timed, so they do not run equally long). dark-test seed trace: 7 of 7 lines identical with the hook on and off.
 */
#include "msvc6.h"
#include "game/simulation/CSettlers.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/TileRecord.hpp"
#include "game/objects/CSettler.hpp"
#include "game/roles/CLookupResult.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/settlers/CFleeRole.hpp"
#include "game/CPlayerManager.hpp"

namespace game::simulation {

namespace {

/* the pointer at 0x681DFC to the cell word table (one uint16 per cell, row-major with the map width): the tile record index of the cell */
/* the player records (48 bytes each, indexed by the player): their first dword is the first argument of CreateRole */
constexpr uintptr_t PLAYER_RECORD_SIZE = 48;
/* the flags byte of each kind (the table CSettler::CreateAndPlace reads at 0x72E0B4) */
constexpr uintptr_t KIND_FLAGS_TABLE = 0x0072E0B4;
/* the limit of the settler count: the add is refused from here on */
constexpr uint16_t SETTLER_LIMIT = 0x7FFF;
/* the kind that gets a flee role object when the cell belongs to another player */
constexpr unsigned KIND_FLEE_ROLE = 1;
/* the size of the flee role object and of the settler object */
constexpr size_t FLEE_ROLE_SIZE = 0x2C;
constexpr size_t SETTLER_SIZE = 0x68;
/* the door role object (CreateDoorSettler, 0x455420) has the same size; its vtable is the DOOR role's (CDoorRole, RoleCatalog 0x15) */
constexpr size_t DOOR_ROLE_SIZE = 0x2C;
constexpr uintptr_t DOOR_ROLE_VTABLE = 0x005C6EA4;
/* the event the AI gets for the count (CAIMain slot 11) */
constexpr int AI_EVENT_SETTLER_ADDED = 0x14;
/* the reporter of the original (cdecl, one argument: the text), not rebuilt */
constexpr uintptr_t REPORT_NO_MORE_SETTLERS = 0x004F69B0;
constexpr const char *TEXT_NO_MORE_SETTLERS = "No more settler allowed!";

/* the owner of the cell (x, y): the cell's tile record, then its owning player (TileRecord::OwningPlayer) */
uint32_t CellOwner(unsigned x, unsigned y)
{
    const uint32_t stride = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint16_t *words = game::map::Landscape::Get().TileIds();
    const uint16_t record = words[y * stride + x];
    return game::map::TileRecord::At(record).OwningPlayer();
}

/* the first dword of the player's record (the first argument of CreateRole in the original) */
uint32_t PlayerRecordDword(unsigned player)
{
    return static_cast<uint32_t>(game::CPlayerManager::Info(player).race);
}

}

/* 0x4551D0 (thiscall, five stack arguments: x, y, the player, the kind, the count; ret 0x14; returns the settler's id or 0) */
uint32_t CSettlers::AddSettler(unsigned x, unsigned y, unsigned player, unsigned kind, int count)
{
    if (settlerCount >= SETTLER_LIMIT) {
        reinterpret_cast<void(CC_CDECL *)(const char *)>(REPORT_NO_MORE_SETTLERS)(TEXT_NO_MORE_SETTLERS);
        return 0;
    }
    settlerCount = static_cast<uint16_t>(settlerCount + 1);

    /* the role: a kind-1 settler in a cell of another player gets a flee role object (CFleeRole::Construct on a 0x2C block),
       otherwise CreateRole with the player's record dword and the kind */
    game::roles::ISettlerRole *role = nullptr;
    if (kind == KIND_FLEE_ROLE && CellOwner(x, y) != player) {
        void *block = game_new(FLEE_ROLE_SIZE);
        if (block != nullptr)
            role = reinterpret_cast<game::roles::settlers::CFleeRole *>(block)->Construct();
    } else {
        role = static_cast<game::roles::ISettlerRole *>(CreateRole(static_cast<int>(PlayerRecordDword(player)), static_cast<int>(kind)));
    }

    /* the lookup result: found is set while the role is set; the settler takes it through TakeFrom */
    game::roles::CLookupResult found;
    found.found = (role != nullptr) ? 1 : 0;
    found.object = role;

    const int id = CObjectList::Instance().AllocId();
    void *block = game::simulation::CSettler::AllocBlock(static_cast<int>(SETTLER_SIZE));

    game::simulation::CSettler *settler = nullptr;
    if (block != nullptr) {
        game::roles::CLookupResult taken;
        taken.TakeFrom(&found);
        settler = reinterpret_cast<game::simulation::CSettler *>(block)->CreateAndPlace(
            x, y, kind, player, taken.found, static_cast<game::roles::ISettlerRole *>(taken.object), id);
    }

    /* the kind's flags: the settler is placed in the census, and a count > 0 tells the AI (the event's player and id) */
    if (*reinterpret_cast<uint8_t *>(KIND_FLAGS_TABLE + kind) != 0) {
        PlaceSettler(settler);
        if (count > 0)
            S4R_CAIMain_Event(game::ai::CAIMain::Current(), AI_EVENT_SETTLER_ADDED, static_cast<int>(player), id, count);
    }

    CountSettler(static_cast<int>(player), static_cast<int>(kind));

    /* the role was not taken by the settler: its slot 2 frees it with flag 1 */
    if (found.found != 0 && found.object != nullptr)
        ((void (CC_THISCALL *)(void *, int))VFUNC(found.object, 2))(found.object, 1);

    return static_cast<uint32_t>(id);
}

/* 0x455420 (thiscall, three stack arguments: x, y, the player; ret 0xC; returns the new settler's id, or 0 when the count has
   reached 0x7FFF). The name is a guess. The factory of a DOOR settler: the count goes up first (refused from 0x7FFF on, with
   the report of AddSettler); a 0x2C block gets the base constructor (ISettlerRole::Construct, 0x4586C0) and the DOOR vtable
   0x5C6EA4 (CDoorRole; no rebuilt constructor of its own); the id comes from CObjectList::AllocId, the settler block from
   CSettler::AllocBlock(0x68). When the block is there, the lookup result is moved (TakeFrom) and CSettler::Create (0x4534D0,
   not AddSettler's CreateAndPlace) takes x, y, the player as the type index, the moved flag and object, and the id. Then the
   role's slot 11 (+0x2C) gets the settler (0 when the block was null; a null role is read as the original does). The role
   is freed (slot 2 with 1) when the lookup result still has its flag and object, as in AddSettler. The original returns the
   id (ebp) at every exit that reaches the end. The original's SEH frame is not reproduced: it has no cleanup of its own. */
uint32_t CSettlers::CreateDoorSettler(unsigned x, unsigned y, unsigned player)
{
    if (settlerCount >= SETTLER_LIMIT) {
        reinterpret_cast<void(CC_CDECL *)(const char *)>(REPORT_NO_MORE_SETTLERS)(TEXT_NO_MORE_SETTLERS);
        return 0;
    }
    settlerCount = static_cast<uint16_t>(settlerCount + 1);

    game::roles::ISettlerRole *role = nullptr;
    void *roleBlock = game_new(DOOR_ROLE_SIZE);
    if (roleBlock != nullptr) {
        role = reinterpret_cast<game::roles::ISettlerRole *>(roleBlock);
        role->Construct();
        *reinterpret_cast<void **>(roleBlock) = reinterpret_cast<void *>(DOOR_ROLE_VTABLE);
    }

    game::roles::CLookupResult found;
    found.found = (role != nullptr) ? 1 : 0;
    found.object = role;

    const int id = CObjectList::Instance().AllocId();
    void *settlerBlock = game::simulation::CSettler::AllocBlock(static_cast<int>(SETTLER_SIZE));

    game::simulation::CSettler *settler = nullptr;
    if (settlerBlock != nullptr) {
        game::roles::CLookupResult taken;
        taken.TakeFrom(&found);
        settler = reinterpret_cast<game::simulation::CSettler *>(settlerBlock)->Create(
            x, y, player, taken.found, static_cast<game::roles::ISettlerRole *>(taken.object), id);
    }

    /* the role's slot 11 (+0x2C) gets the settler, or 0 when there is none */
    ((void (CC_THISCALL *)(void *, void *))VFUNC(role, 11))(role, static_cast<void *>(settler));

    if (found.found != 0 && found.object != nullptr)
        ((void (CC_THISCALL *)(void *, int))VFUNC(found.object, 2))(found.object, 1);

    return static_cast<uint32_t>(id);
}

}

/* the hook entry (thiscall: the settler manager in ecx, the five arguments on the stack; the callee returns with ret 0x14) */
uint32_t CC_THISCALL S4R_CSettlers_AddSettler(game::simulation::CSettlers *self, unsigned x, unsigned y, unsigned player, unsigned kind, int count)
{
    return self->AddSettler(x, y, player, kind, count);
}

/* the hook entry (thiscall, three stack arguments; ret 0xC; see CSettlers::CreateDoorSettler) */
uint32_t CC_THISCALL S4R_CSettlers_CreateDoorSettler(game::simulation::CSettlers *self, unsigned x, unsigned y, unsigned player)
{
    const uint32_t result = self->CreateDoorSettler(x, y, player);
    S4R_NO_TAIL_JUMP();
    return result;
}
