/* game/objects/CCart.hpp - the cart (RTTI CCart, vtable 0x5C9B78). The base is CVehicle (RTTI: CCart derives from CWheeler, which
   derives from CVehicle; CWheeler is not rebuilt). The damage is an override of the object's slot 8. The byte at +0xD4
   chooses the damage path: when it is set, the cart takes the damage
   directly (ObjectBase::SubHealth); otherwise the cart's own predicate, release and notify run (not rebuilt yet).

   The garrison: the cart is allocated with 0x140 bytes (0x46C135, the constructor 0x45F860 sets the fields +0xB0 to +0xDC
   and +0x128 to +0x13D). Its garrison slots are a msvc6::Vector of 0x10-byte CGarrisonSlot records at +0xB0 and its plans a
   Vector of 0x14-byte CGarrisonPlan records at +0xC0 (see game/garrison/). ReleaseGarrison (0x462140) empties the slots. */
#pragma once

#include "config/ConfigVariables.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/info/CVehicleLoadInfo.hpp"
#include "msvc6.h"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/CWheeler.hpp"
#include "game/garrison/CGarrisonSlot.hpp"
#include "game/garrison/CGarrisonPlan.hpp"
#include "game/objects/CartGoodsSlot.hpp"

namespace io::stream { class TextReader; class TextWriter; }

namespace game::simulation {

class CCart final : public CWheeler {
public:
    /* The constructors, 0x45F860 (a new cart) and 0x45FD40 (the load), and the destructor, 0x45FA90. */
    CCart(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished);
    explicit CCart(io::stream::TextReader &stream);
    ~CCart() override;
    static void operator delete(void *block); /* the ship pool */

    /* The virtual table 0x5C9B78: what it changes of CWheeler's, then slot 57. */
    int SaveClassId() override;                                    /* 0: 0x45FA50 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;        /* 1: 0x460280 */
    void EntitySlot4() override;                                   /* 4: 0x462970 */
    DrawRecord *UpdateImage() override;                            /* 5: 0x460C30 */
    void ApplyDamage(int amount) override;                         /* 8: 0x461220 */
    void EntitySlot16(int id) override;                            /* 16: 0x461FF0 */
    void ReactToEvent(game::tasks::CEntityEvent *event) override; /* 27: 0x4611C0 */
    bool VirtualTestKind() override;                               /* 29: 0x462C50 */
    void VirtualSlot30(uint32_t first, uint32_t second) override;  /* 30: 0x462480 */
    void VirtualSlot31(uint32_t argument) override;                /* 31: 0x462010 */
    uint32_t VirtualSlot32(uint32_t argument) override;            /* 32: 0x461DF0 */
    void VirtualSlot33(uint32_t first, uint32_t second) override;  /* 33: 0x4624E0 */
    void VirtualSlot34(uint32_t first, uint32_t second) override;  /* 34: 0x462560 */
    uint32_t VirtualSlot35(uint32_t first, uint32_t second) override; /* 35: 0x45FBD0 */
    void VirtualStepWalk() override;                               /* 36: 0x460DF0 */
    void VirtualSlot37(uint32_t argument) override;                /* 37: 0x460EE0 */
    void VirtualRelinkRoleAndNotify() override;                    /* 40: 0x4629D0 */
    void VirtualSetField14Bit2000() override;                      /* 43: 0x462B60 */
    void VirtualClearField14Bit2000() override;                    /* 44: 0x462C00 */
    void VirtualDrawSprite() override;                             /* 46: 0x460D70 */
    void VirtualApplyCurrentRecord() override;                     /* 47: 0x460A30 */
    void VirtualSlot55(uint32_t argument) override;                /* 55: 0x462C20 */
    virtual uint32_t VirtualSearchFreeCellSecondRing(uint32_t first, uint32_t second); /* 57: 0x45FC90 */

    /* the number of goods slots and the most goods one slot holds */
    static constexpr unsigned kGoodsSlotCount = 6;
    /* not in the original, where a settler walks to its free cell two steps from the cart: the distance from which it
       mounts a foundation cart, and the distance up to which a walk goal counts as one of the cart's cells */
    static constexpr int kMountRange = 4;
    static constexpr int kMountCellRange = 2;
    static constexpr int kGoodsSlotCapacity = 8;
    /* the goods kinds that ReleaseCargo deposits: kinds 0 to 42 */
    static constexpr int kCargoKindCount = 0x2B;



    /* 0x460DF0 (thiscall, no arguments; ret 0). Virtual slot 36 of CCart: the object step of the cart. It sets sectorMatchD5, calls
       slot 43 and, when field14 has 0x600, slot 37 with 1. The current task then selects the arm: WAIT steps the walker (slot 4 with
       the position and 0, then AdvanceWalkResult with 0) when isFoundationCart is 0, otherwise the helpers 0x461BE0 and 0x4623A0 run
       and RegisterForLogicUpdate(0x10); IDLE runs the helpers only when isFoundationCart is set; any other task calls StepWalk when field14
       has 0x2000000, then NotifyBuildings when the task leaves GO, and keeps the task in lastTask. The arms WAIT and IDLE return without
       updating lastTask. */
    void Step();

    /* 0x461BE0 (thiscall, no arguments; ret 0; returns bool in al): refills the garrison from the counters. While pioneersWanted (unsigned)
       is above the index: 0x455CD0 (CSettlers::TakeNearestForVehicle, thiscall on 0x72C450 with the object id and 0x2F) gives a value; when it is positive,
       pioneersWanted goes down and a garrison slot (word0 1, isLocked 0, objectId the value, objectType 0x2F) is inserted at the end of garrisonSlots.
       Then, while carriersWanted is above the index: the eco sector of the cell (TileRecord::EcoSector, 0 gives false) finds the nearest
       flagged object to this position (NearestFlagged slot 1); when one is found it leaves the sector (Remove), must be a settler
       (kind 1; otherwise false), gets event 0x18 (data0 this id) through slot 20, loses the flags 0x200 and 0x2000, carriersWanted goes
       down and a garrison slot (word0 1, isLocked 0, objectId the object id, objectType 1) is inserted. The name is a guess. The original's
       EH frame only writes its state, so it is not reproduced. Called by Step. */
    bool RefillGarrisonFromCounters();

    /* 0x460C30 (thiscall, no arguments; ret 0; returns the result buffer 0x732C98). It is CCart virtual slot 5 (the vtable 0x5C9B78 at
       +0x14); the twin of CWheeler::StepAndDraw (0x46E5E0, slot 5 of CWheeler), which the walk-test load calls 38 times, so the slot is live.
       The caller of the slot is not identified. The cart's twin of CShip::StepAndDraw. The flags 0x794C02 / 0x794BCC run 0x470E50, and 0x46A020 always runs. The speed byte +0x65 selects the
       virtual slot 46 call; otherwise the sprite is drawn with the frame of the low nibble of +0x20, the job of the word +0x26 plus 1
       when HasWork is false, the direction of the byte +0x44 and the frame byte +0x24. Then the globals are set from the record of
       the cell's table, and the state bits 0x1000000 (a second sprite and the word 0x732CF4), 0x200 (kind 0x49, return) and 0x400
       (kind 0x5A) act. The name StepAndDraw is a guess from the behaviour. */
    DrawRecord *StepAndDraw();

    /* 0x462C00 (thiscall, no arguments; ret 0). Virtual slot 44 of CCart. When field14 has 0x400, the bits 0x400 and 0x4000 are cleared;
       otherwise the bit 0x2000 is cleared. The meaning of the bits is not known; the name is a guess. */
    void ClearStateFlags();

    /* 0x462B60 (thiscall, no arguments; ret 0). Virtual slot 43 of CCart. Calls virtual slot 44 (ClearStateFlags) first. Then, unless
       field14 has 0x1000000, the bit 0x4000 is set; the bit 0x2000 is set instead and the function returns when isFoundationCart is set,
       CountersWithinLimits holds, the bytes 0x128, 0x129 and 0x12A are all zero and the dword at +0xA8 is zero. The bit 0x400 is set
       again when field14 had it before the call. The name is a guess. */
    void UpdateStateFlags();

    /* 0x4615C0 (thiscall, no arguments; returns bool). True when isFoundationCart is zero. Otherwise true when the byte pioneersInside
       (+0xD0) is at least the dword at 0x731E98 and arrivedGoodsTotal (+0xD6) is at least the byte at +0xD7. The name is a guess. */
    bool CountersWithinLimits();

    /* 0x461FF0 (thiscall, one argument: the object id; ret 4). Calls virtual slot 31 (ReleaseGarrisonSlot, rebuilt) with the id, then
       NotifyObjectReleased (0x46AA40, rebuilt) with the id. The name is a guess. */
    void ReleaseGarrisonSlotAndNotify(uint32_t id);

    /* 0x460A30 (thiscall, no arguments; ret 0): virtual slot 47 of CCart. Applies the current record (the entry before the index byte
       +0x6C in the table at +0x8C, or null at index 0) through ApplyRecord. For kind 7 it checks the record's position (y at +0xC,
       x at +0xA) with CountersWithinLimits: when that passes, the kind becomes the byte +0x24 of the type data and the walker's
       slot 2 gets the position and 0; otherwise the kind becomes 0x11. Every kind except 0x11 and 7 applies a null record first.
       Virtual slot 36 (the step) runs last. The name is a guess. */
    void ApplyCurrentRecord();

    /* 0x46AA40 (thiscall, one argument: the object id; ret 4). Calls the helper 0x46AB40 (not rebuilt, called by address: the id goes to
       the list at +0x98 through 0x47A140) with the id, then virtual slot 48 (+0xC0) with the id. The name is a guess. */
    void NotifyObjectReleased(uint32_t id);

    /* 0x46AB40 (thiscall, one argument: the object id; ret 4): RemoveIdAndNotify (0x47A140) on the list at +0x98 with the id.
       Called by address from the original NotifyObjectReleased; the rebuilt one uses the list directly. The name is a guess. */
    void RemoveIdFromList(uint32_t id);

    /* 0x460D70 (thiscall, no arguments; ret 0): virtual slot 46 of CCart. Draws the cart's sprite. The table at 0x5CA870 (20-byte
       entries, indexed by the heading byte +0x66 & 0x7F) gives a word (zero: the job is the type's dword +0x1C, otherwise the type's
       dword +0x20 plus the word minus 1), a direction and a frame. When HasWork is false the job grows by 1 (by 8 for a set word).
       GfxGetImage30 (0x586600, rebuilt) then draws from the graphics manager at 0xA32A1C into 0x732C98 with the area's 0 arguments,
       and the dword at 0x732CA4 is cleared. The name is a guess. */
    void DrawSprite();

    /* 0x461220 (thiscall, one argument: the amount; ret 4). Virtual slot 8 of CCart. */
    void TakeDamage(int amount);

    /* 0x462140 (thiscall, no arguments; ret 0): the cart's garrison is released. For each garrison slot (re-read after every
       call): an entity of the slot gets tasks through its vtable slot 20 (0x50); a slot with a flag gets two tasks at the position
       one hex step from the cart (types 0x19 and 0x11 / sub 0xD); a slot without a flag gets one task of type 9 with the cart's
       id, and when the entity's word0C is 1 it is pushed to its eco sector (slot 1) or, without a sector, its id is released.
       Then the slot list is emptied. The name is a guess from the behaviour; the callers are ReleaseCargo and ReleaseGarrisonAndPlans. */
    void ReleaseGarrison();

    /* 0x4625E0 (thiscall, no arguments; ret 0; returns true): each garrison plan with a flag and a count places its goods around the
       cart's position (CPileManager::DepositNear, in chunks of up to eight; the count is zeroed after); then the plan list is
       emptied and the flag bits 0x30000 of field14 are cleared. Called from ReleaseCargo and ReleaseGarrisonAndPlans. */
    bool DepositGarrisonPlans();

    /* 0x461600 (thiscall, no arguments; ret 0; returns true): ReleaseGarrison, then DepositGarrisonPlans. Its callers are not
       identified yet (the name is a guess). */
    /* 0x4623A0 (thiscall, no arguments; ret 0; bool in al): serves the garrison plans at the cart's cell. Name is a guess. */
    bool ServeGarrisonPlans();
    /* 0x462480 (thiscall, two arguments: the kind, then the amount; ret 8; virtual slot 30 of 0x5C9B78): adds the amount to announcedCount
       of the first plan whose goodsKind is the kind. The name is a guess. */
    void AnnounceDelivery(uint32_t kind, uint32_t amount);
    /* 0x462560 (thiscall, two arguments: the kind, then the amount; ret 8; virtual slot 34 of 0x5C9B78): takes the amount from announcedCount
       of the first plan whose goodsKind is the kind and from the byte +0xD6, then calls slot 37 with 1. The name is a guess. */
    void CancelDelivery(uint32_t kind, uint32_t amount);
    /* 0x4624E0 (thiscall, two arguments: the kind, then the amount; ret 8; virtual slot 33 of 0x5C9B78): for the first plan whose
       goodsKind is the kind, adds the amount to arrivedCount (when arrivedCount is not above requiredCount) and to the byte +0xD6, then calls slot 37 with 1.
       The name is a guess. */
    void ReceiveGoods(uint32_t kind, uint32_t amount);
    /* 0x461F50 (thiscall, one argument: the object id; ret 4; no virtual slot): true when a garrison slot (garrisonSlots, +0xB4..)
       has the id at +8 and the value 0x2F at +0xC; false otherwise. The name is a guess. */
    bool HasPioneerSlot(uint32_t id);
    /* 0x461FA0 (thiscall, one argument: the object id; ret 4; no virtual slot): true when a garrison slot (garrisonSlots) has the
       id at +8 and the value 1 at +0xC; false otherwise. The name is a guess. */
    bool HasCarrierSlot(uint32_t id);
    /* 0x4620D0 (thiscall, one argument: the object id; ret 4; no virtual slot): finds the first garrison slot (garrisonSlots) with
       the id at +8; true when its word0 is not 0 and its flag byte at +4 is 0; false otherwise, and false when no slot has the id.
       The name is a guess. */
    bool HasRemovableGarrisonSlot(uint32_t id);
    /* 0x462010 (thiscall, one argument: the object id; ret 4; no virtual slot): when HasRemovableGarrisonSlot(id) holds, counts the
       kind 0x2F slot in pioneersWanted and the kind 1 slot in carriersWanted, removes the first garrison slot with the id, and then calls
       0x469D90 (a ret 4 stub, not rebuilt). Otherwise only 0x469D90 is called. The name is a guess. */
    void ReleaseGarrisonSlot(uint32_t id);
    /* 0x461DF0 (thiscall, one argument: the object id; ret 4; no virtual slot). When isFoundationCart is set, each garrison slot
       with the id gets isLocked = 1; pioneersInside is incremented when HasPioneerSlot(id), carriersInside when HasCarrierSlot(id).
       The object of the id (CObjectList) runs 0x526040, its cell word is cleared and its field14 gets 0x8000; for a kind 1 slot the
       cart's sector record gets 0x49A910 (wordC, -1), and a zero sector of the cart's cell returns without the stub. field14 bit 0x200
       calls 0x4AF230 on 0x794B98. Then 0x47A140 runs on this+0x98, slot 37 with 1. After the loop, 0x469D70 (a ret 4 stub) runs.
       The name is a guess. */
    void LockGarrisonSlot(uint32_t id);
    /* 0x462C20 (thiscall, one argument: the packed position; ret 4; no virtual slot). Sets the position at +0x18, calls virtual slot 49
       with the position, then 0x526010 (the cdecl re-register, hooked as CWalking::Reregister) on this. Last, field14 loses 0x8000 and
       gains 0x2100. The name is a guess. */
    void MoveTo(uint32_t pos);
    /* 0x46E530 (thiscall, one argument: the packed position; ret 4; CCart vtable slot 49, called by MoveTo). Writes the object's
       id (the word at +8) into the cell id table (0x681E08) at y * width + x, then the six neighbour cells (the offsets at
       0x681E20) get the values 1 to 6 in order. The name is a guess. */
    void MarkCellAndNeighbours(uint32_t pos);
    /* 0x46E590 (thiscall, one argument: the packed position; ret 4; CCart vtable slot 50). Clears the cell id word at y * width + x and
       the six neighbour cells (the offsets at 0x681E20). The name is a guess. */
    void ClearCellAndNeighbours(uint32_t pos);
    /* 0x45FBD0 (thiscall, two stack arguments, neither read; ret 8; CCart vtable slot 35). Returns the packed position of the first
       free cell in the ring around the cart's cell (see CCart.cpp), or 0. The name is a guess. */
    uint32_t SearchFreeCell(uint32_t, uint32_t);
    /* Not in the original: whether a settler on its way to the walk goal next to this foundation cart is close enough to
       mount it or hand over its good from where it stands. */
    bool IsWithinMountRange(game::map::MapPosition settler, game::map::MapPosition goal) const;
    /* 0x45FC90 (thiscall, two stack arguments, neither read; ret 8; CCart vtable slot 57). The ring search of SearchFreeCell
       (0x45FBD0) without its gate on the bit 0x2000000 of field14, and with the offsets at index 2 * ((q + 3) % 6) + 0x11 of the table
       at 0x66E6EC (SearchFreeCell reads index + 8). Returns the packed position of the first free cell, or 0. The name is a guess. */
    uint32_t SearchFreeCellSecondRing(uint32_t, uint32_t);
    /* 0x4629D0 (thiscall, no arguments; ret 0; CCart vtable slot 40). Finds the nearest object to the cart's point (0x4BB900, the
       owner nibble of byte +0x20, 0x3C), casts it (__RTDynamicCast) and casts its +0x64 pointer again; with both, the vtable slot 57
       (SearchFreeCellSecondRing) gives a packed cell, and 0x4490A0 gets it with this cart's id. Then the local player's owner gets
       a message (0x776 with the position, or 0x9E0 when neither cast held); otherwise RegisterForLogicUpdate(0x10). The name is a guess. */
    void Slot40();
    /* 0x460EE0 (thiscall, one argument: the flag byte; ret 4; CCart virtual slot 37). The name is a guess. It sets the globals
       0x794388 (the result of CountersWithinLimits, then overwritten), 0x794389 (isFoundationCart), 0x79438A (sectorMatchD5 with
       0x4612D0 when isFoundationCart is zero), then 0x79438C and 0x794390 and a table of 12-byte entries at 0x794298: when
       isFoundationCart is set, the garrison plans of this cart (one entry each, the words 1 to 3 of the plan) and 0x4626F0 for
       0x794388; otherwise the six goods slots (kind and count). It sets 0x794294 to 0x15 and posts the event 0x25C (flag low byte
       set) or 0x25A with the record at 0x794290 (CVehicleLoadInfo) as its lParam. */
    void Slot37(uint8_t flag);
    /* 0x46E400 (thiscall, one argument: the flags; ret 4; CCart vtable slot 54). Moves the cart by the direction given by the low nibble
       of the flags (see CCart.cpp) and updates the flags byte at +0x64. The name is a guess. */
    void ApplyDirection(uint32_t flags);
    /* 0x46E100 (thiscall, one argument: the object id; ret 4; CCart vtable slot 56). Connects the cart with an object of kind 2 or 4
       that it reaches (see CCart.cpp). The name is a guess. */
    void HandleObjectReached(uint32_t objectId);
    /* 0x462C50 (thiscall, no arguments; returns bool). True when 0x46AA00 (CVehicle's kind and flag test, hooked) holds and isFoundationCart
       is zero. The name is a guess. */
    bool TestKindAndNotFoundationCart();
    /* 0x4611C0 (thiscall, one argument: the event; ret 4). For the events 9 and 7 with the event's data0 equal to objectIdA, Notify
       (0x461930) runs; with data0 equal to objectIdB, ReleaseObjectB (0x461A20) runs. For the event 0x11 with type 0xD, field12C
       gets the position. Last, the base handler 0x46E230 runs with the event (by address). The name is a guess. */
    void HandleEvent(game::tasks::CEntityEvent *event);
    bool ReleaseGarrisonAndPlans();

    /* 0x461180 (thiscall, no arguments; returns bool in al; ret 0). When isFoundationCart is zero it returns false. Otherwise, when
       RingCellsReachLimit (0x4626F0) is true: ClaimRingCells (0x462830), then ReleaseGarrisonAndPlans, then ReplaceWithPile
       (0x461280) run and it returns true. Otherwise false. Called by address from CNetInputProcessor (event 0x1393, slot 10).
       The name is a guess. */
    bool FoundSettlement();

    /* 0x4626F0 (thiscall, no arguments; returns bool in al; ret 0). Counts the cells of the 37-cell ring around the cart's cell
       (offsets 0x66E6EC, the last index is the word 0x66E5CA = 36) that take part: the cell is inside the map, its tile has the sector
       of the cart's cell, its owner nibble is the cart's owner or zero, its flag byte (0x681CF0) bit 0 is clear and its cell word
       (0x681E08) is zero. True when 28 cells take part. Called by Slot37 and FoundSettlement. The name is a guess. */
    bool RingCellsReachLimit() const;

    /* 0x462830 (thiscall, no arguments; ret 0). The same ring as RingCellsReachLimit, but only the sector and the owner nibble are
       tested (no flag or cell word test). Each cell that passes gets the cart's owner through CTiling::ChangeCellOwner (slot 7 of
       the tiling object at 0x5F916C). The sector of a cell is read through CTiling::SectorOfCell (0x462940, the sector of the tile of
       (x, y)). The name is a guess. */
    void ClaimRingCells();

    /* 0x461280 (thiscall, no arguments; ret 0; returns true in al). CPileManager::Create at the cart's position (pile kind 7, the
       amount of the global 0x731E68 (not named yet), role kind 3, zeros for the rest). Then the flag bit 0x100 (ObjectFlags::Visible,
       a guess) is cleared and the cart's id is removed through the stdcall 0x46C350 (rebuilt, RemoveAndKill). The flags are read after
       the pile creation, as the original does. The name is a guess. */
    bool ReplaceWithPile();

    /* 0x461090 (thiscall, no arguments; returns bool in al; ret 0). Its fs:[0] frame (the handler pushed is 0x5B3D28) only holds the
       local task event; the frame is not reproduced, and the listing has no catch. When isFoundationCart is zero it returns false.
       Otherwise each garrison slot with isLocked zero and a non-zero word0 gets the task of type 9 with this cart's id (data0) through the
       vtable slot 20 of its object (CObjectList, the objectId), then ReleaseGarrisonAndPlans runs and it returns true. Called by address
       from CNetInputProcessor (event 0x1395, slot 12). The name is a guess. */
    bool DisbandFoundationCart();

    /* 0x461350 (thiscall, no arguments; returns bool in al; ret 0). Returns false when isFoundationCart is set or sectorMatchD5 is zero,
       and when the cart's cell has no eco sector. Otherwise the three sector sums (SectorChainSum with index 7, 0x20 and 0x12) are
       compared with the dwords 0x731E88, 0x731EA8 and 0x731EB8: the first sum below its value posts the message 0x9A2, 0x9A3 or 0x9A0
       (ShowMessageAt with the owner and the position) when the owner is the local player, and the function returns false. When all three
       reach their values: pioneersWanted and carriersWanted get the BYTES 0x731E98 and 0x731E78, arrivedGoodsTotal becomes 0, isFoundationCart becomes 1,
       the garrison slots and the plans are emptied (CopyDown), three plans are inserted (requiredCount = the dword at 0x731E88 / 0x731EA8 /
       0x731EB8, goodsKind = 7 / 0x20 / 0x12, the rest zero), requiredGoodsTotal becomes the low byte of the three dwords summed, the bits 0x30000
       are set in the flags, the id is removed from the selection (CInputProcessor::RemoveId, 0x4AF230), RegisterForLogicUpdate(0x10) runs,
       currentTask becomes 0x1B, and it returns true. The name is a guess. */
    bool BecomeFoundationCart();

    /* 0x462D50 (thiscall, no arguments; ret 0): the starting garrison of a cart made with the creation id 0x406 (the constructor 0x45F860
       calls it last). The name is a guess. It sets pioneersWanted and carriersWanted to the low bytes of the dwords 0x731E98 and 0x731E78 and
       isFoundationCart to 1, empties the slot and plan lists (CopyDown with first as dest and last as src), inserts three plans
       (requiredCount = the dword 0x731E88 / 0x731EA8 / 0x731EB8, goodsKind = 7 / 0x20 / 0x12, the rest zero), sets requiredGoodsTotal and arrivedGoodsTotal
       to the low byte of the three dwords summed, sets the bits 0x30000 of the flags, RegisterForLogicUpdate(1), currentTask 0x1B, and
       zeroes pioneersInside to carriersWanted. Then, for each of the N = [0x731E98] + [0x731E78] (signed; none when N <= 0) settlers: CSettlers
       AddSettler(1, 1, the owner, 0x2F, 0) returns an id; the object at that id must be a settler, else the loop stops. The settler gets
       GoalTable::SendOwnGoal, its virtual slot 14, UnregisterFromLogicUpdate, and loses the bits 0x100 and 0x2000 of its flags. A slot
       {word0 1, isLocked 1, objectId the id, objectType the object's type} is appended to the slot list and pioneersInside is incremented. The unwind
       actions of the original are not reproduced. */
    void FillStartingGarrison();

    /* 0x4612D0 (thiscall, no arguments; returns bool in al; ret 0). False when the cart's cell has no eco sector; otherwise true only when
       SectorChainSum(7) >= [0x731E88], SectorChainSum(0x20) >= [0x731EA8] and SectorChainSum(0x12) >= [0x731EB8] (signed compares).
       Called by Slot37 (the sector flag 0x79438A). The name is a guess. */
    bool SectorLevelsReached();

    /* 0x460AF0 (thiscall, no arguments; ret 0): the cargo is released. For each goods kind (0 to 42) the goods of the kind are
       deposited around the cart in chunks of up to eight (CPileManager::DepositNear), each chunk removed from the slots; then
       DepositGarrisonPlans, ReleaseGarrison, and the flag bits 0x30000 of field14 are cleared. Called from TakeDamage. */
    void ReleaseCargo();

    /* 0x461620 (thiscall, one argument: the kind; ret 4): the number of goods of that kind in all slots. */
    int CountGoods(int kind) const;

    /* 0x461650 (thiscall, two arguments: the kind and the amount; ret 8): adds the amount to the slots, first the slots of that
       kind (up to eight each), then the empty slots (the kind is stored); the flag bits 0x30000 of field14 are set for each slot
       that holds goods. Then the flags are updated by HasWork and the byte +0x13D (see the code). Returns the amount left over. */
    int AddGoods(int kind, int amount);

    /* 0x461730 (thiscall, two arguments: the kind and the amount; ret 8): takes up to the amount from the slots of that kind (a slot
       that becomes empty loses its kind), then the flags are updated. Returns the amount that was not taken. */
    int RemoveGoods(int kind, int amount);

    /* 0x4617A0 (thiscall, one argument: the kind; ret 4): true when a slot is empty or a slot of that kind has room. */
    bool CanAcceptGoods(int kind) const;

    /* 0x4617E0 (thiscall, one argument: the kind; ret 4): the room (8 minus the count) of the slots of that kind. */
    int CountRoomFor(int kind) const;

    /* 0x461820 (thiscall, no arguments; ret 0): eight for each empty slot. */
    int EmptyGoodsCapacity() const;

    /* 0x461840 (thiscall, no arguments; ret 0): true when every slot has a kind and is full. */
    bool AllGoodsSlotsFull() const;

    /* 0x461870 (thiscall, no arguments; ret 0): the work predicate. True when a slot holds goods, or a garrison plan has a positive
       word2, or a garrison slot has a non-zero isLocked byte (the byte value is returned, as the original does). */
    uint8_t HasWork() const;

    /* the small accessors of the cart's state (the names are guesses from their use; the notify 0x461930 calls them by address) */
    /* 0x461BC0 (thiscall, one argument; ret 4): the byte at +0x128 */
    void SetFlag128(uint8_t value);
    /* 0x461BD0 (thiscall, one argument; ret 4): the byte at +0x12A */
    void SetFlag12A(uint8_t value);
    /* 0x461910 (thiscall, one argument; ret 4): the object id at +0x130 */
    void SetObjectIdA(int32_t id);
    /* 0x461920 (thiscall, no arguments; ret 0): the object id at +0x130 */
    int32_t GetObjectIdA() const;

    /* 0x46E7B0 (thiscall, two arguments; ret 8). Virtual slot 17 of CCart. When the first argument is 0, the dword at +0xA8 gets the
       second argument, and the bit 0x20 of the state dword at +0x14 is set when that value is above 0 and cleared otherwise. With a
       nonzero first argument nothing changes. The name is a guess from the behaviour. */
    void SetValueA8(uint32_t gate, int32_t value);

    /* 0x46E7E0 (thiscall, one argument; ret 4). Virtual slot 18 of CCart, the getter of SetValueA8. When the argument is 0 it returns
       the dword at +0xA8; otherwise 0. The name is a guess from the behaviour. */
    int32_t GetValueA8(uint32_t gate) const;

    /* 0x45FA90 (thiscall, no arguments; ret 0): the bare destructor body of CCart (the name is a guess). It frees the garrison
       slot and plan blocks and runs CVehicle::DestroyBase (0x469250); see CCart.cpp. */
    void DestructorBody();

    /* 0x45FA60 (thiscall, one argument, the flags; ret 4). Virtual slot 2 of CCart: the scalar deleting destructor. The destructor body
       DestructorBody (0x45FA90) runs first. Then, when bit 1 of flags is set, the object is freed through
       0x4609F0 (cdecl, the pool free list). It returns this. */
    CCart *DeletingDestructor(unsigned flags);

    /* 0x45FA50 (thiscall, no arguments; ret 0). Virtual slot 0 of CCart. It returns the dword at the global 0x62C114, which nothing else
       in the rebuild names yet. It does not use this, so it is static. The name is a guess. */
    static uint32_t ReadGlobal62C114();
    /* the dword at 0x62C114, returned by ReadGlobal62C114; its meaning is not known yet */
    static uint32_t &Global62C114() { return reinterpret_cast<uint32_t &>(::game::persistence::PersistentClassIds::cart); }
    /* the int32 reads of the thresholds of BecomeFoundationCart and SectorLevelsReached (0x731E88, 0x731EA8, 0x731EB8); the
       uint32 and uint8 reads of the same addresses stay raw. The names are guesses from their use. */
    static int32_t &RequiredBoards() { return ::config::ConfigVariables::Value(::config::ConfigVariable::FoundationCart_AmountOfBoards); }
    static int32_t &RequiredStones() { return ::config::ConfigVariables::Value(::config::ConfigVariable::FoundationCart_AmountOfStones); }
    static int32_t &RequiredHammers() { return ::config::ConfigVariables::Value(::config::ConfigVariable::FoundationCart_AmountOfHammer); }
    /* the amount of the pile that ReplaceWithPile creates (0x731E68) */
    static int32_t &PileAmount() { return ::config::ConfigVariables::Value(::config::ConfigVariable::FoundationCart_AmountOfRecycledBoard); }
    /* the counter limit of CountersWithinLimits (0x731E98); the byte read of the same address stays raw */
    static int32_t &RequiredPioneers() { return ::config::ConfigVariables::Value(::config::ConfigVariable::FoundationCart_AmountOfPioneers); }
    /* the dword at 0x731E78 that Slot37 adds to the counter limit (the name is a guess) */
    static uint32_t &RequiredCarriers() { return reinterpret_cast<uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::FoundationCart_AmountOfCarrier)); }
    /* the result block that Slot37 writes (0x794294..0x794390). The names are guesses from the writes; the same addresses are
       the donkey role's snapshot in CDonkeyRole.hpp, so the two meanings are not yet proven to be one. */
    /* the count at 0x794294 is CDonkeyRole::SnapshotSize() (the same dword) */
    static uint32_t &ResultSlotWord0(unsigned i) { return reinterpret_cast<uint32_t &>(::game::info::CVehicleLoadInfo::Instance().goods[i].kind); }
    static uint32_t &ResultSlotWord1(unsigned i) { return reinterpret_cast<uint32_t &>(::game::info::CVehicleLoadInfo::Instance().goods[i].current); }
    static uint32_t &ResultSlotWord2(unsigned i) { return reinterpret_cast<uint32_t &>(::game::info::CVehicleLoadInfo::Instance().goods[i].maximum); }
    static uint8_t &ResultSettlementSpace() { return ::game::info::CVehicleLoadInfo::Instance().hasSettlementSpace; }
    static uint8_t &ResultIsFoundationCart() { return ::game::info::CVehicleLoadInfo::Instance().isFoundationCart; }
    static uint8_t &ResultCanBecomeFoundationCart() { return ::game::info::CVehicleLoadInfo::Instance().canBecomeFoundationCart; }
    static uint32_t &ResultSettlersInside() { return ::game::info::CVehicleLoadInfo::Instance().settlersInside; }
    static uint32_t &ResultRequiredSettlers() { return ::game::info::CVehicleLoadInfo::Instance().requiredSettlers; }
    /* 0x4B7B10 (cdecl, one id, plain ret; static): the object of the id when it is a vehicle (CObjectList::VehicleWithField14Bit2000000,
       0x4B7AD0), cast by __RTDynamicCast from CVehicle (0x62C198) to CCart (0x62C1C8); null when there is none or the cast fails.
       The original's name is not known; the target is CCart, not CVehicle. */
    static CCart *CartOfVehicleId(uint32_t id);
    /* 0x45FA40 (thiscall, no arguments; ret 0). Virtual slot 38 of CCart. It does nothing. The name is a guess. */
    void NoOp38();
    /* 0x45FA20 (thiscall, one argument; ret 4). Virtual slot 45 of CCart. It does nothing. The name is a guess. */
    void NoOp45(uint32_t arg);
    /* 0x45FA30 (thiscall, one argument; ret 4). Virtual slot 48 of CCart. It does nothing. The name is a guess. */
    void NoOp48(uint32_t arg);
    /* 0x461A00 (thiscall, one argument; ret 4): the object id at +0x134 */
    void SetObjectIdB(int32_t id);
    /* 0x461A10 (thiscall, no arguments; ret 0): the object id at +0x134 */
    int32_t GetObjectIdB() const;
    /* 0x461B80 (thiscall, one argument; ret 4): stores the value at +0x138; a zero value also clears the id at +0x130 when that id is set */
    void SetPending138(int32_t value);
    /* 0x461BB0 (thiscall, no arguments; ret 0): the value at +0x138 */
    int32_t GetPending138() const;

    /* 0x460AD0 (thiscall, no arguments; ret 0): ReleaseCargo when HasWork is true. */
    void ReleaseIfWork();

    /* 0x462970 (thiscall, no arguments; ret 0): when objectIdB names a building (kind 8), 0x43C6B0 is called with this cart's
       id and kind 2 (the original's ecx for it is ignored there). Then ReleaseFlaggedRecords (0x462CA0) when bit 0x8000 of
       field14 is set, otherwise ReleaseCargo (0x460AF0). Last, the original 0x46E0D0 with this. The name is a guess from the
       behaviour. */
    void ReleaseAndNotifyBuilding();

    /* 0x460B60 (thiscall, no arguments; ret 0): the cart's cell is looked up (x and y from field12C when it is positive, else from the
       position). When the cell's sector record and the cart's own cell's record have the same sector (the high word), ReleaseIfWork,
       the notify 0x46AB60 (x, y, 0) and the four setters run (flag128 and flag12A to 0, objectIdA and objectIdB to 0); otherwise
       0x46AB60 runs and field12C becomes -1. The name is a guess. */
    void RefreshSectorLink();

    /* 0x461A20 (thiscall, no arguments; ret 0): objectIdB is cleared; when flag128 is set, the role of the building that had that id
       gets the task of 0x43D230 (id, 3), then SetPending138(0) and RefreshSectorLink. */
    void ReleaseObjectB();

    /* 0x461A80 (thiscall, no arguments; ret 0): the buildings of objectIdB (when flag128 is set) and of objectIdA and objectIdB (when
       flag12A is set) get the tasks of 0x43C630 / 0x43C670 (id, 3); the flag12A is cleared after the objectIdA task. */
    void NotifyBuildings();

    /* 0x461B30 (thiscall, no arguments; ret 0): when objectIdA is set, the building's word at +0x4C gives x (low word) and y (high
       word); flag128 is cleared, flag12A is set, and 0x46AB60 (x, y, 0) runs. The original reads the word without a check of the
       building (a null building crashes there, as before). */
    void ApplyObjectA();

    /* 0x46AB60 (thiscall, three arguments; ret 0xC; the third, a flag, is not read): posts the event 0x11 / type 0xD with the position
       (x in the low word, y in the high word) to the cart through its vtable slot 20 (0x50). */
    void PostPositionEvent(int32_t x, int32_t y);

    /* 0x461930 (thiscall, no arguments; ret 0): the notify after a cart's release (TakeDamage calls it). It sets objectIdA from the
       old objectIdB (the building of the old objectIdB gets 0x43CFC0 with (id, 3, flag13D) and ApplyObjectA), or, without a building,
       ReleaseIfWork; then SetPending138(0) and RefreshSectorLink. */
    void Notify();

    /* 0x460280 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump of a cart. CWheeler::Write (0x46E030,
       called on this) runs first. Then ' ' 2u ' ' and the fields, each as ' ' value ' ' (see CCart.cpp for the imports): the
       counters +0xD0..+0xD3 (int), the bools +0xD4 and +0xD5, +0xD6 and +0xD7 (int), the dword at +0xDC (int), the CVehicle bytes
       +0x74..+0x77 (int), the words +0x78..+0x80 (unsigned short), the float bits of +0x84 (OutFloatBits), the flags +0x128,
       +0x129 and +0x12A (bool), the ids and value +0x12C..+0x138 and the kind +0x13C (int). Then the garrison slots (count, then
       word0, isLocked as bool, objectId, objectType), the plans (count, then requiredCount, goodsKind, arrivedCount, announcedCount as ints), 12u, 6u, the six goods
       slots (kind, count, spare) and the bool +0x13D. The EH frame (handler 0x5B3CE8) is not reproduced: no try block, and its
       only unwind action (0x460270) is a bare ret. */
    void Dump(io::stream::TextWriter &stream);

    /* 0x45FD40 (thiscall, one argument: the stream; ret 4; returns this): the cart from a save. The wheeler loader
       (CWheeler::ConstructForLoad) runs first, then the two garrison lists are made empty and the vtable 0x5C9B78 is set. The
       version must be 1 or 2, otherwise the entity-version error throws; version 2 adds flag13D. UpdateStateFlags runs last. */

    /* 0x45F860 (thiscall, seven stack arguments: the id, y, player, vehicleId, the creation id, heading, allocatorByte; ret 0x1C; returns this): the
       constructor of a new cart: the wheeled base (CWheeler::ConstructCreated, the kind 5 for the creation id 0x406), the garrison lists
       with the allocator byte allocatorByte, the fields, the vtable 0x5C9B78, sectorMatchD5, the goods slots, UpdateStateFlags and, for 0x406, the
       starting garrison (CCart_ConstructCreated.cpp) */

    /* the fields, by the original's offsets; the CVehicle part is inherited (size 0xA4, with heading at +0x44 and the flags word at +0x6E) */
    game::garrison::CGarrisonSlotList garrisonSlots; /* +0xB0: the slots (alloc byte, first +0xB4, last +0xB8, end +0xBC) */
    game::garrison::CGarrisonPlanList garrisonPlans; /* +0xC0: the plans (first +0xC4, last +0xC8, end +0xCC) */
    uint8_t  pioneersInside;     /* +0xD0: pioneers that have entered the foundation cart */
    uint8_t  carriersInside;     /* +0xD1 */
    uint8_t  pioneersWanted;     /* +0xD2: pioneers still to be called; a released garrison slot raises it again */
    uint8_t  carriersWanted;     /* +0xD3 */
    uint8_t  isFoundationCart;   /* +0xD4: also selects the damage path */
    uint8_t  sectorMatchD5;      /* +0xD5: set by the step from the sector comparison (a guess) */
    uint8_t  arrivedGoodsTotal;  /* +0xD6: over all plans; CancelDelivery lowers it too, though a cancelled delivery never arrived */
    uint8_t  requiredGoodsTotal; /* +0xD7 */
    uint8_t  padD8[0xDC - 0xD8];
    int32_t  valueDC;        /* +0xDC: saved and loaded (meaning not known) */
    CartGoodsSlot goods[kGoodsSlotCount]; /* +0xE0: the six goods slots (0x48 bytes, to +0x128) */
    uint8_t  flag128;        /* +0x128: a byte set by SetFlag128 (0x461BC0); read by the notify 0x461930 (not rebuilt yet) */
    uint8_t  flag129;        /* +0x129: a bool saved and loaded; UpdateStateFlags tests it */
    uint8_t  flag12A;        /* +0x12A: a byte set by SetFlag12A (0x461BD0) */
    uint8_t  pad12B[0x12C - 0x12B];
    int32_t  field12C;       /* +0x12C: a signed word (set to -1 by 0x460C1C, not rebuilt) */
    int32_t  objectIdA;      /* +0x130: an object id (the CObjectList); set by SetObjectIdA (0x461910), read by SetPending138 */
    int32_t  objectIdB;      /* +0x134: an object id (the CObjectList); set by SetObjectIdB (0x461A00) */
    int32_t  pending138;     /* +0x138: a value set by SetPending138 (0x461B80) and read by GetPending138 (0x461BB0) */
    game::tasks::EntityTaskType lastTask; /* +0x13C: kept by Step (0x460DF0); NotifyBuildings runs when it leaves GO */
    uint8_t  flag13D;        /* +0x13D: a byte that AddGoods reads (its meaning is not known) */
    uint8_t  pad13E[0x140 - 0x13E];
};

static_assert(offsetof(CCart, heading) == 0x44, "heading");
static_assert(offsetof(CCart, garrisonSlots) == 0xB0, "garrisonSlots");
static_assert(offsetof(CCart, garrisonPlans) == 0xC0, "garrisonPlans");
static_assert(offsetof(CCart, pioneersWanted) == 0xD2, "pioneersWanted");
static_assert(offsetof(CCart, requiredGoodsTotal) == 0xD7, "requiredGoodsTotal");
static_assert(offsetof(CCart, carriersWanted) == 0xD3, "carriersWanted");
static_assert(offsetof(CCart, isFoundationCart) == 0xD4, "isFoundationCart");
static_assert(offsetof(CCart, arrivedGoodsTotal) == 0xD6, "arrivedGoodsTotal");
static_assert(offsetof(CCart, valueDC) == 0xDC, "valueDC");
static_assert(offsetof(CCart, goods) == 0xE0, "goods");
static_assert(offsetof(CCart, flag129) == 0x129, "flag129");
static_assert(offsetof(CCart, field12C) == 0x12C, "field12C");
static_assert(offsetof(CCart, flag13D) == 0x13D, "flag13D");
static_assert(offsetof(CCart, lastTask) == 0x13C, "lastTask");
static_assert(sizeof(CCart) == 0x140, "the cart object is 0x140 bytes");

}

/* the hook entries (thiscall; ret 4 and ret 0) */
game::simulation::CCart *CC_THISCALL S4R_CCart_ConstructForLoad(game::simulation::CCart *self, io::stream::TextReader *stream); /* 0x45FD40 (ret 4) */
/* 0x45F860 (thiscall, seven stack arguments; ret 0x1C; returns this): the hook thunk of CCart::ConstructCreated */
game::simulation::CCart *CC_THISCALL S4R_CCart_ConstructCreated(game::simulation::CCart *self, int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished);
void CC_THISCALL S4R_CCart_TakeDamage(game::simulation::CCart *self, int amount);
void CC_THISCALL S4R_CCart_ReleaseGarrison(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_FillStartingGarrison(game::simulation::CCart *self); /* 0x462D50 (ret 0) */
bool CC_THISCALL S4R_CCart_DepositGarrisonPlans(game::simulation::CCart *self);
bool CC_THISCALL S4R_CCart_ServeGarrisonPlans(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_AnnounceDelivery(game::simulation::CCart *self, uint32_t kind, uint32_t amount);
void CC_THISCALL S4R_CCart_CancelDelivery(game::simulation::CCart *self, uint32_t kind, uint32_t amount);
void CC_THISCALL S4R_CCart_ReceiveGoods(game::simulation::CCart *self, uint32_t kind, uint32_t amount);
bool CC_THISCALL S4R_CCart_HasPioneerSlot(game::simulation::CCart *self, uint32_t id);
bool CC_THISCALL S4R_CCart_HasCarrierSlot(game::simulation::CCart *self, uint32_t id);
bool CC_THISCALL S4R_CCart_HasRemovableGarrisonSlot(game::simulation::CCart *self, uint32_t id);
void CC_THISCALL S4R_CCart_ReleaseGarrisonSlot(game::simulation::CCart *self, uint32_t id);
void CC_THISCALL S4R_CCart_LockGarrisonSlot(game::simulation::CCart *self, uint32_t id);
void CC_THISCALL S4R_CCart_MoveTo(game::simulation::CCart *self, uint32_t pos);
void CC_THISCALL S4R_CCart_MarkCellAndNeighbours(game::simulation::CCart *self, uint32_t pos);
void CC_THISCALL S4R_CCart_ClearCellAndNeighbours(game::simulation::CCart *self, uint32_t pos);
uint32_t CC_THISCALL S4R_CCart_SearchFreeCell(game::simulation::CCart *self, uint32_t, uint32_t);
uint32_t CC_THISCALL S4R_CCart_SearchFreeCellSecondRing(game::simulation::CCart *self, uint32_t, uint32_t);
void CC_THISCALL S4R_CCart_Slot40(game::simulation::CCart *self); /* 0x4629D0 */
void CC_THISCALL S4R_CCart_Slot37(game::simulation::CCart *self, uint8_t flag); /* 0x460EE0 (ret 4) */
void CC_THISCALL S4R_CCart_ApplyDirection(game::simulation::CCart *self, uint32_t flags);
void CC_THISCALL S4R_CCart_HandleObjectReached(game::simulation::CCart *self, uint32_t objectId);
bool CC_THISCALL S4R_CCart_TestKindAndNotFoundationCart(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_HandleEvent(game::simulation::CCart *self, game::tasks::CEntityEvent *event);
bool CC_THISCALL S4R_CCart_ReleaseGarrisonAndPlans(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_ReleaseCargo(game::simulation::CCart *self);
bool CC_THISCALL S4R_CCart_FoundSettlement(game::simulation::CCart *self); /* 0x461180 (ret 0; bool) */
bool CC_THISCALL S4R_CCart_RingCellsReachLimit(game::simulation::CCart *self); /* 0x4626F0 (ret 0; bool) */
void CC_THISCALL S4R_CCart_ClaimRingCells(game::simulation::CCart *self); /* 0x462830 (ret 0) */
bool CC_THISCALL S4R_CCart_ReplaceWithPile(game::simulation::CCart *self); /* 0x461280 (ret 0; bool) */
bool CC_THISCALL S4R_CCart_DisbandFoundationCart(game::simulation::CCart *self); /* 0x461090 (ret 0; bool; EH frame not reproduced) */
bool CC_THISCALL S4R_CCart_BecomeFoundationCart(game::simulation::CCart *self); /* 0x461350 (ret 0; bool) */
bool CC_THISCALL S4R_CCart_SectorLevelsReached(game::simulation::CCart *self); /* 0x4612D0 (ret 0; bool) */
int CC_THISCALL S4R_CCart_CountGoods(game::simulation::CCart *self, int kind);
int CC_THISCALL S4R_CCart_AddGoods(game::simulation::CCart *self, int kind, int amount);
int CC_THISCALL S4R_CCart_RemoveGoods(game::simulation::CCart *self, int kind, int amount);
bool CC_THISCALL S4R_CCart_CanAcceptGoods(game::simulation::CCart *self, int kind);
int CC_THISCALL S4R_CCart_CountRoomFor(game::simulation::CCart *self, int kind);
int CC_THISCALL S4R_CCart_EmptyGoodsCapacity(game::simulation::CCart *self);
bool CC_THISCALL S4R_CCart_AllGoodsSlotsFull(game::simulation::CCart *self);
uint8_t CC_THISCALL S4R_CCart_HasWork(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_SetFlag128(game::simulation::CCart *self, uint8_t value);
void CC_THISCALL S4R_CCart_SetFlag12A(game::simulation::CCart *self, uint8_t value);
void CC_THISCALL S4R_CCart_SetObjectIdA(game::simulation::CCart *self, int32_t id);
int32_t CC_THISCALL S4R_CCart_GetObjectIdA(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_SetValueA8(game::simulation::CCart *self, uint32_t gate, int32_t value);
game::simulation::CCart *CC_THISCALL S4R_CCart_DeletingDestructor(game::simulation::CCart *self, unsigned flags);
void CC_THISCALL S4R_CCart_DestructorBody(game::simulation::CCart *self); /* 0x45FA90 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CCart_ReadGlobal62C114(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_NoOp38(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_NoOp45(game::simulation::CCart *self, uint32_t arg);
void CC_THISCALL S4R_CCart_NoOp48(game::simulation::CCart *self, uint32_t arg);
int32_t CC_THISCALL S4R_CCart_GetValueA8(game::simulation::CCart *self, uint32_t gate);
void CC_THISCALL S4R_CCart_SetObjectIdB(game::simulation::CCart *self, int32_t id);
int32_t CC_THISCALL S4R_CCart_GetObjectIdB(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_SetPending138(game::simulation::CCart *self, int32_t value);
int32_t CC_THISCALL S4R_CCart_GetPending138(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_ReleaseIfWork(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_ReleaseAndNotifyBuilding(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_RefreshSectorLink(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_ReleaseObjectB(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_NotifyBuildings(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_ApplyObjectA(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_PostPositionEvent(game::simulation::CCart *self, int32_t x, int32_t y, int32_t flag);
void CC_THISCALL S4R_CCart_Notify(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_Step(game::simulation::CCart *self);
game::simulation::DrawRecord *CC_THISCALL S4R_CCart_StepAndDraw(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_ClearStateFlags(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_UpdateStateFlags(game::simulation::CCart *self);
bool CC_THISCALL S4R_CCart_CountersWithinLimits(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_ReleaseGarrisonSlotAndNotify(game::simulation::CCart *self, uint32_t id);
void CC_THISCALL S4R_CCart_ApplyCurrentRecord(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_NotifyObjectReleased(game::simulation::CCart *self, uint32_t id);
void CC_THISCALL S4R_CCart_RemoveIdFromList(game::simulation::CCart *self, uint32_t id);
bool CC_THISCALL S4R_CCart_RefillGarrisonFromCounters(game::simulation::CCart *self); /* 0x461BE0 */
void CC_THISCALL S4R_CCart_DrawSprite(game::simulation::CCart *self);
void CC_THISCALL S4R_CCart_Dump(game::simulation::CCart *self, io::stream::TextWriter *stream); /* 0x460280 (slot 1) */
game::simulation::CCart *CC_CDECL S4R_CCart_CartOfVehicleId(uint32_t id); /* 0x4B7B10 (cdecl, plain ret) */
