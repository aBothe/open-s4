/* CStorageBuildingRole_Keys.cpp - the key work of CStorageBuildingRole (CStorageBuildingRole.hpp): 0x43AA50 (ProduceForNextKey, void)
   and 0x43ACA0 (TakeFirstStateZeroPile, returns the pile id). Both are thiscall members of the storage role. The names are guesses from
   their calls. No caller is found in the image (the addresses are neither stored nor called directly), so ProduceForNextKey keeps no
   result. The original's eax on its exits is the last callee's value; no reader of it is known. 0x49A950 (the sector's slotHead[1] test)
   stays original and is called through a typed pointer. */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CStorageBuildingRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/roles/piles/CTradePileRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/buildings/BuildingFootprint.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ecosector/CEcoSector.hpp"

namespace {

/* 0x49A950 (thiscall, no arguments; ret 0; returns bool): setne of the word slotHead[1] (+0xAC) of the sector. Not rebuilt yet; its name is
   not known. Called through this type with the sector as the object. */
using SectorSlotOneHasEntryFunction = bool (CC_THISCALL *)(void *sector);

}

namespace game {
namespace roles {
namespace buildings {

/* 0x43AA50 (thiscall, no arguments; ret 0; void): the key step. Each early return keeps the state of the earlier steps as the original
   does: CountKeysSet 0, then CountPilesNotStateZero equal to the footprint's pile count, then 0x49A950 of the owner's sector false.
   Then the key moves on (NextKeySet), its byte must be set, one record of the key is popped from the sector (PopV198Word), a pile id for
   the key comes from FindPileIdForKey (virtual slot 14), and the pile's amount plus reservedRoomCount must be below kCapacity. The sector then gets
   ProduceEntry (the popped word, the owner id). Without a pile for the key, the listed piles of state 0 are served one by one instead
   (see the fallback loop at the end). */
void CStorageBuildingRole::ProduceForNextKey()
{
    if (CountKeysSet() == 0)
        return;

    const auto *const footprintRecord = static_cast<const game::buildings::BuildingFootprint *>(footprint);
    if (CountPilesNotStateZero() == footprintRecord->tradePileCount)
        return;

    game::simulation::ObjectBase *owner = game::simulation::CObjectList::Instance()[ownerId];
    if (owner == nullptr || owner->kind != game::simulation::ObjectKind::Building)
        owner = nullptr;
    const uint32_t sectorIndex = static_cast<game::simulation::CBuilding *>(owner)->CellRecordHighWord();
    game::ecosector::CEcoSector *const sector = game::ecosector::CEcoSectorManager::SectorSlot(sectorIndex);

    if (!reinterpret_cast<SectorSlotOneHasEntryFunction>(EXE_ADDRESS(0x0049A950))(sector))
        return;

    /* 0x43ABE0 (NextKeySet, thiscall, one argument; ret 4) moves the key */
    currentKey = NextKeySet(currentKey);
    if (keyStates[currentKey] == 0)
        return;

    /* 0x49AAA0 (PopV198Word, thiscall, one argument; ret 4): the last word of the key's record */
    const uint32_t poppedWord = sector->PopV198Word(static_cast<uint32_t>(currentKey));
    if (poppedWord == 0)
        return;

    /* FindPileIdForKey (vtable slot 14, 0x43A6F0): the only body of that slot for CStorageBuildingRole, no subclass */
    const uint32_t pileId = FindPileIdForKey(currentKey);
    if (pileId != 0) {
        game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[pileId];
        game::simulation::CPile *pile = nullptr;
        if (object != nullptr && object->kind == game::simulation::ObjectKind::Pile)
            pile = static_cast<game::simulation::CPile *>(object);

        /* the amount of the pile (its slot 10 value, GetAmountByte) must not be the full capacity; a null pile faults here, as the original does */
        if (static_cast<int32_t>(pile->GetAmountByte()) == game::simulation::CPile::kCapacity)
            return;
        const int32_t amountPlusByte47 = static_cast<int32_t>(pile->GetAmountByte()) + static_cast<int32_t>(pile->reservedRoomCount);
        if (amountPlusByte47 >= game::simulation::CPile::kCapacity)
            return;

        /* 0x49B780 (ProduceEntry, thiscall on the sector, two arguments: the popped word, the owner id; ret 8; bool in al) */
        sector->ProduceEntry(poppedWord, static_cast<uint32_t>(ownerId));
        return;
    }

    /* no pile for the key (the original jumps to 0x43AB5B here): every listed pile whose state is 0 gets the key as its kind, SetState(1),
       the produce step with the popped word and the owner id, and the logic update (RegisterForLogicUpdate, 1). The count is read on each pass. */
    for (int32_t i = 0; i < footprintRecord->tradePileCount; ++i) {
        game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[ids[i]];
        if (object == nullptr || object->kind != game::simulation::ObjectKind::Pile)
            object = nullptr;
        game::simulation::CPile *const pile = static_cast<game::simulation::CPile *>(object);
        auto *const role = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        if (role->State() != 0)
            continue;
        pile->pileKind = static_cast<uint8_t>(currentKey);
        role->SetState(1);
        sector->ProduceEntry(poppedWord, static_cast<uint32_t>(ownerId));
        pile->RegisterForLogicUpdate(1);
    }
}

/* 0x43ACA0 (thiscall, one stack argument: the kind; ret 4; returns eax: the id of the first listed pile whose state is 0, else 0). The
   pile (kind 0x10, else null) gets SetState(2) on its trade role and its kind (+0x44) takes the low byte of kind. The scan is the one of
   FindIdWithStateZero (the footprint count is signed, read on every pass). */
uint32_t CStorageBuildingRole::TakeFirstStateZeroPile(uint8_t kind)
{
    const auto *const footprintRecord = static_cast<const game::buildings::BuildingFootprint *>(footprint);
    for (int32_t i = 0; i < footprintRecord->tradePileCount; ++i) {
        game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[ids[i]];
        if (object == nullptr || object->kind != game::simulation::ObjectKind::Pile)
            object = nullptr;
        game::simulation::CPile *const pile = static_cast<game::simulation::CPile *>(object);
        auto *const role = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        if (role->State() != 0)
            continue;
        role->SetState(2);
        pile->pileKind = kind;
        return ids[i];
    }
    return 0;
}

}
}
}

/* 0x43AA50 (thiscall, no arguments; ret 0): the thunk of CStorageBuildingRole::ProduceForNextKey */
void CC_THISCALL S4R_CStorageBuildingRole_ProduceForNextKey(game::roles::buildings::CStorageBuildingRole *self)
{
    self->ProduceForNextKey();
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0 of this function */
}

/* 0x43ACA0 (thiscall, one stack argument: the kind; ret 4): the thunk of CStorageBuildingRole::TakeFirstStateZeroPile */
uint32_t CC_THISCALL S4R_CStorageBuildingRole_TakeFirstStateZeroPile(game::roles::buildings::CStorageBuildingRole *self, uint8_t kind)
{
    const uint32_t result = self->TakeFirstStateZeroPile(kind);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
