/* game/objects/CTransportShip.hpp - the transport ship of the map (vtable 0x5CA698; a vehicle of the ship family, so a CVehicle).
   Its virtual slot 5 (0x468E20) runs the ship step 0x467600 (not rebuilt), then, when the state word at +0x14 has bit 10 (mask 0x400)
   set, stores the health frame (CVehicle::HealthFrame) in the byte at 0x732CAC; it returns the address 0x732C98. The inheritance from
   CVehicle is taken from the ship family's place in the vehicle layer, the layout of the ship's own fields is not decoded. */
#ifndef S4R_CTRANSPORTSHIP_HPP
#define S4R_CTRANSPORTSHIP_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/CShip.hpp"
#include "game/objects/TransportCargo.hpp"

namespace game::simulation {

class CTransportShip final : public CShip {
public:
    /* The constructors, 0x467E40 and 0x467F50; the destructor body (0x467F00) is only the ship's. */
    CTransportShip(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished);
    explicit CTransportShip(io::stream::TextReader &stream);
    static void operator delete(void *block); /* 0x468510: the pool */

    /* The virtual table 0x5CA698: what it changes of CShip's. */
    int SaveClassId() override;                                   /* 0: 0x467ED0 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;        /* 1: 0x4682C0 */
    DrawRecord *UpdateImage() override;                            /* 5: 0x468E20 */
    void ReactToEvent(game::tasks::CEntityEvent *event) override; /* 27: 0x468CF0 */
    void VirtualStepWalk() override;                               /* 36: 0x468C00 */
    void VirtualSlot37(uint32_t argument) override;                /* 37: 0x468D60 */
    void VirtualApplyCurrentRecord() override;                     /* 47: 0x468D40 */

    /* the dword at 0x62C30C: the transport ship's type id, returned by the slot 0 getter (0x467ED0); the name is a guess */
    static uint32_t &Global62C30C() { return reinterpret_cast<uint32_t &>(::game::persistence::PersistentClassIds::transportShip); }
    /* 0x467E40 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct, the transport ship constructor. The ship
       constructor 0x467400 (CShip, not rebuilt; called by address) runs first with the seven arguments. Then the ship's kind
       byte (CVehicle::kindByte) goes to kindByteBC, the flags and the cargo keys and counts are zeroed, and
       the vtable 0x5CA698 goes to +0. */

    /* 0x468E20 (thiscall, no arguments; ret 0): virtual slot 5 of CTransportShip 0x5CA698. Calls the ship step 0x467600 with this,
       then, when the state word at +0x14 has mask 0x400 set, stores the low byte of HealthFrame() at 0x732CAC. Returns 0x732C98
       (the address of a result the caller reads; its name is not known). */
    DrawRecord *StepAndDraw();

    /* 0x467F10 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. See CTransportShip.cpp */

    /* 0x467ED0 (thiscall, no arguments; ret 0; CTransportShip vtable slot 0): returns the dword of the global 0x62C30C. The
       global is unnamed; the name is a guess, as for CCart::ReadGlobal62C114. */
    static uint32_t ReadGlobal62C30C();

    /* 0x467EE0 (thiscall, one argument: the flags, bit 0 frees; ret 4; slot 2): the deleting destructor. The vtable is set to
       CTransportShip 0x5CA698, the ship destructor 0x467500 (CShip::DestroyShip) runs, and bit 0 frees the object through the
       allocator's free path 0x468510 (util::BlockPool::FreeShipPool). Returns this. */
    CTransportShip *DeletingDestructor(unsigned flags);

    /* 0x4682C0 (thiscall, one argument: the stream; ret 4; slot 1): the save side of the transport ship. CShip::Write runs first
       (CShip::Write, 0x4675A0). Then each field is written as ' ' value ' ': the version 4 (unsigned), the ints at +0xA8, +0xAC,
       +0xB0, the bool +0xB4, the bool +0xB5, the int +0xB8, the byte +0xBC as an int, eight elements of 12 bytes from +0xC0 (each
       element writes its fields +4, +8, +0 as ints), the bool +0xBD, the int +0x120 and the bool +0x124. The field names are
       guesses; the layout is taken from the disassembly. */
    void Write(io::stream::TextWriter &stream);

    /* 0x468550 (thiscall, one argument: the key; ret 4): sums the counts of the eight 12-byte elements from +0xC0 whose key
       (the dword at +0) equals the argument; each element's count is the dword at +4. Called by the flag helper 0x468A40 for the
       keys 0 to 0x2A. The name is a guess. */
    uint32_t SumCountsForKey(uint32_t key);

    /* 0x468610 (thiscall, two arguments: the key and the amount; ret 8): takes up to amount from each element whose key matches,
       the count at +4 going down by the taken part; an element whose count reaches 0 gets key 0. The amount left over is returned.
       When the state word at +0x14 has bit 0x400, virtual slot 37 runs with 1. Called by DrainAllKeys (0x468A60).
       The name is a guess. */
    uint32_t ConsumeCountForKey(uint32_t key, uint32_t amount);

    /* 0x468580 (thiscall, two arguments: the key and the amount; ret 8; returns the amount left, in eax). The same shape as
       ConsumeCountForKey: each element with the key takes min(8 - count, amount) (signed); then each element with key 0 takes
       min(amount, 8) (signed) and gets the key. When the state word at +0x14 has bit 0x400, slot 37 runs with 1. The name is a guess. */
    uint32_t AddCountForKey(uint32_t key, uint32_t amount);

    /* 0x4687A0 (thiscall, one argument: the key; ret 4; returns bool): true when one element has the key and a positive count (signed).
       The name is a guess. */
    bool HasCountForKey(uint32_t key);

    /* 0x4686B0 (thiscall, one argument: the key; ret 4; returns the room in eax): the sum of 8 - count over the elements whose key
       is the argument, each only when 8 - count is positive (signed). The name is a guess. */
    int32_t RoomForKey(uint32_t key);

    /* 0x468E50 (thiscall, one argument: the flag byte; ret 4; void in the port): stores the flag at +0xBD. A zero flag also stores 0 at
       +0x120. A nonzero flag clears the mask 0x30000 of the state word (+0x14) and moves +0x120: 0 or 2 becomes 1, 1 becomes 2, another
       value stays. The eax left at the ret is not reproduced: the callers 0x43F5B5 and 0x441949 do not read it. The name is a guess. */
    void SetFlagBD(uint8_t flag);

    /* 0x467F00 (thiscall, no arguments; ret 0): stores the vtable 0x5CA698 at +0, then the ship destructor body 0x467500 (CShip::DestroyShip). */
    void DtorBody();

    /* 0x468EC0 (thiscall, no arguments; ret 0; eax is 0 at the ret, the hook returns 0): clears signedCountMode and targetIdSelector, then sets the
       drain bits 0x30000 of the state word (+0x14). The opposite of DrainAllKeys, which clears them. The name is a guess. */
    void ArmCargoDrain();

    /* 0x4686F0 (thiscall, no arguments; ret 0; returns eax): 8 for each of the eight cargo elements whose key (dword +0) is 0.
       The name is a guess. */
    uint32_t FreeSlotCapacity() const;

    /* 0x468780 (thiscall, no arguments; returns bool; ret 0): true when any of the eight elements has a nonzero count.
       The flag helper 0x468A40 runs its drain only when this is true. The name is a guess. */
    bool HasAnyCount();

    /* 0x468A60 (thiscall, no arguments; ret 0): for each key from 0 to 0x2A whose SumCountsForKey is nonzero,
       ConsumeCountForKey(key, sum) runs. Then the bits 0x30000 of the state word at +0x14 are cleared. The name is a guess. */
    void DrainAllKeys();

    /* 0x468A40 (thiscall, no arguments; ret 0): runs DrainAllKeys when HasAnyCount is true. Called from DispatchPendingTasks
       when the byte +0x124 was set. The name is a guess. */
    void DrainIfAnyCount();

    /* 0x468670 (thiscall, one argument: the key; ret 4; returns bool): true when one of the eight elements has key 0 (free), or the
       element whose key is the argument has a count below 8 (8 - count > 0, signed). The scan answers at the first such element.
       The name is a guess. */
    bool CanAcceptKey(uint32_t key);

    /* 0x468710 (thiscall, no arguments; ret 0; returns bool): when signedCountMode is set, the scan adds the counts (signed) and counts the
       positive ones; true as soon as the total reaches 0x10 or two elements are positive; false at the end. When signedCountMode is zero:
       false at the first element with key 0 or with 8 - count > 0 (signed); true when all eight pass. So true means the list is full
       (the trading building's dispatch test). The name is a guess. */
    bool IsLoadFull();

    /* 0x468D60 (virtual slot 37, one argument: the byte at +4, ret 4): the cargo notification. The byte 0x794389 is cleared and the
       record CVehicleLoadInfo (0x794290) gets firstDword 0x16 and the eight (key, count) pairs of the elements at +0xC0 (the key at
       record +0x08 + 12k, the count at +0x0C + 12k). Then the event 0x25C runs when the argument is nonzero, else 0x25A, with the
       record as its lParam. The original keeps an SEH frame around the event; the event's destructor is trivial, so none is kept.
       The name is a guess. */
    void SendCargoEvent(bool alt);

    /* 0x4687F0 (thiscall, no arguments; ret 0): the second dispatch step of the ship step (StepTimerAndWalker runs it when the byte
       +0x64 has mask 0x40). When the id at +0xA8 is nonzero, the object of that id gets 0x43D230 with (the object's pointer at +0x58,
       the id word at +0x08, 1); an object that is not kind 8 is treated as null, and the original's read of [null + 0x58] is kept.
       Then 0x4687D0 runs with 0. When the id at +0xAC is nonzero: an object of kind 8 gets 0x4688A0 with 0, 0x4687D0 with the id,
       0x43CFC0 with (+0x58 pointer, the id word, 1, the byte +0xBD), and 0x4689F0; otherwise DrainIfAnyCount runs. In both
       cases the last steps are 0x468BC0 with 0 and 0x468AC0. The name is a guess. */
    void RunSecondaryDispatch();
    /* 0x4688C0 (thiscall, no arguments; ret 0): the id at +0xAC is read and cleared (0x4688A0 with 0). When the byte at +0xB4 is
       set, the object at the table entry of that id (kind 8, else null) gets 0x43D230 with the id word and 1, then 0x468BC0 with 0
       and 0x468AC0 run. The table entry is read without the zero check of TransportObjectOfId, as the original does. The name is
       a guess. */
    void ClearSecondaryIdAndDispatch();

    /* 0x468D40 (thiscall, no arguments; ret 0; slot 47): the ship's record step. CShip::ApplyCurrentRecord (0x4677B0) runs
       first, then the kind byte at +0x67 is copied to the byte at +0xBC. The name is a guess from the two steps. */
    void ApplyCurrentRecordAndCopyKind();

    /* 0x468CF0 (thiscall, one argument: the event; ret 4; CTransportShip vtable slot 27). For an event of type 9 or 7, the event's
       data0 is compared with the int at +0xA8, and when equal the helper 0x4687F0 runs; then it is compared with the int at +0xAC,
       and when equal the helper 0x4688C0 runs. Then the ship's event handler (CShip::HandleEvent, 0x46A8F0) runs with the event. The
       helpers are not rebuilt; they are called at their addresses. The name is a guess. */
    void HandleEvent(const game::tasks::CEntityEvent *ev);

    /* 0x468C00 (thiscall, no arguments; ret 0; CTransportShip vtable slot 36, which overrides CShip::StepTimerAndWalker). The timer
       at +0xA4 is compared with the clock (the dword at +0x20 of the object at 0xA32A04) plus the constant at 0x5CA4DC (0x14). When it
       has run out, FindNearbyMarkedObject runs, its id goes to AddHealthStep when found, and the timer becomes the clock. Then virtual
       slot 37 runs with 1 when the state word at +0x14 has mask 0x400. The kind byte (+0x67) picks the walk: kind 6 sets the byte
       +0xBC to 6 and runs StepWalk; kind 0x11 runs StepWalk unless GetDwordB8 is 3 or 4; kind 0x1B runs StepRecordRing. Then, when
       the kind byte differs from +0xBC and +0xBC is 6, the helper 0x468930 runs (not rebuilt; called at its address). When the byte +0x64
       has mask 0x40, the event helper 0x4687F0 runs. +0xBC takes the kind byte. The name is the one of the CShip step; the body is
       the transport's own. */
    void StepTimerAndWalker();

    /* 0x468930 (thiscall, no arguments; ret 0; called by StepTimerAndWalker, and by other transport code at its address). Three
       guarded task dispatches for the ship's id word at +0x08: when the byte +0xB4 is set and the table entry of the id at +0xAC is
       an object of kind 8, DispatchTaskKindA runs with that object's pointer (+0x58), the id and 1. When the byte +0xB5 is set, the
       same kind-8 test for the id at +0xA8 runs DispatchTaskKindA, and the test for the id at +0xAC runs DispatchTaskKindB. The
       ids are looked up in CObjectList; an id of 0 is skipped. Then, when the byte +0x124 is set, it is cleared and the
       DrainIfAnyCount (0x468A40) runs. The name is a guess. */
    void DispatchPendingTasks();

    /* 0x468AC0 (thiscall, no arguments; ret 0; not virtual): reads the dword at +0xB0 first, then DrainIfAnyCount runs, then the
       position event of CCart::PostPositionEvent (0x46AB60, called on the ship) with x = the low word and y = the high word (signed)
       of that dword. Then SetByteB4 and SetByteB5 get 0, SetIdA8 and SetIdAC get 0, and the byte +0x124 is set (a drain at the next
       dispatch). Its eax at the ret is 0 (from SetIdAC). The name is a guess. */
    uint32_t ResetSecondaryDispatch(); /* eax is 0 at the ret */

    /* 0x4689F0 (thiscall, no arguments; ret 0; not virtual): when objectIdA8 is nonzero, the object of that id (kind 8, else null) gives
       its point at +0x50. SetByteB4(0) and SetByteB5(1) run on the ship, then CCart::PostPositionEvent of that point (x the low word, y
       the high word, signed). The eax at the ret is the event's result and is not reproduced: the port is void. RunSecondaryDispatch
       ignores it; ClearShipTarget (0x43FBB0) returns void. A null object reads address 0x50, as the original does. The name is a guess. */
    void PostPositionOfIdA8();

    /* 0x468B20 (thiscall, no arguments; ret 0; eax = 0 at the ret): PostTargetPointAndSwapIds (the name is a guess). See
       CTransportShip_PostTargetPoint.cpp. */
    uint32_t PostTargetPointAndSwapIds();

    /* 0x468A90 (thiscall, one argument: the id; ret 4; not virtual): when the object of the id is kind 8, its point at +0x4C is stored
       in targetPoint, the point that ResetSecondaryDispatch posts. The eax at the ret (the object) is not reproduced: the only caller,
       ClearShipTarget, does not read it. The name is a guess. */
    void SetPointB0FromObject(uint32_t id);

    /* 0x4687D0 (thiscall, one argument: the id; ret 4; a direct call, not a vtable slot): stores the dword at +0xA8, the
       first id of the secondary dispatch (the id RunSecondaryDispatch and HandleEvent compare with). The name is a guess. */
    void SetIdA8(uint32_t value);

    /* 0x4688A0 (thiscall, one argument: the id; ret 4; a direct call, not a vtable slot): stores the dword at +0xAC, the
       second id of the secondary dispatch. The name is a guess. */
    void SetIdAC(uint32_t value);

    /* 0x4688B0 (thiscall, no arguments; ret 0; eax = the dword at +0xAC): the second id of the secondary dispatch, read only. */
    uint32_t GetObjectIdAC() const;

    /* 0x4687E0 (thiscall, no arguments; ret 0; eax = the dword at +0xA8): the first id of the secondary dispatch, read only.
       The twin of GetObjectIdAC. The name is a guess from SetIdA8. */
    uint32_t GetObjectIdA8() const;

    /* 0x468920 (thiscall, no arguments; ret 0; void): an empty body with no caller in the image, between ClearSecondaryIdAndDispatch
       (0x4688C0) and DispatchPendingTasks (0x468930). The name only says it is a no-op; the purpose is not known. */
    void NoOpUnreferenced();

    uint32_t objectIdA8;   /* +0xA8: the first id of the secondary dispatch */
    uint32_t objectIdAC;   /* +0xAC: the second id */
    uint32_t targetPoint;      /* +0xB0: the point (x low word, y high word) that ResetSecondaryDispatch posts; set by SetPointB0FromObject */
    uint8_t  pendingTaskOnIdAc;       /* +0xB4: a kind-A task for the building of objectIdAC is pending (DispatchPendingTasks) */
    uint8_t  pendingSecondaryTasks;       /* +0xB5: kind-A and kind-B tasks for the buildings of objectIdA8 and objectIdAC are pending */
    uint8_t  padB6[2];
    uint32_t loadState;      /* +0xB8: the load state the owner tasks set (3 and 4 stop the walk) */
    uint8_t  kindByteBC;   /* +0xBC: the kind byte of the last step */
    uint8_t  signedCountMode;       /* +0xBD: set by SetFlagBD; IsLoadFull then adds the counts as signed values (a guess from that use) */
    uint8_t  padBE[2];
    TransportCargo cargo[8];       /* +0xC0 */
    uint32_t targetIdSelector;     /* +0x120: 1 selects objectIdAC, 2 selects objectIdA8 (PostTargetPoint, SetFlagBD); 0 none */
    uint8_t  drainCargoRequested;      /* +0x124: set to drain the cargo at the next dispatch (DispatchPendingTasks clears it) */
};
static_assert(offsetof(CTransportShip, objectIdA8) == 0xA8, "objectIdA8");
static_assert(offsetof(CTransportShip, pendingTaskOnIdAc) == 0xB4, "pendingTaskOnIdAc");
static_assert(offsetof(CTransportShip, loadState) == 0xB8, "loadState");
static_assert(offsetof(CTransportShip, signedCountMode) == 0xBD, "signedCountMode");
static_assert(offsetof(CTransportShip, targetIdSelector) == 0x120, "targetIdSelector");
static_assert(offsetof(CTransportShip, drainCargoRequested) == 0x124, "drainCargoRequested");

}

/* the hook entries (thiscall) */
game::simulation::DrawRecord *CC_THISCALL S4R_CTransportShip_StepAndDraw(game::simulation::CTransportShip *self);
uint32_t CC_THISCALL S4R_CTransportShip_ReadGlobal62C30C(game::simulation::CTransportShip *self);
game::simulation::CTransportShip *CC_THISCALL S4R_CTransportShip_DeletingDestructor(game::simulation::CTransportShip *self, unsigned flags);
void CC_THISCALL S4R_CTransportShip_Write(game::simulation::CTransportShip *self, io::stream::TextWriter *stream);
uint32_t CC_THISCALL S4R_CTransportShip_SumCountsForKey(game::simulation::CTransportShip *self, uint32_t key);
uint32_t CC_THISCALL S4R_CTransportShip_ConsumeCountForKey(game::simulation::CTransportShip *self, uint32_t key, uint32_t amount);
bool CC_THISCALL S4R_CTransportShip_HasAnyCount(game::simulation::CTransportShip *self);
void CC_THISCALL S4R_CTransportShip_DrainAllKeys(game::simulation::CTransportShip *self);
void CC_THISCALL S4R_CTransportShip_DtorBody(game::simulation::CTransportShip *self); /* 0x467F00 (ret 0) */
uint32_t CC_THISCALL S4R_CTransportShip_ArmCargoDrain(game::simulation::CTransportShip *self); /* 0x468EC0 (ret 0) */
uint32_t CC_THISCALL S4R_CTransportShip_FreeSlotCapacity(game::simulation::CTransportShip *self); /* 0x4686F0 (ret 0) */
void CC_THISCALL S4R_CTransportShip_DrainIfAnyCount(game::simulation::CTransportShip *self);
bool CC_THISCALL S4R_CTransportShip_CanAcceptKey(game::simulation::CTransportShip *self, uint32_t key); /* 0x468670 (ret 4) */
bool CC_THISCALL S4R_CTransportShip_IsLoadFull(game::simulation::CTransportShip *self); /* 0x468710 (ret 0) */
void CC_THISCALL S4R_CTransportShip_SendCargoEvent(game::simulation::CTransportShip *self, bool alt);
void CC_THISCALL S4R_CTransportShip_RunSecondaryDispatch(game::simulation::CTransportShip *self);
void CC_THISCALL S4R_CTransportShip_ClearSecondaryIdAndDispatch(game::simulation::CTransportShip *self);
void CC_THISCALL S4R_CTransportShip_ApplyCurrentRecordAndCopyKind(game::simulation::CTransportShip *self);
void CC_THISCALL S4R_CTransportShip_HandleEvent(game::simulation::CTransportShip *self, const game::tasks::CEntityEvent *ev);
void CC_THISCALL S4R_CTransportShip_StepTimerAndWalker(game::simulation::CTransportShip *self);
void CC_THISCALL S4R_CTransportShip_DispatchPendingTasks(game::simulation::CTransportShip *self);
void CC_THISCALL S4R_CTransportShip_SetIdA8(game::simulation::CTransportShip *self, uint32_t value); /* 0x4687D0 (ret 4) */
void CC_THISCALL S4R_CTransportShip_SetIdAC(game::simulation::CTransportShip *self, uint32_t value); /* 0x4688A0 (ret 4) */
uint32_t CC_THISCALL S4R_CTransportShip_GetObjectIdAC(game::simulation::CTransportShip *self); /* 0x4688B0 (ret 0; eax = +0xAC) */
uint32_t CC_THISCALL S4R_CTransportShip_GetObjectIdA8(game::simulation::CTransportShip *self); /* 0x4687E0 (ret 0; eax = +0xA8) */
void CC_THISCALL S4R_CTransportShip_NoOpUnreferenced(game::simulation::CTransportShip *self); /* 0x468920 (ret 0) */
uint32_t CC_THISCALL S4R_CTransportShip_ResetSecondaryDispatch(game::simulation::CTransportShip *self); /* 0x468AC0 (ret 0) */
uint32_t CC_THISCALL S4R_CTransportShip_PostTargetPointAndSwapIds(game::simulation::CTransportShip *self); /* 0x468B20 (ret 0) */
void CC_THISCALL S4R_CTransportShip_PostPositionOfIdA8(game::simulation::CTransportShip *self); /* 0x4689F0 (ret 0) */
void CC_THISCALL S4R_CTransportShip_SetPointB0FromObject(game::simulation::CTransportShip *self, uint32_t id); /* 0x468A90 (ret 4) */
uint32_t CC_THISCALL S4R_CTransportShip_AddCountForKey(game::simulation::CTransportShip *self, uint32_t key, uint32_t amount); /* 0x468580 (ret 8) */
bool CC_THISCALL S4R_CTransportShip_HasCountForKey(game::simulation::CTransportShip *self, uint32_t key); /* 0x4687A0 (ret 4) */
int32_t CC_THISCALL S4R_CTransportShip_RoomForKey(game::simulation::CTransportShip *self, uint32_t key); /* 0x4686B0 (ret 4) */
void CC_THISCALL S4R_CTransportShip_SetFlagBD(game::simulation::CTransportShip *self, uint8_t flag); /* 0x468E50 (ret 4) */

game::simulation::CTransportShip *CC_THISCALL S4R_CTransportShip_ConstructForLoad(game::simulation::CTransportShip *self, void *stream); /* 0x467F10 (ret 4) */

game::simulation::CTransportShip *CC_THISCALL S4R_CTransportShip_Construct(game::simulation::CTransportShip *self, int32_t x,
                                                                          uint32_t y, uint32_t player, uint32_t id,
                                                                          uint32_t type, uint32_t heading, uint32_t finished); /* 0x467E40 (thiscall, ret 0x1C) */

#endif
