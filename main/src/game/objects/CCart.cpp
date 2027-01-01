/**
 * @file CCart.cpp
 * @brief CCart (RTTI, vtable 0x5C9B78; the object is 0x140 bytes, built by 0x45F860 in 0x46C135)
 * @details
 *   `CCart.hpp` holds the class. The garrison plan methods 0x4623A0, 0x462480, 0x4624E0, 0x462560 and the garrison slot
 *   methods 0x461DF0, 0x462010, 0x462C20, 0x462C50 are rebuilt here; the names of the last ones are guesses.
 *   TakeDamage (0x461220, virtual slot 8): the byte at +0xD4 set calls ObjectBase::SubHealth (0x4728D0, rebuilt).
 *   Clear: the predicate HasWork (0x461870, rebuilt), then ReleaseCargo (0x460AF0, rebuilt: the release when the
 *   predicate is true) and the notify 0x461930 (Notify, rebuilt: it drives the cart's state with the objects of the ids
 *   at +0x130 and +0x134 and calls 0x43D230, 0x43C630, 0x461B30 and others, all rebuilt). The flags at +0x14 lose the
 *   bits 0x30000 (`& 0xFFFCFFFF`) when the predicate is false.
 *   Helpers of the notify: ReleaseIfWork (0x460AD0), RefreshSectorLink (0x460B60), ReleaseObjectB (0x461A20),
 *   NotifyBuildings (0x461A80) and ApplyObjectA (0x461B30).
 *   The goods slots (six 0xC-byte records at +0xE0: kind, count, spare) and their helpers: CountGoods (0x461620),
 *   AddGoods (0x461650), RemoveGoods (0x461730), CanAcceptGoods (0x4617A0), CountRoomFor (0x4617E0),
 *   EmptyGoodsCapacity (0x461820), AllGoodsSlotsFull (0x461840). The wrapper ReleaseGarrisonAndPlans (0x461600) calls
 *   ReleaseGarrison and DepositGarrisonPlans and returns true. AddGoods and RemoveGoods set or clear the bits 0x30000 of
 *   field14 by the predicate, and call the object's vtable slot 37 (0x94) with the argument 1 when a bit of 0x600
 *   (AddGoods) or 0x200 (RemoveGoods) is set; the slot's meaning is not known. The byte at +0x13D is read by AddGoods only.
 *   Small accessors of the cart's state: SetObjectIdA (0x461910), GetObjectIdA (0x461920), SetObjectIdB (0x461A00),
 *   GetObjectIdB (0x461A10), SetPending138 (0x461B80), GetPending138 (0x461BB0), SetFlag128 (0x461BC0), SetFlag12A
 *   (0x461BD0).
 *   ReleaseGarrison (0x462140, thiscall, ret 0; a name by its behaviour, the callers are ReleaseCargo and
 *   ReleaseGarrisonAndPlans): for each garrison slot (the list is read again at every step), the entity of the slot's id
 *   (CObjectList) gets tasks through its vtable slot 20 (0x50). A flagged slot gets two tasks (types 0x19
 *   and 0x11 / sub 0xD) one hex step from the cart (the step table 0x66E70C, index (heading + 3) % 6). An unflagged slot
 *   gets one task of type 9 with the cart's id; when the entity's word0C is 1 it is pushed to its eco sector (slot 1, the
 *   sector table 0x7798A4) or, when the cell's sector is 0, its id is released (CMapObjectMgr::ReleaseId 0x455550). The
 *   slot list is emptied at the end (the copy 0x4632A0 of an empty range, then last = first).
 *   DepositGarrisonPlans (0x4625E0, thiscall, ret 0, returns true): each plan with arrivedCount and a count places its goods
 *   around the cart (CPileManager::DepositNear, 0x41B6F0, rebuilt; chunks of up to eight). The count is zeroed, the plan
 *   list is emptied, and the flag bits 0xFFFCFFFF of field14 are kept (the same mask as TakeDamage).
 *   ServeGarrisonPlans (0x4623A0, bool, called by Step) and AnnounceDelivery (0x462480, virtual slot 30, two arguments,
 *   adds to a plan's announcedCount). Names are guesses.
 *   Step (0x460DF0, thiscall, ret 0; virtual slot 36): sets the byte +0xD5 from the cell's eco sector owner (byte +0x20
 *   >> 4), calls slot 43 and, with field14 bit 0x600, slot 37 with 1; then the kind arms (0x11, 0x1B, others) as CCart.hpp
 *   describes.
 *   ClearStateFlags (0x462C00, virtual slot 44): clears field14 bits 0x4400 (when 0x400 is set) or 0x2000. The name is a guess.
 *   ReleaseAndNotifyBuilding (0x462970, thiscall, no arguments, ret 0; a name guess): when objectIdB (+0x134) names a
 *   building (kind 8), 0x43C6B0 (RemoveKindPair, KeyPairList.cpp) is called with the cart's id and kind 2. Then
 *   ReleaseFlaggedRecords (0x462CA0) when bit 0x8000 of field14 is set, otherwise ReleaseCargo (0x460AF0). Then the
 *   original 0x46E0D0 (OwnerNotify.cpp's NotifyOwnerObject) with the cart; that call is kept as the original. 0x43C6B0
 *   is thiscall (ret 8): its this is the building's +0x58 value, which the original loads into ecx; the call here passes
 *   it as this.
 *   Bugs of the original kept: the notify helpers read the role of a building (+0x58) and the word at +0x4C of the object
 *   of an id without a check, so an id that is not a building crashes there, as the original does (not reached in a test).
 *   A null entity (object id 0) is dereferenced as the original does.
 *   Still original: the boundary calls 0x43D230, 0x43C630, 0x43C670, 0x43CFC0 (the role tasks) and 0x46AB60 DepositGarrisonPlans (0x4625E0).
 *   The garrison list is filled by the original (0x462D50, from the constructor). The EH frame of ReleaseGarrison
 *   (handler 0x5B3D88) is not reproduced; its cleanups only store the task vtable, so the rebuilt function has no frame.
 *   Verification: checkrets 0 mismatches (the goods rows: romans1 seed trace identical with the ten new hooks left out,
 *   6 of 6 lines). The Romans 1 seed trace is identical with both notify hooks left out. A temporary log showed no hit
 *   for ReleaseGarrison in Romans 1 and dark-test (5 to 8 s); DepositGarrisonPlans, the goods functions and the predicate
 *   were not logged in any test run, so they are verified by reading and checkrets only. The ReleaseAndNotifyBuilding
 *   building branch may not run in romans1.
 */
#include "game/objects/CSettler.hpp"
#include "game/movement/CWalking.hpp"
#include "game/CellOffsetTable.hpp"
#include "game/cheats/NonOriginalCheatsFlag.hpp"
#include "game/cheats/ChatCheats.hpp"
#include "game/map/TileRecord.hpp"
#include "game/objects/CPile.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/HexDistance.hpp"
#include "game/roles/settlers/CDonkeyRole.hpp"
#include "game/roles/buildings/CMilitaryBuildingRole.hpp"
#include "game/info/CVehicleLoadInfo.hpp"
#include "msvc6.h"
#include "game/objects/DrawRecord.hpp"
#include "game/CGameClock.hpp"
#include "game/objects/CCart.hpp"
#include "game/GoodKind.hpp"
#include "game/objects/SettlerKind.hpp"
#include "game/objects/CShip.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/objects/CWheeler.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "UnwindGuard.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/EntityConstants.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/simulation/CPileManager.hpp"
#include "resources/CGfxManager.hpp"
#include "game/map/MapPosition.hpp"
#include "game/RecordListRelease.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/objects/CartGoodsSlot.hpp"
#include "game/tasks/KeyPairList.hpp"
#include "game/tasks/ObjectTaskDispatch.hpp"
#include "game/simulation/OwnerNotify.hpp"
#include "CInputProcessor.hpp"
#include "util/BlockPool.hpp"
#include "game/objects/ObjectIdList.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ecosector/CEcoManager.hpp"
#include "game/CPlayerManager.hpp"
#include "game/CTextMsgHandler.hpp"
#include "engine/IEventEngine.hpp"
#include "game/simulation/NearestObject.hpp"
#include "game/CGroupMgr.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/objects/CastEntity.hpp"

using game::tasks::EntityTaskType;
using game::simulation::ObjectFlags;
using game::tasks::CEntityEvent;
using game::tasks::CEntityTask;

namespace game::simulation {

/* the original functions outside the cart that the state helpers call (not rebuilt): the role of a building (its pointer at +0x58) gets
   a task with the cart's id and the value 3 (0x43D230, 0x43C630, 0x43C670; ret 8), or the same with a third argument (0x43CFC0, ret 0xC);
   the cart's own PostPositionEvent (0x46AB60) is rebuilt in this file. */

/* the map width in cells (a dword in the original; the cell index is width * y + x) */

/* the cell's record index (the eco sector's slot index table, 0x681DFC, one word per cell) and the tile records (their ecoSector) and the sector table (0x7798A4) */


/* 0x461220 (thiscall, one argument: the amount; ret 4). Virtual slot 8. */
void CCart::TakeDamage(int amount)
{
#if S4R_NON_ORIGINAL_CHEATS
    /* not in the original (the cheat "!god"): without isFoundationCart a hit does not reach SubHealth, but releases the cargo */
    if (game::cheats::ChatCheats::HasGodMode(*this))
        return;
#endif
    if (isFoundationCart) {
        ObjectBase::SubHealth(amount);
        return;
    }
    if (HasWork()) {
        ReleaseCargo();
        this->RemoveFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
        Notify();
    } else {
        this->RemoveFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
    }
}

/* 0x461620 (thiscall, one argument: the kind; ret 4): the sum of the counts of that kind. */
int CCart::CountGoods(int kind) const
{
    int total = 0;
    for (unsigned i = 0; i < kGoodsSlotCount; i++) {
        if (goods[i].kind == kind)
            total += goods[i].count;
    }
    return total;
}

/* 0x461650 (thiscall, two arguments; ret 8): the first pass fills the slots of the kind (room = 8 - count, the take is the smaller
   of the room and the amount, a full slot is skipped); the second pass gives the amount to the empty slots (take up to eight, the
   kind is stored, the flag bits are set when the count is positive). Then the flags follow the predicate (see the code). */
int CCart::AddGoods(int kind, int amount)
{
    for (unsigned i = 0; i < kGoodsSlotCount; i++) {
        CartGoodsSlot &slot = goods[i];
        if (slot.kind != kind)
            continue;
        const int room = kGoodsSlotCapacity - slot.count;
        if (room == 0)
            continue;
        const int take = (room < amount) ? room : amount;
        slot.count += take;
        amount -= take;
    }
    if (amount != 0) {
        for (unsigned i = 0; i < kGoodsSlotCount; i++) {
            CartGoodsSlot &slot = goods[i];
            if (slot.kind != 0 || amount == 0)
                continue;
            const int take = (amount > kGoodsSlotCapacity) ? kGoodsSlotCapacity : amount;
            slot.count += take;
            slot.kind = kind;
            if (slot.count > 0)
                this->AddFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
            amount -= take;
        }
    }
    if (this->HasFlag(ObjectFlags::Selected | ObjectFlags::SelectedAux)) /* test ah, 6 */
        VirtualSlot37(1);
    if (HasWork() && flag13D == 0) {
        this->AddFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
    } else {
        this->RemoveFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
    }
    return amount;
}

/* 0x461730 (thiscall, two arguments; ret 8): each slot of the kind gives up min(count, amount); a slot that becomes empty loses its
   kind. Then the flags follow the predicate: a false predicate clears the bits 0x30000. */
int CCart::RemoveGoods(int kind, int amount)
{
    for (unsigned i = 0; i < kGoodsSlotCount; i++) {
        CartGoodsSlot &slot = goods[i];
        if (slot.kind != kind)
            continue;
        const int take = (slot.count < amount) ? slot.count : amount;
        slot.count -= take;
        if (slot.count == 0)
            slot.kind = 0;
        amount -= take;
    }
    if (this->HasFlag(ObjectFlags::Selected)) /* test ah, 2 */
        VirtualSlot37(1);
    if (!HasWork())
        this->RemoveFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
    return amount;
}

/* 0x4617A0 (thiscall, one argument: the kind; ret 4): an empty slot, or a slot of the kind with room, in slot order. */
bool CCart::CanAcceptGoods(int kind) const
{
    for (unsigned i = 0; i < kGoodsSlotCount; i++) {
        if (goods[i].kind == 0)
            return true;
        if (goods[i].kind == kind && kGoodsSlotCapacity - goods[i].count > 0)
            return true;
    }
    return false;
}

/* 0x4617E0 (thiscall, one argument: the kind; ret 4): the room of the slots of the kind that are not full. */
int CCart::CountRoomFor(int kind) const
{
    int total = 0;
    for (unsigned i = 0; i < kGoodsSlotCount; i++) {
        if (goods[i].kind != kind)
            continue;
        const int room = kGoodsSlotCapacity - goods[i].count;
        if (room > 0)
            total += room;
    }
    return total;
}

/* 0x461820 (thiscall, no arguments; ret 0): eight for each empty slot. */
int CCart::EmptyGoodsCapacity() const
{
    int total = 0;
    for (unsigned i = 0; i < kGoodsSlotCount; i++) {
        if (goods[i].kind == 0)
            total += kGoodsSlotCapacity;
    }
    return total;
}

/* 0x461840 (thiscall, no arguments; ret 0): true when every slot has a kind and a count of eight or more. */
bool CCart::AllGoodsSlotsFull() const
{
    for (unsigned i = 0; i < kGoodsSlotCount; i++) {
        if (goods[i].kind == 0)
            return false;
        if (kGoodsSlotCapacity - goods[i].count > 0)
            return false;
    }
    return true;
}

/* 0x461870 (thiscall, no arguments; ret 0): the predicate. Goods in any slot; then the garrison plans (arrivedCount signed and positive,
   the first one found ends the search); then the garrison slots (the byte at +4, the first non-zero one ends it). The returned
   byte is the value found (1 for goods or a plan). */
uint8_t CCart::HasWork() const
{
    uint8_t found = 0;
    for (unsigned i = 0; i < kGoodsSlotCount && found == 0; i++) {
        if (goods[i].count != 0)
            found = 1;
    }
    if (garrisonPlans.first != nullptr) {
        const unsigned planCount = garrisonPlans.Size();
        for (unsigned i = 0; i < planCount && found == 0; i++)
            found = ((int32_t)garrisonPlans.first[i].arrivedCount > 0) ? 1 : 0;
    }
    if (garrisonSlots.first != nullptr) {
        const unsigned slotCount = garrisonSlots.Size();
        for (unsigned i = 0; i < slotCount && found == 0; i++)
            found = garrisonSlots.first[i].isLocked;
    }
    return found;
}

/* 0x462480 (thiscall, two arguments: the kind, then the amount; ret 8; virtual slot 30 of 0x5C9B78). The list's first is read once
   at entry; the count (last - that first) and the element (first + index * 0x14) are re-read at each index, as the original does.
   The first plan whose goodsKind is the kind gets the amount added to announcedCount, and the walk ends there. Nothing when no plan matches.
   The name is a guess. */
void CCart::AnnounceDelivery(uint32_t kind, uint32_t amount)
{
    game::garrison::CGarrisonPlan *entry = garrisonPlans.first;
    if (entry == nullptr)
        return;
    for (uint32_t i = 0;; i++) {
        const int32_t count = static_cast<int32_t>(reinterpret_cast<const uint8_t *>(garrisonPlans.last)
                                                   - reinterpret_cast<const uint8_t *>(entry)) / 20;
        if (i >= static_cast<uint32_t>(count))
            return;
        game::garrison::CGarrisonPlan *plan = &garrisonPlans.first[i];
        if (plan->goodsKind == kind) {
            plan->announcedCount += amount;
            return;
        }
    }
}

/* 0x462560 (thiscall, two arguments: the kind, then the amount; ret 8; virtual slot 34 of 0x5C9B78). The walk is that of
   AnnounceDelivery. For the first plan whose goodsKind is the kind, the amount is taken from announcedCount and from the byte +0xD6, then the
   virtual slot 37 is called with 1. Nothing when no plan matches. The name is a guess. */
void CCart::CancelDelivery(uint32_t kind, uint32_t amount)
{
    game::garrison::CGarrisonPlan *entry = garrisonPlans.first;
    if (entry == nullptr)
        return;
    for (uint32_t i = 0;; i++) {
        const int32_t count = static_cast<int32_t>(reinterpret_cast<const uint8_t *>(garrisonPlans.last)
                                                   - reinterpret_cast<const uint8_t *>(entry)) / 20;
        if (i >= static_cast<uint32_t>(count))
            return;
        game::garrison::CGarrisonPlan *plan = &garrisonPlans.first[i];
        if (plan->goodsKind == kind) {
            plan->announcedCount -= amount;
            arrivedGoodsTotal = static_cast<uint8_t>(arrivedGoodsTotal - amount);
            VirtualSlot37(1u);
            return;
        }
    }
}

/* 0x4624E0 (thiscall, two arguments: the kind, then the amount; ret 8; virtual slot 33 of 0x5C9B78). The walk is that of
   AnnounceDelivery. For the first plan whose goodsKind is the kind: when arrivedCount is not above requiredCount (signed), the amount is added to
   arrivedCount and to the byte +0xD6; then the virtual slot 37 is called with 1, in either case. Nothing when no plan matches. The name
   is a guess. */
void CCart::ReceiveGoods(uint32_t kind, uint32_t amount)
{
    game::garrison::CGarrisonPlan *entry = garrisonPlans.first;
    if (entry == nullptr)
        return;
    for (uint32_t i = 0;; i++) {
        const int32_t count = static_cast<int32_t>(reinterpret_cast<const uint8_t *>(garrisonPlans.last)
                                                   - reinterpret_cast<const uint8_t *>(entry)) / 20;
        if (i >= static_cast<uint32_t>(count))
            return;
        game::garrison::CGarrisonPlan *plan = &garrisonPlans.first[i];
        if (plan->goodsKind == kind) {
            if (static_cast<int32_t>(plan->arrivedCount) <= static_cast<int32_t>(plan->requiredCount)) {
                plan->arrivedCount += amount;
                arrivedGoodsTotal = static_cast<uint8_t>(arrivedGoodsTotal + amount);
            }
            VirtualSlot37(1u);
            return;
        }
    }
}

/* 0x461F50 (thiscall, one argument: the object id; ret 4). Walks the garrison slots (garrisonSlots, the 0x10-byte records from
   +0xB4): true when a record has the id at +8 and the value 0x2F at +0xC. The name is a guess. */
bool CCart::HasPioneerSlot(uint32_t id)
{
    const game::garrison::CGarrisonSlot *entry = garrisonSlots.first;
    if (entry == nullptr)
        return false;
    for (uint32_t i = 0;; i++) {
        const int32_t count = static_cast<int32_t>(reinterpret_cast<const uint8_t *>(garrisonSlots.last)
                                                   - reinterpret_cast<const uint8_t *>(entry)) / 16;
        if (i >= static_cast<uint32_t>(count))
            return false;
        const game::garrison::CGarrisonSlot &slot = garrisonSlots.first[i];
        if (slot.objectId == id && slot.objectType == static_cast<uint32_t>(SettlerKind::Pioneer))
            return true;
    }
}

/* 0x461FA0 (thiscall, one argument: the object id; ret 4). The same walk as HasPioneerSlot: true when a garrison slot
   has the id at +8 and the value 1 at +0xC. The name is a guess. */
bool CCart::HasCarrierSlot(uint32_t id)
{
    const game::garrison::CGarrisonSlot *entry = garrisonSlots.first;
    if (entry == nullptr)
        return false;
    for (uint32_t i = 0;; i++) {
        const int32_t count = static_cast<int32_t>(reinterpret_cast<const uint8_t *>(garrisonSlots.last)
                                                   - reinterpret_cast<const uint8_t *>(entry)) / 16;
        if (i >= static_cast<uint32_t>(count))
            return false;
        const game::garrison::CGarrisonSlot &slot = garrisonSlots.first[i];
        if (slot.objectId == id && slot.objectType == static_cast<uint32_t>(SettlerKind::Carrier))
            return true;
    }
}

/* 0x4620D0 (thiscall, one argument: the object id; ret 4). Finds the first garrison slot with the id at +8: true when its word0 is
   not 0 and its flag byte at +4 is 0. False otherwise, and false when no slot has the id. The name is a guess. */
bool CCart::HasRemovableGarrisonSlot(uint32_t id)
{
    const game::garrison::CGarrisonSlot *entry = garrisonSlots.first;
    if (entry == nullptr)
        return false;
    for (uint32_t i = 0;; i++) {
        const int32_t count = static_cast<int32_t>(reinterpret_cast<const uint8_t *>(garrisonSlots.last)
                                                   - reinterpret_cast<const uint8_t *>(entry)) / 16;
        if (i >= static_cast<uint32_t>(count))
            return false;
        const game::garrison::CGarrisonSlot &slot = garrisonSlots.first[i];
        if (slot.objectId == id)
            return slot.word0 != 0 && slot.isLocked == 0;
    }
}

/* 0x462010 (thiscall, one argument: the object id; ret 4). The garrison slot release. When HasRemovableGarrisonSlot(id) holds:
   pioneersWanted is incremented when HasPioneerSlot(id), carriersWanted when HasCarrierSlot(id); then the first slot with the id
   is removed (the slots after it move down one, and last moves back one record). Then 0x469D90 is called in both cases (a ret 4
   stub: S4R_CVehicle_NoOpSlot31). The name is a guess. */
void CCart::ReleaseGarrisonSlot(uint32_t id)
{
    if (HasRemovableGarrisonSlot(id)) {
        if (HasPioneerSlot(id))
            pioneersWanted++;
        if (HasCarrierSlot(id))
            carriersWanted++;
        game::garrison::CGarrisonSlot *end = garrisonSlots.last;
        for (game::garrison::CGarrisonSlot *cur = garrisonSlots.first; cur < end; ++cur) {
            if (cur->objectId == id) {
                game::garrison::CGarrisonSlot *dst = cur;
                for (game::garrison::CGarrisonSlot *src = cur + 1; src != end; ++src, ++dst)
                    *dst = *src;
                garrisonSlots.last = end - 1;
                break;
            }
        }
    }
    NoOpSlot31(id);
}

/* 0x461DF0 (thiscall, one argument: the object id; ret 4). The garrison slot lock; see CCart.hpp. The name is a guess. */
void CCart::LockGarrisonSlot(uint32_t id)
{
    if (isFoundationCart != 0) {
        for (unsigned i = 0; garrisonSlots.first != nullptr && i < garrisonSlots.Size(); ++i) {
            game::garrison::CGarrisonSlot &slot = garrisonSlots.first[i];
            if (slot.objectId == 0 || slot.objectId != id)
                continue;
            slot.isLocked = 1;
            if (HasPioneerSlot(id))
                pioneersInside++;
            if (HasCarrierSlot(id))
                carriersInside++;

            game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
            S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(obj)); /* 0x526040 */
            game::map::Landscape::Get().CellWords()[obj->CellIndex()] = 0;
            obj->AddFlag(ObjectFlags::Held);
            if (HasCarrierSlot(obj->id)) {
                const uint16_t sector = ::game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[CellIndex()]).EcoSector();
                if (sector == 0)
                    return; /* the original jumps past the stub here */
                game::ecosector::CEcoSector *eco = game::ecosector::CEcoSectorManager::Instance().slots[sector];
                if (eco != nullptr)
                    eco->AddToWord24(static_cast<int>(obj->type), -1); /* 0x49A910 */
            }
            if (obj->HasFlag(ObjectFlags::Selected))
                game::CInputProcessor::Instance().RemoveId(static_cast<int>(obj->id));
            idList.RemoveIdAndNotify(id);
            VirtualSlot37(1);
        }
    }
    NoOpSlot32(id);
}

/* 0x462C20 (thiscall, one argument: the packed position; ret 4). See CCart.hpp. The name is a guess. */
void CCart::MoveTo(uint32_t packed)
{
    pos = game::map::MapPosition(static_cast<int>(packed));
    MarkCellAndNeighbours(packed);
    S4R_CWalking_Reregister(reinterpret_cast<game::movement::CWalking *>(this)); /* 0x526010: CWalking::Reregister, called on the cart as the original does */
    this->RemoveFlag(ObjectFlags::Held);
    this->AddFlag(ObjectFlags::Visible | ObjectFlags::Selectable);
}

/* 0x46E530 (thiscall, one argument: the packed position; ret 4). See CCart.hpp. The name is a guess. */
void CCart::MarkCellAndNeighbours(uint32_t packed)
{
    const int32_t width = game::map::Landscape::Get().Size();
    const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const int32_t index = y * width + x;
    game::map::Landscape::Get().CellWords()[index] = static_cast<uint16_t>(id);
    for (int32_t k = 0; k < 6; ++k)
        game::map::Landscape::Get().CellWords()[index + game::movement::WalkTables::NearOffsets()[k]] = static_cast<uint16_t>(k + 1);
}

/* not in the original */
bool CCart::IsWithinMountRange(game::map::MapPosition settler, game::map::MapPosition goal) const
{
    return isFoundationCart != 0
        && game::map::HexDistance(goal.X() - pos.X(), goal.Y() - pos.Y()) <= kMountCellRange
        && game::map::HexDistance(settler.X() - pos.X(), settler.Y() - pos.Y()) <= kMountRange;
}

/* 0x46E590 (thiscall, one argument: the packed position; ret 4; CCart vtable slot 50). Clears the cell id word at y * width + x and
   then the six neighbour cells (the offsets at 0x681E20). The name is a guess. */
void CCart::ClearCellAndNeighbours(uint32_t packed)
{
    const int32_t width = game::map::Landscape::Get().Size();
    const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const int32_t index = y * width + x;
    game::map::Landscape::Get().CellWords()[index] = 0;
    for (int32_t k = 0; k < 6; ++k)
        game::map::Landscape::Get().CellWords()[index + game::movement::WalkTables::NearOffsets()[k]] = 0;
}

/* 0x45FBD0 (thiscall, two stack arguments, neither read; ret 8; CCart vtable slot 35). Returns the packed position (y << 16) + x of
   the first cell around the cart's position (+0x18) that is free: its cell id word is zero, or its object's byte at +0xA is set.
   The loop counter is the offset start (the signed byte at +0x44) and the loop variable is reduced modulo 6 at each step, as in the
   original: the counter is k, the ring index q = k % 6, the offset pair is at index 2 * ((q + 3) % 6) + 8 of the table at 0x66E6EC
   (dx at -1 of the dword, dy at 0), and the next counter is q + 1, which runs while below start + 6. For a start above zero the
   counter never reaches the limit (the original does not terminate there), which is kept. The name is a guess. */
uint32_t CCart::SearchFreeCell(uint32_t, uint32_t)
{
    if (this->HasNoFlag(ObjectFlags::Bit25)) {
        return 0;
    }
    const int32_t start = static_cast<int8_t>(heading);
    const int32_t limit = start + 6;
    const uint32_t pos = static_cast<uint32_t>(static_cast<int>(this->pos));
    const int32_t x0 = static_cast<int32_t>(pos & 0xFFFFu);
    const int32_t y0 = static_cast<int32_t>(pos) >> 16;
    const int32_t width = game::map::Landscape::Get().Size();
    int32_t k = start;
    for (;;) {
        const int32_t q = k % 6;
        const int32_t idx = 2 * ((q + 3) % 6) + 8;
        const int32_t dx = static_cast<int8_t>(::game::CellOffsetTable::Spiral()[4u * static_cast<uint32_t>(idx)]);
        const int32_t dy = static_cast<int8_t>(::game::CellOffsetTable::Spiral()[4u * static_cast<uint32_t>(idx) + 1u]);
        const int32_t x = x0 + dx;
        const int32_t y = y0 + dy;
        const uint32_t id = game::map::Landscape::Get().CellWords()[width * y + x];
        if (id == 0u || game::simulation::CObjectList::Instance()[id]->kind != ObjectKind::None) {
            return (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
        }
        k = q + 1;
        if (k >= limit) {
            break;
        }
    }
    return 0;
}

/* 0x45FC90 (thiscall, two stack arguments, neither read; ret 8; CCart vtable slot 57). See CCart.hpp: the ring search of
   SearchFreeCell without the flag gate, with the offset index 2 * ((q + 3) % 6) + 0x11. The name is a guess. */
uint32_t CCart::SearchFreeCellSecondRing(uint32_t, uint32_t)
{
    const int32_t start = static_cast<int8_t>(heading);
    const int32_t limit = start + 6;
    const uint32_t pos = static_cast<uint32_t>(static_cast<int>(this->pos));
    const int32_t x0 = static_cast<int32_t>(pos & 0xFFFFu);
    const int32_t y0 = static_cast<int32_t>(pos) >> 16;
    const int32_t width = game::map::Landscape::Get().Size();
    int32_t k = start;
    for (;;) {
        const int32_t q = k % 6;
        const int32_t idx = 2 * ((q + 3) % 6) + 0x11;
        const int32_t dx = static_cast<int8_t>(::game::CellOffsetTable::Spiral()[4u * static_cast<uint32_t>(idx)]);
        const int32_t dy = static_cast<int8_t>(::game::CellOffsetTable::Spiral()[4u * static_cast<uint32_t>(idx) + 1u]);
        const int32_t x = x0 + dx;
        const int32_t y = y0 + dy;
        const uint32_t id = game::map::Landscape::Get().CellWords()[width * y + x];
        if (id == 0u || game::simulation::CObjectList::Instance()[id]->kind != ObjectKind::None) {
            return (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
        }
        k = q + 1;
        if (k >= limit) {
            break;
        }
    }
    return 0;
}

/* 0x46E100 (thiscall, one argument: the object id; ret 4; CCart vtable slot 56). When the object of the id has kind 2 or 4, its
   vtable slot 0x8C (the kind byte of this, the id of this) gives a packed position, stored at +0xA4 (zero ends the call). The cell
   of that position must pass the object at +0x54 (slots 0x14 and 0x18 with the cell index). Then 0x46A520 (x, y, 0) gives a flag that
   is or-ed into the byte 0x731EF4, the object's slot 0xA4 is called with this id, the slot 0x1C of the object at 0x62C8DC too. When
   this has 0x200 in its state word, 0x4AF230 is called on 0x794B98 with this id; the 0x200 and 0x2000 bits are then cleared, and
   the slot 0x2C of the object at 0x65F01C is called with (0x12, byte at +0x20 >> 4, this id, the object's id). The name is a guess. */
void CCart::HandleObjectReached(uint32_t objectId)
{
    ObjectBase *const obj = CObjectList::Instance()[objectId];
    if (obj == nullptr || (obj->kind != ObjectKind::VehicleAlt && obj->kind != ObjectKind::Vehicle)) {
        return;
    }
    const uint32_t thisId = id;
    const uint32_t packed = static_cast<CVehicle *>(obj)->VirtualSlot35(static_cast<uint8_t>(kind), thisId);
    packedA4 = packed;
    if (packed == 0u) {
        return;
    }
    const int32_t width = game::map::Landscape::Get().Size();
    const uint32_t cell = static_cast<uint32_t>(static_cast<int32_t>(packed) >> 16) * static_cast<uint32_t>(width) + (packed & 0xFFFFu);
    game::movement::CWalking *const picker = walker;
    if (static_cast<uint8_t>(picker->CellFlagClear(static_cast<int>(cell))) == 0) {
        return;
    }
    if (static_cast<uint8_t>(picker->CellClosed(static_cast<int>(cell))) == 0) {
        return;
    }
    const uint8_t flag = this->QueueWalkTasks(packed & 0xFFFFu, static_cast<uint32_t>(static_cast<int32_t>(packed) >> 16), 0u);
    game::simulation::CShip::EventFlag() = static_cast<uint8_t>(game::simulation::CShip::EventFlag() | flag);
    static_cast<CVehicle *>(obj)->VirtualAppendOwnIdNode(thisId);
    ::CGroupMgr::Current()->CallProcessTable(thisId);
    if (this->HasFlag(ObjectFlags::Selected)) {
        game::CInputProcessor::Instance().RemoveId(static_cast<int>(thisId));
    }
    this->RemoveFlag(ObjectFlags::Selected | ObjectFlags::Selectable);
    game::ai::CAIMain::Current()->Event(0x12, static_cast<game::map::MapPosition>(Player()), static_cast<int>(thisId), obj->id);
}

// BEGIN exe table kCartDirectionOffsets
/* exe 0x5F7FC8: the offset added to the old position for direction kinds 0..5 */
static constexpr uint32_t kCartDirectionOffsets[6] = {
    0x00000001u, 0x00010001u, 0x00010000u, 0xFFFFFFFFu,
    0xFFFEFFFFu, 0xFFFF0000u,
};
// END exe table kCartDirectionOffsets

/* 0x46E400 (thiscall, one argument: the flags; ret 4; CCart vtable slot 54). The low nibble of the flags is a direction index.
   When it is below 6, the position moves by the packed delta of the table at 0x5F7FC8, the object's vtable slots 0xC8 (old position)
   and 0x14 and 0x18 (the cell index of the new position) are asked, and when both answer, slot 0xC4 is called with the new position,
   0x46A0E0 with the index when it differs from the byte at +0x44, 0x47A030 is called and the position is stored, then 0x526060 is
   called on this and the old position. Otherwise, or when a question fails, the old position is restored through slot 0xC4 and
   the flags gain 0x88. Last, when the flags have 0x20, the object of the id at +0xA8 gets its slot 0x80 when its kind is 2 or 4 and
   the position is the one at +0xA4. The flags byte is stored at +0x64. The cell index getter 0x472930 is not called: its result is
   unused and it has no other effect. The name is a guess. */
void CCart::ApplyDirection(uint32_t flags)
{
    uint32_t bits = flags;
    const uint32_t kind = bits & 0xFu;
    if (kind < 6u) {
        const uint32_t oldPos = static_cast<uint32_t>(static_cast<int>(pos));
        const uint32_t newPos = kCartDirectionOffsets[kind] + oldPos;
        const int32_t width = game::map::Landscape::Get().Size();
        const uint32_t cell = static_cast<uint32_t>(static_cast<int32_t>(newPos) >> 16) * static_cast<uint32_t>(width)
                              + (newPos & 0xFFFFu);
        VirtualUnregisterCell(oldPos);
        game::movement::CWalking *const object = walker;
        bool ok = static_cast<uint8_t>(object->CellFlagClear(static_cast<int>(cell))) != 0;
        if (ok) {
            ok = static_cast<uint8_t>(object->CellClosed(static_cast<int>(cell))) != 0;
        }
        if (ok) {
            VirtualRegisterCell(newPos);
            if (static_cast<int32_t>(kind) != static_cast<int8_t>(heading)) {
                S4R_CVehicle_TurnToHeading(reinterpret_cast<game::simulation::CVehicle *>(this), static_cast<int>(kind));
            }
            pos = static_cast<game::map::MapPosition>(newPos);
            S4R_MovingEntity_ClearByte45(reinterpret_cast<game::simulation::MovingEntity *>(this));
            S4R_CWalking_UpdateRegistration(reinterpret_cast<game::movement::CWalking *>(this), static_cast<int>(oldPos)); /* 0x526060 */
        } else {
            VirtualRegisterCell(oldPos);
            bits |= 0x88u;
        }
    }
    if ((bits & 0x20u) != 0u) {
        const uint32_t index = objectIdA8;
        if (index != 0u && static_cast<uint32_t>(static_cast<int>(pos)) == packedA4) {
            ObjectBase *const obj = CObjectList::Instance()[index];
            if (obj != nullptr && (obj->kind == ObjectKind::VehicleAlt || obj->kind == ObjectKind::Vehicle)) {
                static_cast<CVehicle *>(obj)->VirtualSlot32(static_cast<uint32_t>(this->id));
                objectIdA8 = 0u;
            }
        }
    }
    flags64 = static_cast<uint8_t>(bits);
}

/* 0x462C50 (thiscall, no arguments; returns bool). See CCart.hpp. The name is a guess. */
bool CCart::TestKindAndNotFoundationCart()
{
    if (!TestKindAndFlag2000000())
        return false;
    return isFoundationCart == 0;
}

/* 0x4611C0 (thiscall, one argument: the event; ret 4). See CCart.hpp. The name is a guess. */
void CCart::HandleEvent(game::tasks::CEntityEvent *event)
{
    if (event->event == 9 || event->event == 7) {
        if (event->data0 == objectIdA)
            Notify();
        if (event->data0 == objectIdB)
            ReleaseObjectB();
    }
    if (event->event == 0x11 && event->type == 0xD)
        field12C = static_cast<int32_t>(static_cast<int>(pos));
    S4R_MovingEntity_HandleEvent46E230(this, event); /* 0x46E230: the base event handler */
}

/* 0x461BE0 (thiscall, no arguments; ret 0; returns bool in al): see CCart.hpp. The original's EH frame only writes its state; the
   garrison slot records are locals here (zeroed, so the pads are clear). */
bool CCart::RefillGarrisonFromCounters()
{
    if (static_cast<uint8_t>(pioneersWanted) > 0) {
        int32_t index = 0;
        do {
            const int32_t value = static_cast<int32_t>(
                CSettlers::Instance().TakeNearestForVehicle(static_cast<uint32_t>(id), static_cast<uint32_t>(SettlerKind::Pioneer)));
            if (value > 0) {
                pioneersWanted = static_cast<uint8_t>(pioneersWanted - 1);
                game::garrison::CGarrisonSlot slot{};
                slot.word0 = 1;
                slot.isLocked = 0;
                slot.objectId = static_cast<uint32_t>(value);
                slot.objectType = static_cast<uint32_t>(SettlerKind::Pioneer);
                garrisonSlots.InsertN(garrisonSlots.last, 1, &slot);
            }
            index++;
        } while (index < static_cast<int32_t>(static_cast<uint8_t>(pioneersWanted)));
    }

    if (static_cast<uint8_t>(carriersWanted) == 0)
        return true;
    int32_t index = 0;
    do {
        const uint16_t tile = game::map::Landscape::Get().TileIds()[CellIndex()];
        const uint16_t sectorIndex = game::map::TileRecord::At(tile).EcoSector();
        if (sectorIndex == 0)
            return false;
        game::ecosector::CEcoSector *const sector = game::ecosector::CEcoSectorManager::Instance().slots[sectorIndex];
        if (sector == nullptr)
            return false;
        const uint32_t packed = static_cast<uint32_t>(static_cast<int>(this->pos));
        const int32_t found = sector->NearestFlagged(1, static_cast<int32_t>(packed & 0xFFFFu), static_cast<int32_t>(packed) >> 16);
        if (found > 0) {
            const uint32_t foundId = static_cast<uint32_t>(found);
            sector->Remove(foundId);
            game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[foundId];
            if (obj == nullptr || obj->kind != game::simulation::ObjectKind::Settler)
                return false;

            game::tasks::CEntityEvent event;
            event.event = 0x18;
            event.type = 0;
            event.data0 = static_cast<int>(id);
            event.data1 = 0;
            event.data2 = 0;
            obj->CallPostEvent(&event);
            obj->RemoveFlag(game::simulation::ObjectFlags::Selected | game::simulation::ObjectFlags::Selectable);

            carriersWanted = static_cast<uint8_t>(carriersWanted - 1);
            game::garrison::CGarrisonSlot slot{};
            slot.word0 = 1;
            slot.isLocked = 0;
            slot.objectId = foundId;
            slot.objectType = static_cast<uint32_t>(SettlerKind::Carrier);
            garrisonSlots.InsertN(garrisonSlots.last, 1, &slot);
        }
        index++;
    } while (index < static_cast<int32_t>(static_cast<uint8_t>(carriersWanted)));
    return true;
}

/* 0x4623A0 (thiscall, no arguments; ret 0; returns bool in al). The eco sector of the cart's cell (the tile record's sector, as in
   Step) gives false when it is 0. Otherwise, for each plan of garrisonPlans in order, while requiredCount is above announcedCount the sector record
   (ECO_SECTOR_TABLE) calls CEcoSector::DeliverNearest (0x49C5D0) with the object id and goodsKind, then lastDeliveryTick is set to the game tick (dword +0x20 of the object at
   0xA32A04). The list is re-read for each plan, and the bound requiredCount - announcedCount is re-read after each call, as the original does. An
   empty list gives true. The name is a guess. Called by Step. */
bool CCart::ServeGarrisonPlans()
{
    const uint16_t slot = game::map::Landscape::Get().TileIds()[CellIndex()];
    const uint16_t sector = game::map::TileRecord::At(slot).EcoSector();
    if (sector == 0)
        return false;
    for (uint32_t i = 0;; i++) {
        game::garrison::CGarrisonPlan *first = garrisonPlans.first;
        if (first == nullptr)
            return true;
        const int32_t count = static_cast<int32_t>(reinterpret_cast<const uint8_t *>(garrisonPlans.last)
                                                   - reinterpret_cast<const uint8_t *>(first)) / 20;
        if (i >= static_cast<uint32_t>(count))
            return true;
        game::garrison::CGarrisonPlan *plan = &first[i];
        if (static_cast<int32_t>(plan->requiredCount) > static_cast<int32_t>(plan->announcedCount)) {
            int32_t done = 0;
            do {
                game::ecosector::CEcoSector *record = game::ecosector::CEcoSectorManager::Instance().slots[sector];
                record->DeliverNearest(static_cast<uint32_t>(id), plan->goodsKind);
                plan->lastDeliveryTick = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
                done++;
            } while (done < static_cast<int32_t>(plan->requiredCount) - static_cast<int32_t>(plan->announcedCount));
        }
    }
}

/* 0x460AF0 (thiscall, no arguments; ret 0): see CCart.hpp. Kinds 0 to 42 in order; for each, the count is read, then chunks of up to
   eight are deposited around the cart's position (the low word x, the high word y) and removed from the slots. */
void CCart::ReleaseCargo()
{
    const int x = pos.X();  /* the low word (and 0xFFFF) */
    const int y = pos.Y();  /* the high word, signed (sar 16) */
    for (int kind = 0; kind < kCargoKindCount; kind++) {
        int count = CountGoods(kind);
        while (count != 0) {
            const int chunk = (count <= kGoodsSlotCapacity) ? count : kGoodsSlotCapacity;
            game::simulation::CPileManager::Instance()->DepositNear(x, y, kind, chunk); /* 0x41B6F0 */
            RemoveGoods(kind, chunk);
            count -= chunk;
        }
    }
    DepositGarrisonPlans();
    ReleaseGarrison();
    this->RemoveFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
}

/* 0x461600 (thiscall, no arguments; ret 0; returns true): see CCart.hpp. */
bool CCart::ReleaseGarrisonAndPlans()
{
    ReleaseGarrison();
    DepositGarrisonPlans();
    return true;
}

/* 0x461BC0 (ret 4): stores the byte argument at +0x128. */
void CCart::SetFlag128(uint8_t value)
{
    flag128 = value;
}

/* 0x461BD0 (ret 4): stores the byte argument at +0x12A. */
void CCart::SetFlag12A(uint8_t value)
{
    flag12A = value;
}

/* 0x461910 (ret 4): stores the id at +0x130. */
void CCart::SetObjectIdA(int32_t id)
{
    objectIdA = id;
}

/* 0x461920 (ret 0): the id at +0x130. */
int32_t CCart::GetObjectIdA() const
{
    return objectIdA;
}

/* 0x461A00 (ret 4): stores the id at +0x134. */
void CCart::SetObjectIdB(int32_t id)
{
    objectIdB = id;
}

/* 0x461A10 (ret 0): the id at +0x134. */
int32_t CCart::GetObjectIdB() const
{
    return objectIdB;
}

/* 0x461B80 (ret 4): when the value is zero and the id at +0x130 is set, that id is cleared through SetObjectIdA (the original calls
   0x461910 with zero); then the value is stored at +0x138. */
void CCart::SetPending138(int32_t value)
{
    if (value == 0 && objectIdA != 0)
        SetObjectIdA(0);
    pending138 = value;
}

/* 0x461BB0 (ret 0): the value at +0x138. */
int32_t CCart::GetPending138() const
{
    return pending138;
}

/* the object of an id when it is a building (kind 8, ObjectKind::Building), else null: the original's test of the table entry */
static ObjectBase *BuildingOf(int32_t id)
{
    ObjectBase *obj = CObjectList::Instance()[static_cast<uint32_t>(id)];
    if (obj != nullptr && obj->kind == ObjectKind::Building)
        return obj;
    return nullptr;
}

/* the role of a building (the pointer at +0x58). The original reads it without a check: a null object crashes here too. */
static void *RoleOf(ObjectBase *obj)
{
    return static_cast<CBuilding *>(obj)->role;
}

/* 0x460AD0 (ret 0): ReleaseCargo when HasWork. */
void CCart::ReleaseIfWork()
{
    if (HasWork())
        ReleaseCargo();
}

/* 0x460DF0 (thiscall, no arguments; ret 0): see CCart.hpp. The cell's slot gives the tile record; its eco sector (non-zero) gives the
   sector record whose owner is compared with the high nibble of byte +0x20. */
void CCart::Step()
{
    const uint16_t slot = game::map::Landscape::Get().TileIds()[CellIndex()];
    const uint16_t sector = game::map::TileRecord::At(slot).EcoSector();
    uint8_t match = 0;
    if (sector != 0) {
        const game::ecosector::CEcoSector *record = game::ecosector::CEcoSectorManager::Instance().slots[sector];
        if (record->owner == (Player()))
            match = 1;
    }
    sectorMatchD5 = match;

    VirtualSetField14Bit2000();
    if (this->HasFlag(ObjectFlags::Selected | ObjectFlags::SelectedAux))
        VirtualSlot37(1u);

    const EntityTaskType task = currentTask;
    if (task == EntityTaskType::Wait) {
        if (isFoundationCart != 0) {
            RefillGarrisonFromCounters();
            ServeGarrisonPlans();
            RegisterForLogicUpdate(0x10u);
            return;
        }
        // the walker step of the task WAIT (slot 4 with the position and 0), then the walk result with flag 0
        game::movement::CWalking *w = walker;
        const uint32_t pos = static_cast<uint32_t>(static_cast<int>(this->pos));
        const uint32_t result = static_cast<uint32_t>(w->CallScan(static_cast<int>(pos), 0));
        AdvanceWalkResult(result, 0u);
        return;
    }
    if (task == EntityTaskType::Idle) {
        if (isFoundationCart != 0) {
            RefillGarrisonFromCounters();
            ServeGarrisonPlans();
            RegisterForLogicUpdate(0x10u);
        }
        return;
    }

    if (this->HasFlag(ObjectFlags::Bit25))
        StepWalk();
    const EntityTaskType previous = lastTask;
    if (currentTask != previous && previous == EntityTaskType::Go)
        NotifyBuildings();
    lastTask = currentTask;
}

/* 0x462C00 (thiscall, no arguments; ret 0): see CCart.hpp. Only the bits 0x400, 0x2000 and 0x4000 of field14 change. */
void CCart::ClearStateFlags()
{
    if (HasFlag(ObjectFlags::SelectedAux))
        RemoveFlag(ObjectFlags::SelectedAux | ObjectFlags::SelectableAux);
    else
        RemoveFlag(ObjectFlags::Selectable);
}

/* 0x461FF0 (thiscall, one argument: the object id; ret 4): see CCart.hpp. */
void CCart::ReleaseGarrisonSlotAndNotify(uint32_t id)
{
    VirtualSlot31(id);
    NotifyObjectReleased(id);
}

/* 0x460D70 (thiscall, no arguments; ret 0): virtual slot 46 of CCart; see CCart.hpp. */
void CCart::DrawSprite()
{
    const game::RaceKind a = Race();
    const VehicleTypeData *type = typeData;
    const CVehicle::TurnFrame &entry = CVehicle::kTurnFrames[turnState & 0x7Fu];
    const uint32_t word0 = entry.job;
    const uint32_t dir = entry.direction;
    const uint32_t frame = entry.frame;
    uint32_t job = (word0 == 0) ? type->job1C
                                : type->jobBase20 + word0 - 1u;
    if (!HasWork())
        job += (word0 == 0) ? 1u : 8u;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    S4R_GfxGetImage30(gfx, reinterpret_cast<uintptr_t *>(&DrawRecord::Instance()), static_cast<unsigned>(a), job, static_cast<int>(dir), frame, 0u, 0);
    DrawRecord::Instance().word0C = 0;
}

/* 0x46AB40 (thiscall, one argument: the object id; ret 4): the id leaves the list at +0x98 with its notify (0x47A140). */
void CCart::RemoveIdFromList(uint32_t id)
{
    idList.RemoveIdAndNotify(id);
}

/* 0x46AA40 (thiscall, one argument: the object id; ret 4): see CCart.hpp. */
void CCart::NotifyObjectReleased(uint32_t id)
{
    RemoveIdFromList(id);
    NoOp48(id);
}

/* 0x4615C0 (thiscall, no arguments; returns bool): see CCart.hpp. */
bool CCart::CountersWithinLimits()
{
    if (isFoundationCart == 0)
        return true;
    const int32_t limit = RequiredPioneers();
    if (static_cast<int32_t>(pioneersInside) < limit)
        return false;
    return arrivedGoodsTotal >= requiredGoodsTotal;
}

/* 0x460A30 (thiscall, no arguments; ret 0): virtual slot 47 of CCart; see CCart.hpp. The record read for kind 7 has no null check,
   as in the original: index 0 gives a null record there. */
void CCart::ApplyCurrentRecord()
{
    const uint8_t index = taskCursor;
    const CEntityTask *rec = nullptr;
    if (index != 0)
        rec = tasks.first + index - 1;
    ApplyRecord(rec);
    if (currentTask == EntityTaskType::GoToPos) {
        const uint32_t y = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(rec->y)));
        const uint32_t x = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(rec->x)));
        const int32_t pos = static_cast<int32_t>((y << 16) + x);
        if (!CountersWithinLimits()) {
            currentTask = EntityTaskType::Wait;
        } else {
            currentTask = typeData->taskAfterWalk;
            walker->SetPosition(game::map::MapPosition(pos), 0);
        }
    } else if (currentTask != EntityTaskType::Wait) {
        ApplyRecord(nullptr);
    }
    VirtualStepWalk();
}

/* 0x462B60 (thiscall, no arguments; ret 0): see CCart.hpp. */
void CCart::UpdateStateFlags()
{
    const bool wasBit400 = HasFlag(ObjectFlags::SelectedAux);
    const bool anyFlag = flag128 != 0 || flag129 != 0 || flag12A != 0;
    if (HasFlag(ObjectFlags::UnderConstruction))
        return;
    VirtualClearField14Bit2000();
    if (isFoundationCart != 0 && CountersWithinLimits() && !anyFlag
        && objectIdA8 == 0) {
        this->AddFlag(ObjectFlags::Selectable);
        return;
    }
    if (HasFlag(ObjectFlags::UnderConstruction))
        return;
    AddFlag(ObjectFlags::SelectableAux);
    if (wasBit400)
        AddFlag(ObjectFlags::SelectedAux);
}

/* 0x460B60 (ret 0): see CCart.hpp. The cell of (x, y) gives its slot index; the cart's own cell gives another; the sector records of
   both (the high word of the first dword) decide the branch. */
void CCart::RefreshSectorLink()
{
    int32_t x;
    int32_t y;
    if (field12C > 0) {
        x = field12C & 0xFFFF;
        y = field12C >> 16;
    } else {
        x = pos.X();
        y = pos.Y();
    }
    const int32_t index = game::map::Landscape::Get().Size() * y + x;
    const uint16_t slotAtXY = game::map::Landscape::Get().TileIds()[index];
    const unsigned cell = CellIndex();
    const uint16_t slotHere = game::map::Landscape::Get().TileIds()[cell];
    if (::game::map::TileRecord::At(slotHere).EcoSector() == ::game::map::TileRecord::At(slotAtXY).EcoSector()) {
        ReleaseIfWork();
        PostPositionEvent(x, y);
        SetFlag128(0);
        SetFlag12A(0);
        SetObjectIdA(0);
        SetObjectIdB(0);
    } else {
        PostPositionEvent(x, y);
        field12C = -1;
    }
}

/* 0x461A20 (ret 0): see CCart.hpp. The old objectIdB is read before it is cleared. */
void CCart::ReleaseObjectB()
{
    const int32_t old = objectIdB;
    SetObjectIdB(0);
    if (flag128 == 0)
        return;
    ObjectBase *building = BuildingOf(old);
    S4R_KeyPairList_Remove(RoleOf(building), id, 3);
    SetPending138(0);
    RefreshSectorLink();
}

/* 0x461A80 (ret 0): see CCart.hpp. The three gates are read as the original reads them: flag128, then flag12A (which also gates the
   objectIdB task after the objectIdA one). */
void CCart::NotifyBuildings()
{
    if (flag128 != 0 && objectIdB != 0) {
        if (ObjectBase *building = BuildingOf(objectIdB))
            S4R_DispatchTaskKindA(RoleOf(building), id, 3);
    }
    if (flag12A == 0)
        return;
    if (objectIdA != 0) {
        if (ObjectBase *building = BuildingOf(objectIdA)) {
            S4R_DispatchTaskKindA(RoleOf(building), id, 3);
            SetFlag12A(0);
        }
    }
    if (objectIdB != 0) {
        if (ObjectBase *building = BuildingOf(objectIdB))
            S4R_DispatchTaskKindB(RoleOf(building), id, 3);
    }
}

/* 0x461B30 (ret 0): see CCart.hpp. */
void CCart::ApplyObjectA()
{
    if (objectIdA == 0)
        return;
    ObjectBase *building = BuildingOf(objectIdA);
    const uint32_t value = static_cast<uint32_t>(static_cast<const CBuilding *>(building)->point4C);
    SetFlag128(0);
    SetFlag12A(1);
    PostPositionEvent(static_cast<int32_t>(value & 0xFFFFu), static_cast<int32_t>(value) >> 16);
}

/* 0x461930 (ret 0): see CCart.hpp. */
void CCart::Notify()
{
    if (objectIdA != 0) {
        ObjectBase *building = BuildingOf(objectIdA);
        S4R_KeyPairList_Remove(RoleOf(building), id, 3);
    }
    SetObjectIdA(0);
    if (objectIdB != 0) {
        const int32_t old = objectIdB;
        ObjectBase *building = BuildingOf(old);
        if (flag12A != 0)
            SetFlag12A(0);
        SetObjectIdB(0);
        SetObjectIdA(old);
        if (building != nullptr) {
            S4R_KeyPairList_Add(RoleOf(building), id, 3, flag13D);
            ApplyObjectA();
            return;
        }
        ReleaseIfWork();
    }
    SetPending138(0);
    RefreshSectorLink();
}

/* the task of an entity: its vtable slot 20 (0x50) takes the task record by pointer (thiscall, one argument) */
static void PostTask(ObjectBase *entity, CEntityEvent *task)
{
    entity->CallPostEvent(task);
}

/* 0x46AB60 (thiscall, three arguments; ret 0xC): the event 0x11 / type 0xD with the position (x in the low word, y in the high word),
   posted to the cart through its slot 20. The third argument (a flag, 0 at the callers) is popped but not read. */
void CCart::PostPositionEvent(int32_t x, int32_t y)
{
    CEntityEvent ev(0x11, 0xD, 0, static_cast<int32_t>((static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x)), 0);
    PostTask(this, &ev);
}

/* the position one hex step from pos (as UnloadPassengers, IFlyingEntity.cpp): the low word gets dx, the high word gets dy, and the
   low word is not wrapped. The step is (heading + 3) % 6 with a signed heading (idiv truncates). */
static int HexStepPosition(int pos, game::map::Heading heading)
{
    const int index = (static_cast<int8_t>(heading) + 3) % 6;
    const int8_t *step = HEX_STEP_TABLE + index * 4;
    const int dx = step[0];
    const int dy = step[1];
    const game::map::MapPosition at(pos);
    const int lo = at.X();
    const int hi = at.Y();
    uint32_t value = (uint32_t)(hi + dy) << 16;
    value += (uint32_t)(lo + dx);
    return (int)value;
}

/* the entity's cell of the cart: its sector (the high word of the record of the cell) gets the entity at the front of slot 1; a cell
   without a sector releases the entity's id. The cell is the cart's cell (map::CellIndex, 0x472930). */
static void PushOrReleaseEntity(CCart *cart, ObjectBase *entity)
{
    const unsigned cell = cart->CellIndex();
    const unsigned sector = ::game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[cell]).EcoSector();
    if (sector == 0) {
        CMapObjectMgr::ReleaseId(entity->id); /* 0x455550 */
        return;
    }
    game::ecosector::CEcoSector *ecoSector = game::ecosector::CEcoSectorManager::Instance().slots[sector];
    if (ecoSector != nullptr)
        ecoSector->Push(1, entity->id); /* 0x49A730 */
}

/* 0x4625E0 (thiscall, no arguments; ret 0; returns true): see CCart.hpp. The position is taken as the original does: the low word
   is x and the high word (arithmetic shift) is y. The plan record: requiredCount the count, goodsKind the goods kind, arrivedCount the flag. */
bool CCart::DepositGarrisonPlans()
{
    for (unsigned index = 0;; index++) {
        if (garrisonPlans.first == nullptr || index >= garrisonPlans.Size())
            break;
        game::garrison::CGarrisonPlan &plan = garrisonPlans.first[index];
        if (plan.arrivedCount != 0 && plan.requiredCount != 0) {
            /* the count is read again at every pass; a callee may change the plan */
            for (int done = 0; done < (int32_t)plan.requiredCount;) {
                int chunk = (int32_t)plan.requiredCount - done;
                if (chunk > game::simulation::CPile::kCapacity)
                    chunk = game::simulation::CPile::kCapacity;
                const game::map::MapPosition at(pos);
                const int x = at.X();
                const int y = at.Y();
                game::simulation::CPileManager::Instance()->DepositNear(x, y, (int)plan.goodsKind, chunk); /* 0x41B6F0 */
                done += chunk;
            }
            plan.requiredCount = 0; /* the count is used up (also when it was not positive, as the original stores it in both cases) */
        }
    }
    /* the list is emptied: the copy of an empty range, then last = first */
    garrisonPlans.last = garrisonPlans.first;
    this->RemoveFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
    return true;
}

/* 0x462140 (thiscall, no arguments; ret 0): see the @details above. */
void CCart::ReleaseGarrison()
{
    for (unsigned index = 0;; index++) {
        /* the list is read again at every step: the tasks of a callee may change it */
        if (garrisonSlots.first == nullptr || index >= garrisonSlots.Size())
            break;
        const game::garrison::CGarrisonSlot &slot = garrisonSlots.first[index];
        ObjectBase *entity = CObjectList::Instance()[slot.objectId];

        if (slot.isLocked != 0) {
            /* two tasks one hex step from the cart: a leave (type 0x19) and a carry (type 0x11, sub-type 0xD) */
            const int target = HexStepPosition(pos, heading);
            CEntityEvent leave(0x19, 0, 0, target, 0);
            CEntityEvent carry(0x11, 0xD, 0, target, 0);
            PostTask(entity, &leave);
            PostTask(entity, &carry);
        } else {
            /* one task of type 9 with the cart's id (the word at +8) */
            CEntityEvent release(9, 0, id, 0, 0);
            PostTask(entity, &release);
            if (entity->type == 1)
                PushOrReleaseEntity(this, entity);
        }
    }
    /* the copy of the empty range (from last to last) and last = first: the list is empty */
    garrisonSlots.last = garrisonSlots.first;
}

/* 0x461090 (thiscall, no arguments; returns bool in al; ret 0). The original's fs:[0] frame (it pushes the handler 0x5B3D28 and the
   state -1; the state is 0 around the task post) only holds the local task event, and its normal exit just restores fs:[0]; it is not
   reproduced here. The task is re-built for every slot, as the original does. The name is a guess. */
bool CCart::DisbandFoundationCart()
{
    if (isFoundationCart == 0)
        return false;
    for (unsigned index = 0;; index++) {
        /* the list is read again at every step: a task may change it */
        if (garrisonSlots.first == nullptr || index >= garrisonSlots.Size())
            break;
        const game::garrison::CGarrisonSlot &slot = garrisonSlots.first[index];
        if (slot.isLocked != 0 || slot.word0 == 0)
            continue;
        ObjectBase *entity = CObjectList::Instance()[slot.objectId];
        CEntityEvent release(9, 0, id, 0, 0);
        PostTask(entity, &release);
    }
    ReleaseGarrisonAndPlans();
    return true;
}

/* the entry-chain sum 0x49A960 (rebuilt: S4R_EntryChainSum49A960, thiscall on the eco sector's record, one stack argument, ret 4) for
   the eco sector of the index sector and the index */
static int32_t SectorChainSum(uint16_t sector, uint32_t index)
{
    game::ecosector::CEcoSector *const record = game::ecosector::CEcoSectorManager::Instance().slots[sector];
    return static_cast<int32_t>(S4R_EntryChainSum49A960(reinterpret_cast<uint8_t *>(record), index));
}

/* 0x461180 (thiscall, no arguments; returns bool in al; ret 0): see CCart.hpp. */
bool CCart::FoundSettlement()
{
    if (isFoundationCart == 0)
        return false;
    if (!RingCellsReachLimit())
        return false;
    ClaimRingCells();
    ReleaseGarrisonAndPlans();
    ReplaceWithPile();
    return true;
}

/* the ring of the cart's cell: the signed (dx, dy) byte pairs at 0x66E6EC + 4i (dy after dx); the word 0x66E5CA (36) is the last
   index, so the ring has 37 offsets */

/* 0x4626F0 (thiscall, no arguments; returns bool in al; ret 0). See CCart.hpp. The cart's position and the tile of its cell are read
   once. The owner nibble of the cart (byte +0x20, high nibble) is read for each cell that has the sector. The count is compared
   with 28 as a signed value. */
bool CCart::RingCellsReachLimit() const
{
    const int32_t width = game::map::Landscape::Get().Size();
    const int32_t x = pos.X();
    const int32_t y = pos.Y();
    const uint32_t sector = game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[width * y + x]).Sector();
    int32_t counted = 0;
    const unsigned lastIndex = game::roles::buildings::CMilitaryBuildingRole::NeighbourWalkLimit();
    for (unsigned i = 0; i <= lastIndex; ++i) {
        const int32_t nx = x + game::movement::WalkTables::Spiral()[4 * i];
        const int32_t ny = y + game::movement::WalkTables::Spiral()[4 * i + 1];
        /* unsigned compares: a negative coordinate is outside the map */
        if (static_cast<uint32_t>(ny) >= static_cast<uint32_t>(width) || static_cast<uint32_t>(nx) >= static_cast<uint32_t>(width))
            continue;
        const uint32_t cell = static_cast<uint32_t>(width * ny + nx);
        const game::map::TileRecord &tile = game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[cell]);
        if (tile.Sector() != sector)
            continue;
        /* the owner nibble of the tile is the cart's owner, or zero */
        const uint32_t tileOwner = tile.OwningPlayer();
        if (tileOwner != Player() && tileOwner != 0)
            continue;
        if ((game::map::Landscape::Get().CellFlags()[cell] & 1) != 0)
            continue;
        if (game::map::Landscape::Get().CellWords()[cell] != 0)
            continue;
        ++counted;
    }
    return counted >= 28;
}

/* 0x462830 (thiscall, no arguments; ret 0). See CCart.hpp. The sector of the cart's cell is read first; the ring cells with that
   sector and an owner nibble that is the cart's owner or zero get the cart's owner. The sector of each ring cell is read by
   game::map::CTiling::SectorOfCell (0x462940, cdecl, two arguments x and y). */
void CCart::ClaimRingCells()
{
    const int32_t width = game::map::Landscape::Get().Size();
    const int32_t x = pos.X();
    const int32_t y = pos.Y();
    const uint32_t sector = game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[width * y + x]).Sector();
    const unsigned lastIndex = game::roles::buildings::CMilitaryBuildingRole::NeighbourWalkLimit();
    for (unsigned i = 0; i <= lastIndex; ++i) {
        const int32_t nx = x + game::movement::WalkTables::Spiral()[4 * i];
        const int32_t ny = y + game::movement::WalkTables::Spiral()[4 * i + 1];
        if (static_cast<uint32_t>(ny) >= static_cast<uint32_t>(width) || static_cast<uint32_t>(nx) >= static_cast<uint32_t>(width))
            continue;
        const uint32_t cellSector = game::map::CTiling::SectorOfCell(nx, ny);
        if (cellSector != sector)
            continue;
        const uint32_t cell = static_cast<uint32_t>(width * ny + nx);
        const uint32_t tileOwner = game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[cell]).OwningPlayer();
        const uint32_t owner = Player();
        if (tileOwner != owner && tileOwner != 0)
            continue;
        /* the original calls the tiling object's virtual slot 7 (ChangeCellOwner, 0x522B40); CTiling has no subclass, so the member is called */
        game::map::CTiling *const tiling = game::map::CTiling::Current();
        tiling->ChangeCellOwner(nx, ny, owner);
    }
}

/* 0x461280 (thiscall, no arguments; ret 0; returns true in al). See CCart.hpp. The amount of the pile is the global 0x731E68 (not
   named yet), read before the creation as the original loads it. The flags are read and written after the creation. */
bool CCart::ReplaceWithPile()
{
    const int32_t amount = PileAmount();
    game::simulation::CPileManager::Instance()->Create(pos.X(), pos.Y(), 7, amount, 3, 0, 0, 0, 0);
    RemoveFlag(ObjectFlags::Visible);
    S4R_CInputProcessor_RemoveAndKill46C350(static_cast<uint32_t>(id));
    return true;
}

/* 0x461350 (thiscall, no arguments; returns bool in al; ret 0). See CCart.hpp. The owner is compared with the local player at 0x7D2080
   (CPlayerManager::LocalPlayer). The three messages are CTextMsgHandler::ShowMessageAt (0x4F5E80, rebuilt). */
bool CCart::BecomeFoundationCart()
{
    if (isFoundationCart != 0 || sectorMatchD5 == 0)
        return false;
    const uint16_t tile = game::map::Landscape::Get().TileIds()[CellIndex()];
    const uint16_t sector = game::map::TileRecord::At(tile).EcoSector();
    if (sector == 0)
        return false;

    const int32_t boards = RequiredBoards();
    if (SectorChainSum(sector, 7) < boards) {
        if (static_cast<int>(Player()) == game::CPlayerManager::LocalPlayer())
            game::CTextMsgHandler::ShowMessageAt(0x9A2, static_cast<int>(Player()), pos.X(), pos.Y());
        return false;
    }
    const int32_t stones = RequiredStones();
    if (SectorChainSum(sector, 0x20) < stones) {
        if (static_cast<int>(Player()) == game::CPlayerManager::LocalPlayer())
            game::CTextMsgHandler::ShowMessageAt(0x9A3, static_cast<int>(Player()), pos.X(), pos.Y());
        return false;
    }
    const int32_t hammers = RequiredHammers();
    if (SectorChainSum(sector, 0x12) < hammers) {
        if (static_cast<int>(Player()) == game::CPlayerManager::LocalPlayer())
            game::CTextMsgHandler::ShowMessageAt(0x9A0, static_cast<int>(Player()), pos.X(), pos.Y());
        return false;
    }

    /* all three sums reached their values: the cart becomes a foundation cart */
    pioneersWanted = static_cast<uint8_t>(RequiredPioneers());   /* a byte read, as the original (mov dl, byte ptr) */
    carriersWanted = static_cast<uint8_t>(RequiredCarriers());
    arrivedGoodsTotal = 0;
    isFoundationCart = 1;
    garrisonSlots.CopyDown(garrisonSlots.first, garrisonSlots.last);
    garrisonPlans.CopyDown(garrisonPlans.first, garrisonPlans.last);
    const game::garrison::CGarrisonPlan planA = {static_cast<uint32_t>(RequiredBoards()), static_cast<uint32_t>(GoodKind::Board), 0, 0, 0};
    garrisonPlans.InsertN(garrisonPlans.last, 1, &planA);
    const game::garrison::CGarrisonPlan planB = {static_cast<uint32_t>(RequiredStones()), static_cast<uint32_t>(GoodKind::Stone), 0, 0, 0};
    garrisonPlans.InsertN(garrisonPlans.last, 1, &planB);
    const game::garrison::CGarrisonPlan planC = {static_cast<uint32_t>(RequiredHammers()), static_cast<uint32_t>(GoodKind::Hammer), 0, 0, 0};
    garrisonPlans.InsertN(garrisonPlans.last, 1, &planC);
    requiredGoodsTotal = static_cast<uint8_t>(static_cast<uint8_t>(RequiredHammers()) + static_cast<uint8_t>(RequiredStones()) + static_cast<uint8_t>(RequiredBoards()));
    this->AddFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
    game::CInputProcessor::Instance().RemoveId(static_cast<int>(id));
    RegisterForLogicUpdate(0x10u);
    currentTask = EntityTaskType::Idle;
    return true;
}

/* 0x4612D0 (thiscall, no arguments; returns bool in al; ret 0). See CCart.hpp. */
bool CCart::SectorLevelsReached()
{
    const uint16_t tile = game::map::Landscape::Get().TileIds()[CellIndex()];
    const uint16_t sector = game::map::TileRecord::At(tile).EcoSector();
    if (sector == 0)
        return false;
    /* the thresholds are loaded before each call, as the original does */
    const int32_t boards = RequiredBoards();
    if (SectorChainSum(sector, 7) < boards)
        return false;
    const int32_t stones = RequiredStones();
    if (SectorChainSum(sector, 0x20) < stones)
        return false;
    const int32_t hammers = RequiredHammers();
    return SectorChainSum(sector, 0x12) >= hammers;
}

}

CC_THISCALL void S4R_CCart_TakeDamage(game::simulation::CCart *self, int amount)
{
    self->TakeDamage(amount);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_ReleaseGarrison(game::simulation::CCart *self)
{
    self->ReleaseGarrison();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL bool S4R_CCart_DepositGarrisonPlans(game::simulation::CCart *self)
{
    const bool result = self->DepositGarrisonPlans();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL bool S4R_CCart_ReleaseGarrisonAndPlans(game::simulation::CCart *self)
{
    const bool result = self->ReleaseGarrisonAndPlans();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL bool S4R_CCart_FoundSettlement(game::simulation::CCart *self)
{
    const bool result = self->FoundSettlement();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the hook entry of CCart::RingCellsReachLimit (0x4626F0, thiscall, no arguments; ret 0; bool) */
CC_THISCALL bool S4R_CCart_RingCellsReachLimit(game::simulation::CCart *self)
{
    const bool result = self->RingCellsReachLimit();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the hook entry of CCart::ClaimRingCells (0x462830, thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CCart_ClaimRingCells(game::simulation::CCart *self)
{
    self->ClaimRingCells();
    S4R_NO_TAIL_JUMP();
}

/* the hook entry of CCart::ReplaceWithPile (0x461280, thiscall, no arguments; ret 0; returns true) */
CC_THISCALL bool S4R_CCart_ReplaceWithPile(game::simulation::CCart *self)
{
    const bool result = self->ReplaceWithPile();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL bool S4R_CCart_DisbandFoundationCart(game::simulation::CCart *self)
{
    const bool result = self->DisbandFoundationCart();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL bool S4R_CCart_BecomeFoundationCart(game::simulation::CCart *self)
{
    const bool result = self->BecomeFoundationCart();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL bool S4R_CCart_SectorLevelsReached(game::simulation::CCart *self)
{
    const bool result = self->SectorLevelsReached();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CCart_ReleaseCargo(game::simulation::CCart *self)
{
    self->ReleaseCargo();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CCart_CountGoods(game::simulation::CCart *self, int kind)
{
    const int result = self->CountGoods(kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CCart_AddGoods(game::simulation::CCart *self, int kind, int amount)
{
    const int result = self->AddGoods(kind, amount);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CCart_RemoveGoods(game::simulation::CCart *self, int kind, int amount)
{
    const int result = self->RemoveGoods(kind, amount);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL bool S4R_CCart_CanAcceptGoods(game::simulation::CCart *self, int kind)
{
    const bool result = self->CanAcceptGoods(kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CCart_CountRoomFor(game::simulation::CCart *self, int kind)
{
    const int result = self->CountRoomFor(kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CCart_EmptyGoodsCapacity(game::simulation::CCart *self)
{
    const int result = self->EmptyGoodsCapacity();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL bool S4R_CCart_AllGoodsSlotsFull(game::simulation::CCart *self)
{
    const bool result = self->AllGoodsSlotsFull();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CCart_HasWork(game::simulation::CCart *self)
{
    const uint8_t result = self->HasWork();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL bool S4R_CCart_ServeGarrisonPlans(game::simulation::CCart *self)
{
    const bool result = self->ServeGarrisonPlans();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CCart_AnnounceDelivery(game::simulation::CCart *self, uint32_t kind, uint32_t amount)
{
    self->AnnounceDelivery(kind, amount);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_CancelDelivery(game::simulation::CCart *self, uint32_t kind, uint32_t amount)
{
    self->CancelDelivery(kind, amount);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_ReceiveGoods(game::simulation::CCart *self, uint32_t kind, uint32_t amount)
{
    self->ReceiveGoods(kind, amount);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL bool S4R_CCart_HasPioneerSlot(game::simulation::CCart *self, uint32_t id)
{
    const bool result = self->HasPioneerSlot(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL bool S4R_CCart_HasCarrierSlot(game::simulation::CCart *self, uint32_t id)
{
    const bool result = self->HasCarrierSlot(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CCart_LockGarrisonSlot(game::simulation::CCart *self, uint32_t id)
{
    self->LockGarrisonSlot(id);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_MoveTo(game::simulation::CCart *self, uint32_t pos)
{
    self->MoveTo(pos);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_MarkCellAndNeighbours(game::simulation::CCart *self, uint32_t pos)
{
    self->MarkCellAndNeighbours(pos);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_CCart_SearchFreeCell(game::simulation::CCart *self, uint32_t, uint32_t)
{
    auto r = self->SearchFreeCell(0u, 0u);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x45FC90 hook: the second-ring search (thiscall, two arguments, ret 8) */
CC_THISCALL uint32_t S4R_CCart_SearchFreeCellSecondRing(game::simulation::CCart *self, uint32_t a, uint32_t b)
{
    auto r = self->SearchFreeCellSecondRing(a, b);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CCart_ApplyDirection(game::simulation::CCart *self, uint32_t flags)
{
    self->ApplyDirection(flags);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_HandleObjectReached(game::simulation::CCart *self, uint32_t objectId)
{
    self->HandleObjectReached(objectId);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_ClearCellAndNeighbours(game::simulation::CCart *self, uint32_t pos)
{
    self->ClearCellAndNeighbours(pos);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_HandleEvent(game::simulation::CCart *self, game::tasks::CEntityEvent *event)
{
    self->HandleEvent(event);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL bool S4R_CCart_TestKindAndNotFoundationCart(game::simulation::CCart *self)
{
    const bool result = self->TestKindAndNotFoundationCart();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL bool S4R_CCart_HasRemovableGarrisonSlot(game::simulation::CCart *self, uint32_t id)
{
    const bool result = self->HasRemovableGarrisonSlot(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CCart_ReleaseGarrisonSlot(game::simulation::CCart *self, uint32_t id)
{
    self->ReleaseGarrisonSlot(id);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_SetFlag128(game::simulation::CCart *self, uint8_t value)
{
    self->SetFlag128(value);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_SetFlag12A(game::simulation::CCart *self, uint8_t value)
{
    self->SetFlag12A(value);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_SetObjectIdA(game::simulation::CCart *self, int32_t id)
{
    self->SetObjectIdA(id);
    S4R_NO_TAIL_JUMP();
}

/* 0x46E7B0 (virtual slot 17): see CCart.hpp. The dword at +0xA8 is kept through a byte pointer, as the other raw offsets of the cart. */
void game::simulation::CCart::SetValueA8(uint32_t gate, int32_t value)
{
    if (gate != 0)
        return;
    objectIdA8 = value;
    if (value > 0)
        AddFlag(ObjectFlags::Bit5);
    else
        RemoveFlag(ObjectFlags::Bit5);
}

CC_THISCALL void S4R_CCart_SetValueA8(game::simulation::CCart *self, uint32_t gate, int32_t value)
{
    self->SetValueA8(gate, value);
    S4R_NO_TAIL_JUMP();
}

/* 0x45FA60 (virtual slot 2): the scalar deleting destructor; see CCart.hpp. The bare destructor 0x45FA90 and the cdecl free 0x4609F0
   are called by address. */
/* 0x45FA90 (thiscall, no arguments; ret 0): DestructorBody (the bare destructor of CCart; the name is a guess). The vtable is set
   to 0x5C9B78. The original's copy loop of the plan list runs zero times (it compares a pointer with itself), so only its end
   store is kept: the plan list's last becomes its first. Each garrison slot gets the record destructor 0x463660 with flags 0, which
   frees nothing. The slot list is emptied and its block freed (operator delete 0x5AFEF6, called even when null); the plan list
   block is freed the same way and its three pointers are zeroed; the slot list's three pointers are zeroed. Then the base destructors run
   (CVehicle::DestroyBase, 0x469250). The EH frame of the original (no catch block) is not reproduced. */
game::simulation::CCart::~CCart()
{
    using FreeFn = void(CC_CDECL *)(void *);
    garrisonPlans.last = garrisonPlans.first;

    /* the original destroys each slot here (0x463660 with flag 0: nothing to do) */
    garrisonSlots.last = garrisonSlots.first;

    const FreeFn freeBlock = msvc6::OperatorDelete;
    freeBlock(garrisonPlans.first);
    garrisonPlans.first = nullptr;
    garrisonPlans.last = nullptr;
    garrisonPlans.end = nullptr;

    freeBlock(garrisonSlots.first);
    garrisonSlots.first = nullptr;
    garrisonSlots.last = nullptr;
    garrisonSlots.end = nullptr;
}

void game::simulation::CCart::DestructorBody()
{
    this->CCart::~CCart();
}

void game::simulation::CCart::operator delete(void *block)
{
    util::BlockPool::FreeShipPool(block);
}

void CC_THISCALL S4R_CCart_DestructorBody(game::simulation::CCart *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

game::simulation::CCart *game::simulation::CCart::DeletingDestructor(unsigned flags)
{
    this->CCart::~CCart();
    if (flags & 1u)
        CCart::operator delete(this);
    return this;
}

CC_THISCALL game::simulation::CCart *S4R_CCart_DeletingDestructor(game::simulation::CCart *self, unsigned flags)
{
    game::simulation::CCart *r = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x45FA50 (virtual slot 0): reads the global dword at 0x62C114; see CCart.hpp. */
uint32_t game::simulation::CCart::ReadGlobal62C114()
{
    return Global62C114();
}

CC_THISCALL uint32_t S4R_CCart_ReadGlobal62C114(game::simulation::CCart *self)
{
    (void)self;
    auto r = game::simulation::CCart::ReadGlobal62C114();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x45FA40, 0x45FA20 and 0x45FA30 (virtual slots 38, 45 and 48): plain no-ops; see CCart.hpp. */
void game::simulation::CCart::NoOp38()
{
}

void game::simulation::CCart::NoOp45(uint32_t arg)
{
    (void)arg;
}

void game::simulation::CCart::NoOp48(uint32_t arg)
{
    (void)arg;
}

CC_THISCALL void S4R_CCart_NoOp38(game::simulation::CCart *self)
{
    self->NoOp38();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_NoOp45(game::simulation::CCart *self, uint32_t arg)
{
    self->NoOp45(arg);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_NoOp48(game::simulation::CCart *self, uint32_t arg)
{
    self->NoOp48(arg);
    S4R_NO_TAIL_JUMP();
}

/* 0x46E7E0 (virtual slot 18): the getter of SetValueA8; see CCart.hpp. */
int32_t game::simulation::CCart::GetValueA8(uint32_t gate) const
{
    if (gate != 0)
        return 0;
    return static_cast<int32_t>(objectIdA8);
}

CC_THISCALL int32_t S4R_CCart_GetValueA8(game::simulation::CCart *self, uint32_t gate)
{
    const int32_t result = self->GetValueA8(gate);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_CCart_GetObjectIdA(game::simulation::CCart *self)
{
    const int32_t result = self->GetObjectIdA();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CCart_SetObjectIdB(game::simulation::CCart *self, int32_t id)
{
    self->SetObjectIdB(id);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int32_t S4R_CCart_GetObjectIdB(game::simulation::CCart *self)
{
    const int32_t result = self->GetObjectIdB();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CCart_SetPending138(game::simulation::CCart *self, int32_t value)
{
    self->SetPending138(value);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int32_t S4R_CCart_GetPending138(game::simulation::CCart *self)
{
    const int32_t result = self->GetPending138();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CCart_ReleaseIfWork(game::simulation::CCart *self)
{
    self->ReleaseIfWork();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_RefreshSectorLink(game::simulation::CCart *self)
{
    self->RefreshSectorLink();
    S4R_NO_TAIL_JUMP();
}

/* 0x462970 (thiscall, no arguments; ret 0): see the header. The building test is the one of BuildingOf (objectIdB 0 is no id). */
void game::simulation::CCart::ReleaseAndNotifyBuilding()
{
    if (objectIdB != 0) {
        ObjectBase *building = CObjectList::Instance()[static_cast<uint32_t>(objectIdB)];
        if (building != nullptr && building->kind == ObjectKind::Building) {
            /* 0x43C6B0 is thiscall (ret 8): its `this` is the building's +0x58 value (the original loads it into ecx), and its
               callees use that ecx as their object. */
            void *owner = static_cast<CBuilding *>(building)->role;
            S4R_KeyPairList_RemoveKind(owner, static_cast<uint32_t>(this->id), 2u);
        }
    }

    if (this->HasFlag(ObjectFlags::Held))
        game::ReleaseFlaggedRecords(this);
    else
        ReleaseCargo();

    S4R_NotifyOwnerObject(this);
}

CC_THISCALL void S4R_CCart_ReleaseAndNotifyBuilding(game::simulation::CCart *self)
{
    self->ReleaseAndNotifyBuilding();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_ReleaseObjectB(game::simulation::CCart *self)
{
    self->ReleaseObjectB();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_NotifyBuildings(game::simulation::CCart *self)
{
    self->NotifyBuildings();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_ApplyObjectA(game::simulation::CCart *self)
{
    self->ApplyObjectA();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_PostPositionEvent(game::simulation::CCart *self, int32_t x, int32_t y, int32_t flag)
{
    (void)flag;
    self->PostPositionEvent(x, y);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_Notify(game::simulation::CCart *self)
{
    self->Notify();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_Step(game::simulation::CCart *self)
{
    self->Step();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_ClearStateFlags(game::simulation::CCart *self)
{
    self->ClearStateFlags();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_UpdateStateFlags(game::simulation::CCart *self)
{
    self->UpdateStateFlags();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL bool S4R_CCart_CountersWithinLimits(game::simulation::CCart *self)
{
    const bool result = self->CountersWithinLimits();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CCart_ReleaseGarrisonSlotAndNotify(game::simulation::CCart *self, uint32_t id)
{
    self->ReleaseGarrisonSlotAndNotify(id);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_ApplyCurrentRecord(game::simulation::CCart *self)
{
    self->ApplyCurrentRecord();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_RemoveIdFromList(game::simulation::CCart *self, uint32_t id)
{
    self->RemoveIdFromList(id);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_NotifyObjectReleased(game::simulation::CCart *self, uint32_t id)
{
    self->NotifyObjectReleased(id);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_DrawSprite(game::simulation::CCart *self)
{
    self->DrawSprite();
    S4R_NO_TAIL_JUMP();
}

/* 0x460C30 (see CCart.hpp). The flag helpers 0x470E50 and 0x46A020 and the graphics object 0xA32A1C are the ship step's (CShip.cpp). */
game::simulation::DrawRecord *game::simulation::CCart::StepAndDraw()
{
    BeginDraw();

    DrawRecord &record = DrawRecord::Instance();
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    uintptr_t *out = reinterpret_cast<uintptr_t *>(&record);
    const game::RaceKind race = Race();

    if (turnDistance != 0) {
        VirtualDrawSprite();
    } else {
        /* HasWork is read before the job word: the job is the word, plus 1 without work */
        const uint32_t job = gfxJob + (HasWork() ? 0u : 1u);
        S4R_GfxGetImage30(gfx, out, static_cast<unsigned>(race), job, static_cast<int8_t>(heading), frame, 0u, 0);
    }

    StoreMoverRecord(record, 4);
    if (HasFlag(ObjectFlags::UnderConstruction)) {
        S4R_GfxGetImage30(gfx, out, static_cast<unsigned>(race), 0x2Eu, 2, 0u, 0u, 0);
        StoreProgress(record);
    }
    MarkSelection(record, game::simulation::SelectionMark::LandVehicle, game::simulation::SelectionMark::LandVehicleAuxiliary);
    return &record;
}

CC_THISCALL game::simulation::DrawRecord *S4R_CCart_StepAndDraw(game::simulation::CCart *self)
{
    game::simulation::DrawRecord *record = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return record;
}

/* the original casts with __RTDynamicCast (0x5B03B0); CastEntity does it for the rebuilt classes */

/* 0x4B7B10 (cdecl, one id; plain ret; static): the vehicle or animal of the id (0x4B7AD0, CObjectList::VehicleWithField14Bit2000000),
   cast with __RTDynamicCast from CVehicle to CCart; null when the object is null or the cast fails */
game::simulation::CCart *game::simulation::CCart::CartOfVehicleId(uint32_t id)
{
    ObjectBase *const object = CObjectList::VehicleWithField14Bit2000000(id);
    if (object == nullptr)
        return nullptr;
    return static_cast<CCart *>(game::simulation::CastEntity(object, game::simulation::CastTarget::Cart));
}

/* 0x4629D0 (thiscall, no arguments; ret 0; CCart vtable slot 40): see the header. The name is a guess. */
void game::simulation::CCart::Slot40()
{
    const unsigned owner = Player();
    const int lo = static_cast<int>(pos.x);
    const int hi = static_cast<int16_t>(pos.y);
    ObjectBase *nearest = FindNearestObject(1, 0x3Cu, owner, lo, hi);

    bool linked = false;
    if (nearest != nullptr) {
        void *first = game::simulation::CastEntity(nearest, game::simulation::CastTarget::Settler);
        if (first != nullptr) {
            game::roles::ISettlerRole *inner = static_cast<CSettler *>(first)->role;
            /* the original casts to CDonkeyRole at run time; the classes have no runtime type data, so the role id is compared */
            auto *const role = inner;
            auto *const second = role != nullptr && static_cast<game::roles::SettlerRoleId>(role->VirtualRoleId()) == game::roles::SettlerRoleId::DONKEY
                ? static_cast<game::roles::settlers::CDonkeyRole *>(role)
                : nullptr;
            if (second != nullptr) {
                const uint32_t firstId = static_cast<CSettler *>(first)->id;
                /* slot 57 (SearchFreeCellSecondRing, ret 8) takes two arguments: 1 and the first object's id. The original pushes
                   this cart's id as a third one, which the callee leaves on the stack; the next call (0x4490A0, ret 8, now
                   AssignWalk) takes it as its second argument, so it is passed there. */
                const uint32_t packed = SearchFreeCellSecondRing(1u, firstId);
                /* 0x4490A0 is CDonkeyRole::AssignWalk (the second cast's target type is CDonkeyRole, 0x629660) */
                second->AssignWalk(packed, static_cast<uint32_t>(id));
                linked = true;
            }
        }
    }

    if (linked) {
        /* the owner is the local player: the message 0x776 with the player and the position (its flags argument is the player) */
        const int player = game::CPlayerManager::LocalPlayer();
        if (static_cast<int>(owner) == player)
            game::CTextMsgHandler::ShowMessageAtFmt(0x776, static_cast<unsigned>(player), lo, hi, 0, 0);
        return;
    }

    /* not linked: the owner is the local player: message 0x9E0, then the logic update with 0x10 */
    const int player = game::CPlayerManager::LocalPlayer();
    if (static_cast<int>(owner) == player)
        game::CTextMsgHandler::ShowMessageAt(0x9E0, player, lo, hi);
    RegisterForLogicUpdate(0x10u);
}

/* 0x460EE0 (thiscall, one argument: the flag byte; ret 4; CCart virtual slot 37): see the header. The original's fs:[0] frame
   only restores the handler chain on exit (no catch), so it is not reproduced. The name is a guess. */
void game::simulation::CCart::Slot37(uint8_t flag)
{
    /* the first store of CountersWithinLimits is overwritten below on both paths; the call is kept for its order */
    ResultSettlementSpace() = CountersWithinLimits() ? 1 : 0;
    ResultIsFoundationCart() = isFoundationCart;

    /* 0x79438A: sectorMatchD5 and, when isFoundationCart is zero, the result of 0x4612D0 */
    if (sectorMatchD5 != 0 && isFoundationCart == 0)
        ResultCanBecomeFoundationCart() = SectorLevelsReached() ? 1 : 0;
    else
        ResultCanBecomeFoundationCart() = 0;

    if (isFoundationCart != 0) {
        /* the garrison plans: 0x79438C is the two counters, 0x794390 the global limit sum; the table at 0x794298 takes words 1 to 3
           of each plan (the plans are 0x14 bytes). Bug of the original fixed: it did not stop at the table's six entries */
        const int32_t limit = RequiredPioneers();
        ResultSettlersInside() = static_cast<uint32_t>(carriersInside) + static_cast<uint32_t>(pioneersInside);
        ResultRequiredSettlers() = RequiredCarriers() + static_cast<uint32_t>(limit);
        ResultSettlementSpace() = RingCellsReachLimit() ? 1 : 0;
        const unsigned planCount = garrisonPlans.Size();
        for (unsigned i = 0; i < planCount && i < kGoodsSlotCount; ++i) {
            const game::garrison::CGarrisonPlan &plan = garrisonPlans.first[i];
            ResultSlotWord0(i) = plan.goodsKind;
            ResultSlotWord1(i) = plan.arrivedCount;
            ResultSlotWord2(i) = plan.announcedCount;
        }
    } else {
        ResultSettlementSpace() = 0;
        ResultSettlersInside() = 0;
        ResultRequiredSettlers() = 0;
        /* the six goods slots: the kind and the count of each (12-byte entries at 0x794298) */
        for (unsigned i = 0; i < kGoodsSlotCount; ++i) {
            ResultSlotWord0(i) = static_cast<uint32_t>(goods[i].kind);
            ResultSlotWord1(i) = static_cast<uint32_t>(goods[i].count);
        }
    }

    /* the event: 0x25C when the flag's low byte is set, else 0x25A; lParam is the CVehicleLoadInfo record at 0x794290 */
    game::roles::settlers::CDonkeyRole::SnapshotSize() = 0x15;
    const unsigned eventType = (flag != 0) ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    engine::CEvn_Event event(eventType, 0, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&game::info::CVehicleLoadInfo::Instance())));
    engine::IEventEngine::Current()->SendAMessage(event);
}

CC_THISCALL void S4R_CCart_Slot37(game::simulation::CCart *self, uint8_t flag)
{
    self->Slot37(flag);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_Slot40(game::simulation::CCart *self)
{
    self->Slot40();
    S4R_NO_TAIL_JUMP();
}

namespace game::simulation {

namespace {

/* the items of the dump: each is written as ' ' value ' ' (the original's chain of operator<< calls). The value is passed in
   the type of the import the original calls: int (the H import), unsigned short (G), unsigned (I) or bool (OutBoolByte, the
   dword pushed as it is, its low byte the bool). */
void DumpInt(io::stream::TextWriter &os, int value)
{
    os << ' ' << value << ' ';
}

void DumpUnsigned(io::stream::TextWriter &os, unsigned value)
{
    os << ' ' << value << ' ';
}

void DumpWord(io::stream::TextWriter &os, uint16_t value)
{
    os << ' ' << value << ' ';
}

void DumpBool(io::stream::TextWriter &os, uint32_t value)
{
    os << ' ';
    os.PutBoolByte(value) << ' ';
}

} /* namespace */

/* 0x460280 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump of a cart (the layout is in CCart.hpp).
   The original's EH frame is not reproduced: no try block, and its one unwind action (0x460270) is a bare ret. */
void CCart::Dump(io::stream::TextWriter &os)
{
    CWheeler::Write(os);
    DumpUnsigned(os, 2u);
    DumpInt(os, pioneersInside);
    DumpInt(os, carriersInside);
    DumpInt(os, pioneersWanted);
    DumpInt(os, carriersWanted);
    DumpBool(os, isFoundationCart);
    DumpBool(os, sectorMatchD5);
    DumpInt(os, arrivedGoodsTotal);
    DumpInt(os, requiredGoodsTotal);                       /* +0xD7 */
    DumpInt(os, valueDC);
    DumpInt(os, kind7CountStart);
    DumpInt(os, count75);
    DumpInt(os, kind14CountStart);
    DumpInt(os, count77);
    DumpWord(os, countedDeliveries);
    DumpWord(os, deliveryTarget);
    DumpWord(os, progressStepPerDelivery);
    DumpWord(os, word7E);
    DumpWord(os, word80);
    /* the float writes its own separators (' ' float ' '); its bits are the float's, not its value */
    os.PutFloatBits(*reinterpret_cast<const uint32_t *>(&progressScale));
    DumpBool(os, flag128);
    DumpBool(os, flag129);
    DumpBool(os, flag12A);
    DumpInt(os, field12C);
    DumpInt(os, objectIdA);
    DumpInt(os, objectIdB);
    DumpInt(os, pending138);
    DumpInt(os, static_cast<int>(lastTask));
    /* the garrison slots: the count (the byte of (last - first) / 0x10), then word0, isLocked (bool), objectId, objectType */
    const uint8_t slotCount = static_cast<uint8_t>(garrisonSlots.Size());
    DumpInt(os, slotCount);
    for (unsigned i = 0; i < slotCount; ++i) {
        const game::garrison::CGarrisonSlot &slot = garrisonSlots.first[i];
        DumpInt(os, static_cast<int>(slot.word0));
        DumpBool(os, slot.isLocked);
        DumpInt(os, static_cast<int>(slot.objectId));
        DumpInt(os, static_cast<int>(slot.objectType));
    }
    /* the garrison plans: the count (the byte of (last - first) / 0x14), then requiredCount, goodsKind, arrivedCount, announcedCount, all ints */
    const uint8_t planCount = static_cast<uint8_t>(garrisonPlans.Size());
    DumpInt(os, planCount);
    for (unsigned i = 0; i < planCount; ++i) {
        const game::garrison::CGarrisonPlan &plan = garrisonPlans.first[i];
        DumpInt(os, static_cast<int>(plan.requiredCount));
        DumpInt(os, static_cast<int>(plan.goodsKind));
        DumpInt(os, static_cast<int>(plan.arrivedCount));
        DumpInt(os, static_cast<int>(plan.announcedCount));
    }
    DumpUnsigned(os, 12u);
    DumpUnsigned(os, 6u);
    for (unsigned i = 0; i < kGoodsSlotCount; ++i) {
        DumpInt(os, goods[i].kind);
        DumpInt(os, goods[i].count);
        DumpInt(os, goods[i].spare);
    }
    DumpBool(os, flag13D);
}

} /* namespace game::simulation */

/* the hook entry of CCart::Dump (0x460280, thiscall, one argument; ret 4; virtual slot 1) */
CC_THISCALL void S4R_CCart_Dump(game::simulation::CCart *self, io::stream::TextWriter *stream)
{
    self->Dump(*stream);
    S4R_NO_TAIL_JUMP();
}

/* the hook entry of CCart::CartOfVehicleId (0x4B7B10, cdecl, one argument; plain ret; static) */
game::simulation::CCart *CC_CDECL S4R_CCart_CartOfVehicleId(uint32_t id)
{
    game::simulation::CCart *const result = game::simulation::CCart::CartOfVehicleId(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CCart_RefillGarrisonFromCounters(game::simulation::CCart *self)
{
    const bool result = self->RefillGarrisonFromCounters();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x45FD40 (thiscall, one argument: the stream; ret 4; returns this): see CCart.hpp. */
game::simulation::CCart::CCart(io::stream::TextReader &stream) : CWheeler(stream) /* 0x46DF80 */
{

    /* the two lists are made empty. The original takes the allocator byte of each from the argument slot, which still
       holds the stream: its low byte. The same slot is the temporary of every 16-bit read below. */
    const uint32_t streamBits = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&stream));
    const uint8_t allocByte = static_cast<uint8_t>(streamBits);
    garrisonSlots.Construct(&allocByte);
    garrisonPlans.Construct(&allocByte);

    /* the original's unwind actions from here: the plan list (0x462FC0), the slot list (0x462F90), then the vehicle base
       (0x45FA80; C++ destroys the base itself). The action of the loop state for the temporary slot (0x460270) is empty. */
    msvc6::UnwindGuard onThrow([&] {
        msvc6::OperatorDelete(garrisonPlans.first);
        garrisonPlans.first = nullptr;
        garrisonPlans.last = nullptr;
        garrisonPlans.end = nullptr;
        msvc6::OperatorDelete(garrisonSlots.first);
        garrisonSlots.first = nullptr;
        garrisonSlots.last = nullptr;
        garrisonSlots.end = nullptr;
    });

    unsigned version = 0;
    stream >> (&version);
    if (version < 1 || version > 2)
        game::persistence::ThrowInvalidEntityVersion();

    short value = static_cast<short>(streamBits);
    const auto readByte = [&]() -> uint8_t {
        stream >> (&value);
        return static_cast<uint8_t>(value);
    };
    const auto readBool = [&](uint8_t &field) { stream >> (reinterpret_cast<bool *>(&field)); };

    pioneersInside = readByte();
    carriersInside = readByte();
    pioneersWanted = readByte();
    carriersWanted = readByte();
    readBool(isFoundationCart);
    readBool(sectorMatchD5);
    arrivedGoodsTotal = readByte();
    requiredGoodsTotal = readByte();
    stream >> (&valueDC);
    kind7CountStart = readByte();
    count75 = readByte();
    kind14CountStart = readByte();
    count77 = readByte();
    stream >> (&countedDeliveries);
    stream >> (&deliveryTarget);
    stream >> (&progressStepPerDelivery);
    stream >> (&word7E);
    stream >> (&word80);
    progressScale = game::roles::ReadFloatToken(stream); /* 0x460200 */
    readBool(flag128);
    readBool(flag129);
    readBool(flag12A);
    stream >> (&field12C);
    stream >> (&objectIdA);
    stream >> (&objectIdB);
    stream >> (&pending138);
    lastTask = static_cast<EntityTaskType>(readByte());

    int slotKind; /* read into objectType of each slot; keeps its value over the slots */
    for (int i = readByte(); i > 0; --i) {
        garrison::CGarrisonSlot slot{};
        stream >> (reinterpret_cast<int *>(&slot.word0));
        readBool(slot.isLocked);
        stream >> (reinterpret_cast<int *>(&slot.objectId));
        stream >> (&slotKind);
        slot.objectType = static_cast<uint32_t>(slotKind);
        S4R_CGarrisonSlotList_InsertN(&garrisonSlots, garrisonSlots.last, 1, &slot); /* 0x462FF0 */
    }

    for (int i = readByte(); i > 0; --i) {
        garrison::CGarrisonPlan plan{};
        stream >> (reinterpret_cast<int *>(&plan.requiredCount));
        stream >> (reinterpret_cast<int *>(&plan.goodsKind));
        stream >> (reinterpret_cast<int *>(&plan.arrivedCount));
        stream >> (reinterpret_cast<int *>(&plan.announcedCount));
        S4R_CGarrisonPlanList_InsertN(&garrisonPlans, garrisonPlans.last, 1, &plan); /* 0x4632F0 */
    }

    unsigned slotSize = 0; /* the dword count of one goods slot as saved (12); not used */
    unsigned savedCount = 0;
    stream >> (&slotSize);
    stream >> (&savedCount);
    const auto readGoods = [&](CartGoodsSlot &slot) {
        stream >> (&slot.kind);
        stream >> (&slot.count);
        stream >> (&slot.spare);
    };
    if (savedCount > kGoodsSlotCount) {
        /* a save with more slots: all are read into a temporary block, the first six are kept */
        CartGoodsSlot *const saved =
            static_cast<CartGoodsSlot *>(msvc6::OperatorNew(savedCount * static_cast<uint32_t>(sizeof(CartGoodsSlot))));
        for (unsigned i = 0; i < savedCount; ++i)
            readGoods(saved[i]);
        for (unsigned i = 0; i < kGoodsSlotCount; ++i)
            goods[i] = saved[i];
        msvc6::OperatorDelete(saved);
    } else {
        for (unsigned i = 0; i < savedCount; ++i)
            readGoods(goods[i]);
    }

    if (version == 2)
        readBool(flag13D);

    UpdateStateFlags(); /* 0x462B60 */
    onThrow.Dismiss();
}

game::simulation::CCart *CC_THISCALL S4R_CCart_ConstructForLoad(game::simulation::CCart *self, io::stream::TextReader *stream)
{
    game::simulation::CCart *const result = new (self) game::simulation::CCart(*stream);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x462D50 (thiscall, no arguments; ret 0): see CCart.hpp. Called last by the constructor 0x45F860 when the creation id is 0x406.
   The unwind actions of the original are not reproduced (its scope table was not decoded). The object-table entries and the settler
   lookups are those of the rebuilt callees. */
void game::simulation::CCart::FillStartingGarrison()
{
    /* the counter bytes take the low bytes of the two globals; the zeroing further down overwrites pioneersWanted and carriersWanted */
    pioneersWanted = static_cast<uint8_t>(RequiredPioneers());
    carriersWanted = static_cast<uint8_t>(RequiredCarriers());
    isFoundationCart = 1;

    /* both lists are emptied: CopyDown with first as the destination and last as the source (the list is then empty) */
    garrisonSlots.CopyDown(garrisonSlots.first, garrisonSlots.last);
    garrisonPlans.CopyDown(garrisonPlans.first, garrisonPlans.last);

    /* three plans, appended at the end: requiredCount = the level, goodsKind = the kind, arrivedCount and announcedCount = the level again, lastDeliveryTick = 0 (the
       listing writes the level to +0, +8 and +0xC of the 20-byte record) */
    const uint32_t boards = static_cast<uint32_t>(RequiredBoards());
    const uint32_t stones = static_cast<uint32_t>(RequiredStones());
    const uint32_t hammers = static_cast<uint32_t>(RequiredHammers());
    const auto insertPlan = [this](uint32_t level, uint32_t kind) {
        const game::garrison::CGarrisonPlan plan{level, kind, level, level, 0};
        garrisonPlans.InsertN(garrisonPlans.last, 1, &plan);
    };
    insertPlan(boards, static_cast<uint32_t>(GoodKind::Board));
    insertPlan(stones, static_cast<uint32_t>(GoodKind::Stone));
    insertPlan(hammers, static_cast<uint32_t>(GoodKind::Hammer));

    /* the limit and the plan count are the low byte of the three levels summed (8-bit adds in the original) */
    const uint8_t levelSum = static_cast<uint8_t>(static_cast<uint8_t>(boards) + static_cast<uint8_t>(stones) +
                                                  static_cast<uint8_t>(hammers));
    requiredGoodsTotal = levelSum;
    arrivedGoodsTotal = levelSum;

    AddFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17); /* the bits 0x30000 of the flags */
    RegisterForLogicUpdate(1);
    currentTask = EntityTaskType::Idle;

    pioneersInside = 0;
    carriersInside = 0;
    pioneersWanted = 0;
    carriersWanted = 0;

    /* one settler per unit of the sum of the two counters (signed; none when the sum is not positive) */
    const int32_t settlerTotal = static_cast<int32_t>(RequiredPioneers()) + static_cast<int32_t>(RequiredCarriers());
    for (int32_t i = 0; i < settlerTotal; ++i) {
        const uint32_t owner = playerAndRace >> 4;
        const uint32_t id = game::simulation::CSettlers::Instance().AddSettler(1, 1, owner, static_cast<uint32_t>(SettlerKind::Pioneer), 0);
        ObjectBase *const settler = game::simulation::CObjectList::Instance()[id];
        if (settler == nullptr || settler->kind != ObjectKind::Settler)
            break;

        game::roles::GoalTable::SendOwnGoal(settler);
        settler->TakeOffMap();   /* virtual slot 14 */
        settler->UnregisterFromLogicUpdate();
        settler->RemoveFlag(ObjectFlags::Visible | ObjectFlags::Selectable);

        game::garrison::CGarrisonSlot slot{};
        slot.word0 = 1;
        slot.isLocked = 1;
        slot.objectId = id;
        slot.objectType = settler->type;
        garrisonSlots.InsertN(garrisonSlots.last, 1, &slot);
        ++pioneersInside;
    }
}

/* 0x462D50 (thiscall, no arguments; ret 0): thunk to CCart::FillStartingGarrison */
void CC_THISCALL S4R_CCart_FillStartingGarrison(game::simulation::CCart *self)
{
    self->FillStartingGarrison();
    S4R_NO_TAIL_JUMP();
}

namespace game::simulation {

int CCart::SaveClassId() { return static_cast<int>(ReadGlobal62C114()); }
void CCart::WriteSaveRecord(io::stream::TextWriter &stream) { Dump(stream); }
void CCart::EntitySlot4() { ReleaseAndNotifyBuilding(); }
DrawRecord *CCart::UpdateImage() { return CCart::StepAndDraw(); }
void CCart::ApplyDamage(int amount) { TakeDamage(amount); }
void CCart::EntitySlot16(int id) { ReleaseGarrisonSlotAndNotify(static_cast<uint32_t>(id)); }
void CCart::ReactToEvent(game::tasks::CEntityEvent *event) { HandleEvent(event); }
bool CCart::VirtualTestKind() { return TestKindAndNotFoundationCart(); }
void CCart::VirtualSlot30(uint32_t first, uint32_t second) { AnnounceDelivery(first, second); }
void CCart::VirtualSlot31(uint32_t argument) { ReleaseGarrisonSlot(argument); }
uint32_t CCart::VirtualSlot32(uint32_t argument)
{
    LockGarrisonSlot(argument);
    return 0;
}
void CCart::VirtualSlot33(uint32_t first, uint32_t second) { ReceiveGoods(first, second); }
void CCart::VirtualSlot34(uint32_t first, uint32_t second) { CancelDelivery(first, second); }
uint32_t CCart::VirtualSlot35(uint32_t first, uint32_t second) { return SearchFreeCell(first, second); }
void CCart::VirtualStepWalk() { Step(); }
void CCart::VirtualSlot37(uint32_t argument) { Slot37(static_cast<uint8_t>(argument)); }
void CCart::VirtualRelinkRoleAndNotify() { Slot40(); }
void CCart::VirtualSetField14Bit2000() { UpdateStateFlags(); }
void CCart::VirtualClearField14Bit2000() { ClearStateFlags(); }
void CCart::VirtualDrawSprite() { DrawSprite(); }
void CCart::VirtualApplyCurrentRecord() { ApplyCurrentRecord(); }
void CCart::VirtualSlot55(uint32_t argument) { MoveTo(argument); }
uint32_t CCart::VirtualSearchFreeCellSecondRing(uint32_t first, uint32_t second) { return SearchFreeCellSecondRing(first, second); }

} /* namespace game::simulation */
