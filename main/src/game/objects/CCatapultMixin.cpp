/**
 * @file CCatapultMixin.cpp
 * @brief CCatapultMixin (the catapult's mixin sub-object, see CCatapultMixin.hpp)
 * @details
 *   CCatapultMixin::Slot1 (0x4641E0), Slot2 (0x464190) and Slot3 (0x464210): the mixin's virtual slots 1 to 3.
 *   Each one forwards to the owning vehicle at this-0xB0 (CVehicle::AdvanceWalkResult, TurnTowardObject, SetGfxJob and
 *   ObjectBase::RegisterForLogicUpdate, all rebuilt) and to the walker at owner+0x54 (CVehicle::walker, a CWalking).
 *   The walker's virtual slot 3 (0x523EA0, one argument) and slot 4 (0x524700, two arguments) are called by their vtable
 *   index, as the original does.
 */
#include "game/ai/AIMaskTables.hpp"
#include "game/map/BlockList.hpp"
#include "game/map/CellObjectRecord.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/roles/CWarriorBehavior.hpp"
#include "s4.h"
#include "game/objects/CCatapultMixin.hpp"
#include "game/simulation/OwnerNotify.hpp"
#include "game/movement/CWalking.hpp"
#include "game/map/Landscape.hpp"
#include "game/CellOffsetTable.hpp"
#include "util/PointAcceptedForKind.hpp"
#include "game/map/HexDistance.hpp"
#include "game/map/MapPosition.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/settlers/CCarrierRole.hpp"
#include "game/roles/settlers/CDonkeyRole.hpp"
#include "game/objects/CSettler.hpp"

namespace game::simulation {

namespace {

/* the mixin sits 0xB0 bytes into the catapult (the constructor 0x463700 stores the mixin vtable at owner+0xB0) */
constexpr uintptr_t kOwnerOffset = 0xB0;

/* the owner vehicle of a mixin */
CVehicle *OwnerOf(CCatapultMixin *self)
{
    return reinterpret_cast<CVehicle *>(reinterpret_cast<uint8_t *>(self) - kOwnerOffset);
}

}

/* 0x4641E0 (thiscall, one stack argument, not read; ret 4): virtual slot 1. The walker's slot 3 gets the owner's packed
   position (+0x18) and returns a result; AdvanceWalkResult gets that result and the flag 0 (the first push of the original
   stays on the stack after the walker call, because the walker's slot 3 pops only its one argument). Then the owner's
   byte +0x64 is returned. */
uint32_t CCatapultMixin::Slot1(uint32_t unusedA)
{
    (void)unusedA;
    CVehicle *owner = OwnerOf(this);
    game::movement::CWalking *w = owner->walker;
    const int walkResult = w->CallWalk(static_cast<int>(owner->pos));
    owner->AdvanceWalkResult(static_cast<uint32_t>(walkResult), 0);
    return owner->flags64;
}

/* 0x464190 (thiscall, one stack argument, not read; ret 4): virtual slot 2. Inside the map (the owner's y word, read as signed,
   and its x word, both unsigned below the map size at 0x6829A8) the walker's slot 4 gets the position and 0; its result goes to
   AdvanceWalkResult with the flag 0. The byte +0x64 is returned in both cases. */
uint32_t CCatapultMixin::Slot2(uint32_t unusedA)
{
    (void)unusedA;
    CVehicle *owner = OwnerOf(this);
    const int pos = static_cast<int>(owner->pos);
    const game::map::MapPosition position(pos);
    const uint32_t mapSize = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    if (static_cast<uint32_t>(position.Y()) < mapSize && static_cast<uint32_t>(position.X()) < mapSize) {
        game::movement::CWalking *w = owner->walker;
        const int walkResult = w->CallScan(pos, 0);
        owner->AdvanceWalkResult(static_cast<uint32_t>(walkResult), 0);
    }
    return owner->flags64;
}

/* 0x464210 (thiscall, three stack arguments; ret 0xC): virtual slot 3. The second argument is an object id. The owner turns
   toward it and its graphics job becomes 0x23; then the logic update is registered with the turn distance (+0x65) plus the
   byte +0x69 (read after the two calls, which change it), and the kind byte becomes 0x10. The order of the kind store and the
   registration does not change the values: the kind is not read by the registration. */
void CCatapultMixin::Slot3(uint32_t unusedA, uint32_t id, uint32_t unusedC)
{
    (void)unusedA;
    (void)unusedC;
    CVehicle *owner = OwnerOf(this);
    owner->TurnTowardObject(static_cast<int>(id));
    owner->SetGfxJob(0x23);
    const uint32_t sum = static_cast<uint32_t>(owner->turnDistance) + static_cast<uint32_t>(owner->gfxFrameCount);
    owner->kindByte = 0x10;
    owner->RegisterForLogicUpdate(sum);
}

namespace {

/* the role of a settler object (the role pointer at +0x64) and its role id (the role's virtual slot 18, offset 0x48) */
game::roles::ISettlerRole *RoleOf(const game::simulation::ObjectBase *settler)
{
    return static_cast<const game::simulation::CSettler *>(settler)->role;
}

int RoleIdOf(game::roles::ISettlerRole *role)
{
    return static_cast<int>(role->CallRoleId());
}

}

/* 0x464250 (thiscall, one stack argument, not read; ret 4): virtual slot 4. The index word (+0x1C of the mixin, owner+0xCC) is
   read signed; an index above zero takes the object of the shared list (CObjectList). An object of kind 1 with the role id 0x14
   runs the donkey helper 0x449050 (the original, not rebuilt) with the owner's slot 35 result for (1, index). An object of kind 1
   with the role id 1 gets the owner's slot 35 result for (1, the owner's word +8) as its carrier target (the role is re-read
   after the donkey step, as the original does). Then the owner's record ring steps (0x46A420), on every path. */
void CCatapultMixin::Slot4(uint32_t unusedA)
{
    (void)unusedA;
    CVehicle *owner = OwnerOf(this);
    const int32_t index = targetId;
    if (index > 0) {
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[static_cast<unsigned>(index)];
        if (obj != nullptr && obj->kind == game::simulation::ObjectKind::Settler) {
            game::roles::ISettlerRole *role = RoleOf(obj);
            if (RoleIdOf(role) == 0x14) {
                const uint32_t result = owner->CallGetPositionPacked(1u, static_cast<uint32_t>(index));
                static_cast<game::roles::settlers::CDonkeyRole *>(role)->SetTargetPos(result);
            }
            role = RoleOf(obj);
            if (RoleIdOf(role) == 1) {
                const uint16_t word8 = owner->id;
                const uint32_t result = owner->CallGetPositionPacked(1u, word8);
                static_cast<game::roles::settlers::CCarrierRole *>(role)->SetSettlerTarget(static_cast<int>(result));
            }
        }
    }
    owner->StepRecordRing();
}

}

/* the hook entries (the thunks keep the binary's stack cleanup, see CCatapultMixin.hpp) */
uint32_t CC_THISCALL S4R_CCatapultMixin_Slot1(game::simulation::CCatapultMixin *self, uint32_t unusedA)
{
    const uint32_t result = self->Slot1(unusedA);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

uint32_t CC_THISCALL S4R_CCatapultMixin_Slot2(game::simulation::CCatapultMixin *self, uint32_t unusedA)
{
    const uint32_t result = self->Slot2(unusedA);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

/* 0x47BB20 (thiscall, one stack argument: the owner; ret 4): virtual slot 2 of this with the owner (the kind 0 callback) */
uint32_t game::simulation::CCatapultMixin::CallSlot2(uint32_t owner)
{
    return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, uint32_t)>(VFUNC(static_cast<void *>(this), 2))(static_cast<void *>(this), owner);
}

uint32_t CC_THISCALL S4R_CCatapultMixin_CallSlot2(game::simulation::CCatapultMixin *self, uint32_t owner)
{
    const uint32_t result = self->CallSlot2(owner);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

/* 0x47BB30 (thiscall, one stack argument: the owner vehicle; ret 4): the kind 1 and kind 4 callback (see CCatapultMixin.hpp) */
uint32_t game::simulation::CCatapultMixin::Callback1(game::simulation::CVehicle *owner)
{
    if ((stateFlags & 1u) != 0) {
        stateFlags = static_cast<uint8_t>(stateFlags & 0xFEu);
        const uint32_t b = (this->flags & 0x1060u) | 0x2000u;
        game::movement::CWalking *const w = owner->walker;
        w->CallSetPosition(static_cast<int>(target), static_cast<int>(b));
    }
    const uint32_t r = reinterpret_cast<uint32_t (CC_THISCALL *)(void *, void *)>(VFUNC(static_cast<void *>(this), 1))(
        static_cast<void *>(this), owner);
    if ((r & 0x70u) != 0)
        mode = 8;
    return r;
}

uint32_t CC_THISCALL S4R_CCatapultMixin_Callback1(game::simulation::CCatapultMixin *self, game::simulation::CVehicle *owner)
{
    const uint32_t result = self->Callback1(owner);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

/* 0x47BB80 (thiscall, one stack argument: the owner vehicle; ret 4): the kind 7 callback (see CCatapultMixin.hpp). The target
   is the object id at target; the owner's position and the target's give the hex distance (dx = owner x - target x, dy = owner
   y - target y, as the original passes them). */
uint32_t game::simulation::CCatapultMixin::Callback7(game::simulation::CVehicle *owner)
{
    const int32_t index = static_cast<int32_t>(target);
    if (index > 0) {
        ObjectBase *const target = game::simulation::CObjectList::Instance()[static_cast<unsigned>(index)];
        if ((static_cast<uint32_t>(target->flags) & 0x2000000u) != 0) {
            const int32_t ownerPos = static_cast<int32_t>(owner->pos);
            const int32_t targetPos = static_cast<int32_t>(target->pos);
            const int32_t dx = (ownerPos & 0xFFFF) - (targetPos & 0xFFFF);
            const int32_t dy = (ownerPos >> 16) - (targetPos >> 16);
            const int32_t dist = static_cast<int32_t>(game::map::HexDistance(dx, dy));
            if (dist > 9) {
                SendWalkerToTarget(owner, static_cast<uint32_t>(targetPos));
                /* then the virtual slot 1 with the owner */
                return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, void *)>(VFUNC(static_cast<void *>(this), 1))(
                    static_cast<void *>(this), static_cast<void *>(owner));
            }
            /* the nearer target: the virtual slot 2 with the owner */
            return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, void *)>(VFUNC(static_cast<void *>(this), 2))(
                static_cast<void *>(this), static_cast<void *>(owner));
        }
    }
    /* no target with the flag: the virtual slot 4 with the owner */
    return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, void *)>(VFUNC(static_cast<void *>(this), 4))(
        static_cast<void *>(this), static_cast<void *>(owner));
}

uint32_t CC_THISCALL S4R_CCatapultMixin_Callback7(game::simulation::CCatapultMixin *self, game::simulation::CVehicle *owner)
{
    const uint32_t result = self->Callback7(owner);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

/* 0x47C010 (thiscall, two stack arguments: the owner vehicle and the target position, packed; ret 8; the answer is eax): see
   CCatapultMixin.hpp. The walker is the owner's CVehicle::walker (+0x54) and the owner's position is its +0x18. */
int32_t game::simulation::CCatapultMixin::SendWalkerToTarget(CVehicle *owner, uint32_t targetPos)
{
    const int32_t ownerPos = static_cast<int32_t>(owner->pos);
    const int32_t ownerX = ownerPos & 0xFFFF;
    const int32_t ownerY = ownerPos >> 16;
    const int32_t targetX = static_cast<int32_t>(targetPos & 0xFFFFu);
    const int32_t targetY = static_cast<int32_t>(targetPos) >> 16;
    /* the walker's goal (CWalking::Goal, the walker's slot 11: one body in the family, the packed position, -1 for none) is read before the distance */
    const int32_t goal = static_cast<int32_t>(owner->walker->Goal());
    const int32_t dist = game::map::HexDistance(targetX - ownerX, targetY - ownerY);
    bool send = true;
    if (goal >= 0 && dist > 4) {
        const int32_t goalX = goal & 0xFFFF;
        const int32_t goalY = goal >> 16;
        if (game::map::HexDistance(targetX - goalX, targetY - goalY) <= 2)
            send = false;
    }
    if (send) {
        const uint32_t flags = (this->flags & 0x1060u) | 0x2000u;
        owner->walker->CallSetPosition(static_cast<int>(targetPos), static_cast<int>(flags));
    }
    return static_cast<int32_t>(dist);
}

int32_t CC_THISCALL S4R_CCatapultMixin_SendWalkerToTarget(game::simulation::CCatapultMixin *self, game::simulation::CVehicle *owner, uint32_t targetPos)
{
    const int32_t result = self->SendWalkerToTarget(owner, targetPos);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
    return result;
}

/* 0x47B630 (cdecl, ret 0) */
uint32_t CC_CDECL S4R_CCatapultMixin_TargetFilter(game::simulation::ObjectBase *entry, uint32_t value)
{
    const uint32_t result = game::simulation::CCatapultMixin::TargetFilter(entry, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x47D450 (thiscall, ret 8) */
uint32_t CC_THISCALL S4R_CCatapultMixin_InRange(game::simulation::CCatapultMixin *self, game::simulation::ObjectBase *from, game::simulation::ObjectBase *target)
{
    const uint32_t result = self->InRange(from, target);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
    return result;
}

void CC_THISCALL S4R_CCatapultMixin_Slot3(game::simulation::CCatapultMixin *self, uint32_t unusedA, uint32_t id, uint32_t unusedC)
{
    self->Slot3(unusedA, id, unusedC);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0xC of this function */
}

/* 0x4639E0 (slot 10, thiscall, ret 0): NotifyOwner. The original is a jump to NotifyOwnerObject (0x46E0D0) with ecx unchanged. */
void game::simulation::CCatapultMixin::NotifyOwner()
{
    S4R_NotifyOwnerObject(reinterpret_cast<game::simulation::MovingEntity *>(this));
}

void CC_THISCALL S4R_CCatapultMixin_NotifyOwner(game::simulation::CCatapultMixin *self)
{
    self->NotifyOwner();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CCatapultMixin_Slot4(game::simulation::CCatapultMixin *self, uint32_t unusedA)
{
    self->Slot4(unusedA);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

namespace game::simulation {

namespace {

/* the object at +4 of the mixin (called P here; its name is not known): the fields StepState reads */
struct StepTable {
    uint8_t  pad00[0x10];
    uint32_t stepFlags;            /* +0x10: the flags word that StepState passes to the mixin's slot 3 */
    uint32_t targetFilterArgument; /* +0x14: read by the callee 0x47B630 and by the kind 0 and 1 search */
    uint8_t  pad18[0x1C - 0x18];
    int32_t  distanceMin;          /* +0x1C: the lower bound of the distance test of InRange */
    uint32_t distanceLimit;        /* +0x20: the distance limit that the distance test compares with (also the ring radius) */
    uint8_t  pad24[0x28 - 0x24];
    uint32_t table28[16];          /* +0x28: indexed by the entry's flags & 0xF */
};
static_assert(offsetof(StepTable, stepFlags) == 0x10, "stepFlags");
static_assert(offsetof(StepTable, targetFilterArgument) == 0x14, "targetFilterArgument");
static_assert(offsetof(StepTable, distanceMin) == 0x1C, "distanceMin");
static_assert(offsetof(StepTable, distanceLimit) == 0x20, "distanceLimit");
static_assert(offsetof(StepTable, table28) == 0x28, "table28");

/* the calls of StepState by address (thiscall: this, then the stack arguments; the result is the eax of the callee) */
typedef uint32_t (CC_THISCALL *StepOneArgFn)(void *self, void *owner);
typedef uint32_t (CC_THISCALL *StepSlot3Fn)(void *self, void *owner, uint32_t index, uint32_t flagsWord);

/* the object table of the game (0x738A4C, one object pointer per id) */
ObjectBase *StepObjectAt(uint32_t index)
{
    return game::simulation::CObjectList::Instance()[index];
}

}

}

/* 0x47B630 (cdecl, entry and value; ret 0). The kind byte of the entry is 0x40 with type 1: the answer is bit 25 of its flags.
   Otherwise, with the low nibble of the flags (the shift) and the mask 0x2030100 of the complement of the flags: when the nibble
   is zero the kind must be 1; bit 27 of the flags makes it 0; else the answer is 1 when the shifted bit and the mask do not meet
   the value. */
uint32_t game::simulation::CCatapultMixin::TargetFilter(ObjectBase *entry, uint32_t value)
{
    const uint32_t flags = static_cast<uint32_t>(entry->flags);
    if (entry->type == 1 && static_cast<uint8_t>(entry->kind) == 0x40)
        return (flags & 0x2000000u) != 0 ? 1u : 0u;
    if ((flags & 0xFu) == 0 && static_cast<uint8_t>(entry->kind) != 1)
        return 0;
    if ((flags & 0x8000000u) != 0)
        return 0;
    const uint32_t mask = (1u << (flags & 0xFu)) | (~flags & 0x2030100u);
    return (mask & value) == 0 ? 1u : 0u;
}

/* 0x47D450 (thiscall, owner and entry; ret 8): the hex distance from the owner to the entry lies in [table +0x1C, table +0x20]
   (the upper bound is one more when the entry is of kind 4). The positions are packed: x in the low word, y in the high word. */
uint32_t game::simulation::CCatapultMixin::InRange(ObjectBase *from, ObjectBase *target)
{
    const int32_t fromPos = static_cast<int32_t>(from->pos);
    const int32_t toPos = static_cast<int32_t>(target->pos);
    const int32_t dx = (toPos & 0xFFFF) - (fromPos & 0xFFFF);
    const int32_t dy = (toPos >> 16) - (fromPos >> 16);
    const int32_t dist = static_cast<int32_t>(game::map::HexDistance(dx, dy));
    const StepTable *const P = reinterpret_cast<const StepTable *>(record);
    const int32_t limit = static_cast<int32_t>(P->distanceLimit) + (static_cast<uint8_t>(target->kind) == 4 ? 1 : 0);
    return (dist <= limit && dist >= P->distanceMin) ? 1u : 0u;
}

/* 0x47BC10 (thiscall, three stack arguments: the owner, the clock, the flags; ret 0xC): see CCatapultMixin.hpp. The eax returned
   is the eax of the last call made on each path (every path of the original ends with a call), so the result type is kept. The
   search 0x47D090 (FindBestTarget) writes four dwords. The walker (owner+0x54) is a CWalking. */
/* 0x47D4B0 (thiscall on the mixin, two stack arguments: the owner and the entry; ret 8). See the header. The start cell is the
   entry's position (x low word, y high word, signed). Each step's dx is the byte before its 4-byte entry, dy the first byte of
   it. Both coordinates must be below the map width (unsigned). The owner's type word goes to PointAcceptedForKind. */
uint32_t game::simulation::CCatapultMixin::FindAcceptedCell(ObjectBase *owner, ObjectBase *entry)
{
    const StepTable *const P = reinterpret_cast<const StepTable *>(record);
    const int32_t width = game::map::Landscape::Get().Size();
    const int8_t *steps = game::CellOffsetTable::Steps();
    const int32_t last = static_cast<int32_t>(game::CellOffsetTable::LastStepOfRing(P->distanceLimit));
    const int32_t baseX = entry->pos.X();
    const int32_t baseY = entry->pos.Y();
    for (int32_t i = 0; i <= last; ++i) {
        const int32_t x = baseX + steps[4 * i - 1];
        const int32_t y = baseY + steps[4 * i];
        if (static_cast<uint32_t>(x) >= static_cast<uint32_t>(width) || static_cast<uint32_t>(y) >= static_cast<uint32_t>(width))
            continue;
        if (util::PointAcceptedForKind(static_cast<uint32_t>(x), static_cast<uint32_t>(y), owner->type) != 0)
            return (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
    }
    return 0;
}

/* 0x47D090 (thiscall, the owner and the result; ret 8). Two walks over the cell chains of the blocks near the owner: first the
   units (the walkers' list 1 at 0x9A4694): an accepted enemy replaces the best when its score (class priority, plus 10 inside
   the range) is higher or it is nearer. Then, when the best score is below the priority of class 0xC plus 10, the buildings
   (the chains at 0x9A4698): the nearest accepted one replaces the best when its score is higher. */
void game::simulation::CCatapultMixin::FindBestTarget(ObjectBase *owner, TargetSearch *result)
{
    using Record = game::roles::CWarriorBehavior::Record;
    const uint32_t enemies = game::ai::AIMaskTables::SearchMasks()[owner->Player()];
    const Record *const rec = reinterpret_cast<const Record *>(record);
    const uint32_t recordMask = rec->refusedClasses;
    const int32_t range = rec->range20;
    const int32_t x = owner->pos.X();
    const int32_t y = owner->pos.Y();
    game::map::BlockList blocks;
    blocks.Collect(x, y, 0x1F);
    uint32_t bestId = 0;
    int32_t bestScore = 0;
    int32_t bestDistance = 0x4000;
    int32_t nearDistance = 0x4000;
    const int32_t count = static_cast<int32_t>(blocks.count);
    const auto distanceTo = [&](const ObjectBase *entry) {
        return static_cast<int32_t>(game::map::HexDistance(entry->pos.X() - x, entry->pos.Y() - y));
    };
    const auto blockIndex = [&](int32_t k) {
        return (static_cast<uint32_t>(blocks.cells[k].y) << 6) + static_cast<uint32_t>(blocks.cells[k].x);
    };

    for (int32_t k = 0; k < count; ++k) {
        uint32_t id = game::movement::WalkTables::CellLists()[5u * blockIndex(k) + 1u].head;
        while (id != 0) {
            ObjectBase *const entry = StepObjectAt(id);
            if ((enemies & ((1u << entry->Player()) >> 1)) != 0 && (TargetFilter(entry, recordMask) & 0xFFu) != 0) {
                const int32_t distance = distanceTo(entry);
                const int32_t priority = rec->classPriority[static_cast<int>(entry->FlagClass())];
                if (priority >= 4 && distance < nearDistance)
                    nearDistance = distance;
                const int32_t score = priority + (distance > range ? 0 : 10);
                if (score > bestScore || distance < bestDistance) {
                    bestId = id;
                    bestScore = score;
                    bestDistance = distance;
                }
            }
            id = entry->nextId;
        }
    }

    const int32_t buildingPriority = rec->classPriority[static_cast<int>(game::simulation::ObjectClass::Building)];
    if (bestScore < buildingPriority + 10) {
        uint32_t buildingId = 0;
        int32_t buildingDistance = 0x4000;
        for (int32_t k = 0; k < count; ++k) {
            uint32_t id = game::map::CellObjectRecord::At(blockIndex(k)).firstObjectId;
            while (id != 0) {
                ObjectBase *const entry = StepObjectAt(id);
                if ((enemies & ((1u << entry->Player()) >> 1)) != 0 && (TargetFilter(entry, recordMask) & 0xFFu) != 0) {
                    const int32_t distance = distanceTo(entry);
                    if (distance < buildingDistance) {
                        buildingId = id;
                        buildingDistance = distance;
                    }
                }
                id = entry->nextId;
            }
        }
        if (static_cast<int32_t>(buildingId) > 0) {
            const int32_t score = buildingPriority + (buildingDistance > rec->range20 ? 0 : 10);
            if (score > bestScore) {
                bestId = buildingId;
                bestScore = score;
                bestDistance = buildingDistance;
            }
        }
    }

    result->targetId = bestId;
    result->score = static_cast<uint32_t>(bestScore);
    result->distance = static_cast<uint32_t>(bestDistance);
    result->nearDistance = static_cast<uint32_t>(nearDistance);
}

void CC_THISCALL S4R_CCatapultMixin_FindBestTarget(game::simulation::CCatapultMixin *self, game::simulation::ObjectBase *owner, game::simulation::CCatapultMixin::TargetSearch *result)
{
    self->FindBestTarget(owner, result);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
}

/* The slot calls of StepState, Callback1, Callback7 and CallSlot2 stay virtual: CWarShip casts its own mixin
   (other offset, other slot bodies) to CCatapultMixin and calls StepState. */
uint32_t game::simulation::CCatapultMixin::StepState(CVehicle *owner, uint32_t clock, uint32_t flags)
{
    void *const self = this;
    void *const ownerPtr = owner;
    StepTable *const P = reinterpret_cast<StepTable *>(record);
    const uint8_t kind = mode;

    /* the mixin's slot 4 with the owner (the default paths; they do not clear the kind) */
    const auto slot4 = [&]() -> uint32_t { return reinterpret_cast<StepOneArgFn>(VFUNC(self, 4))(self, ownerPtr); };
    /* the mixin's slot 2 with the owner */
    const auto slot2 = [&]() -> uint32_t { return reinterpret_cast<StepOneArgFn>(VFUNC(self, 2))(self, ownerPtr); };

    if (kind == 4) {
        /* 0x47BE48: 0x47BB30 with the owner */
        return Callback1(owner);
    }

    if (kind == 5) {
        /* 0x47BE5E: the table search of the object id and the walker */
        const uint32_t limit = IndexLimit();
        const uint32_t idx = enemyId;
        if (idx > limit)
            return slot4();
        ObjectBase *entry = StepObjectAt(idx);
        if (entry == nullptr)
            return slot4();

        if (target == 0)
            target = FindAcceptedCell(owner, entry);
        if (static_cast<int32_t>(target) > 0) {
            stateFlags = static_cast<uint8_t>(stateFlags | 1);
            const uint32_t b = (this->flags & 0x1060u) | 0x2000u;
            game::movement::CWalking *const w = owner->walker;
            w->CallSetPosition(static_cast<int>(target), static_cast<int>(b));
        }

        /* 0x47BED3 */
        if (clock >= searchTick) {
            const uint32_t limit2 = IndexLimit();
            const uint32_t idx2 = enemyId;
            if (idx2 > limit2 || StepObjectAt(idx2) == nullptr)
                return slot4();
            /* the flags are read from the entry found above (ebp), not from the new lookup */
            if ((static_cast<uint32_t>(entry->flags) & 0x2000000u) == 0)
                return slot4();
            const uint32_t r = FindAcceptedCell(owner, entry);
            if (r != 0 && r != static_cast<uint32_t>(target)) {
                target = r;
                stateFlags = static_cast<uint8_t>(stateFlags | 1);
                const uint32_t b = (this->flags & 0x1060u) | 0x2000u;
                game::movement::CWalking *const w = owner->walker;
                w->CallSetPosition(static_cast<int>(r), static_cast<int>(b));
            }
        }

        /* 0x47BF36 */
        if (static_cast<int32_t>(target) <= 0)
            return slot4();
        if ((flags & 2u) != 0)
            return slot4();
        if ((InRange(owner, entry) & 0xFFu) == 0)
            return Callback1(owner);
        if ((flags & 1u) != 0)
            return slot2();
        /* 0x47BF7C */
        stateFlags = static_cast<uint8_t>(stateFlags | 1);
        return reinterpret_cast<StepSlot3Fn>(VFUNC(self, 3))(self, ownerPtr, static_cast<uint32_t>(enemyId), P->stepFlags);
    }

    if (kind != 0 && kind != 1 && kind != 7) {
        /* 0x47BFC8: the default (kinds 2, 3, 6, 8 and the values above 8); the kind is cleared first */
        mode = 0;
        return slot4();
    }

    /* 0x47BC34: kinds 0, 1 and 7 pick the callback: 0x47BB20, 0x47BB30 or 0x47BB80 */
    const auto callback = [&]() -> uint32_t {
        if (kind == 0)
            return CallSlot2(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(ownerPtr)));
        if (kind == 1)
            return Callback1(owner);
        return Callback7(owner);
    };

    if ((flags & 2u) != 0) {
        /* 0x47BC5D */
        enemyId = 0;
        return callback();
    }

    /* 0x47BC78: the flag is the clock at or above the stored clock (unsigned) */
    bool geFlag = clock >= searchTick;
    uint32_t index = enemyId;
    uint32_t middle = 0;   /* edi: only read when index is not zero */
    uint32_t dist = 0;     /* [esp+0x18]: only read when index is not zero */

    if (index != 0) {
        ObjectBase *const entry = StepObjectAt(index);
        bool ok = entry != nullptr;
        if (ok) {
            /* the mask test of the player nibbles (0x807724 by the owner's player) */
            const uint32_t k1 = entry->Player();
            const int32_t testMask = static_cast<int32_t>(1u << k1) >> 1;
            const uint32_t k2 = owner->Player();
            ok = (game::ai::AIMaskTables::SearchMasks()[k2] & static_cast<uint32_t>(testMask)) != 0;
        }
        if (ok) {
            ok = (TargetFilter(entry, P->targetFilterArgument) & 0xFFu) != 0;
        }
        if (ok) {
            /* the distance from the owner (HexDistance of the differences; x is the low word, y the high word) */
            const int32_t entryPos = static_cast<int32_t>(entry->pos);
            const int32_t ownerPos = static_cast<int32_t>(owner->pos);
            const int32_t dx = (entryPos & 0xFFFF) - (ownerPos & 0xFFFF);
            const int32_t dy = (entryPos >> 16) - (ownerPos >> 16);
            dist = static_cast<uint32_t>(game::map::HexDistance(dx, dy));
            const bool cf = P->distanceLimit < dist;
            const uint32_t sel = P->table28[static_cast<uint32_t>(entry->flags) & 0xFu];
            middle = sel + (cf ? 0u : 10u);
        } else {
            /* 0x47BD1D: no target; the flag is set and the index is zero */
            index = 0;
            geFlag = true;
        }
    }

    /* 0x47BD28 */
    if ((flags & 1u) != 0) {
        if (index != 0)
            return slot2();
        return callback();
    }

    if (geFlag) {
        /* 0x47BD5E on the flag: the search FindBestTarget (0x47D090) */
        TargetSearch search = {0, 0, 0, 0};
        FindBestTarget(owner, &search);
        if (search.targetId == 0) {
            searchTick = clock + 0x28;
            enemyId = 0;
            return callback();
        }
        searchTick = clock + 0x14;
        if (search.score <= 0xAu) {
            enemyId = 0;
            return callback();
        }
        uint32_t eax = search.targetId;
        if (index != 0) {
            const bool c1 = !((2u * search.nearDistance) < dist);
            const bool c2 = !(middle < search.score);
            if (c1 && c2)
                eax = index;
        }
        /* 0x47BDB6 */
        stateFlags = static_cast<uint8_t>(stateFlags | 1);
        enemyId = static_cast<uint16_t>(eax);
        return reinterpret_cast<StepSlot3Fn>(VFUNC(self, 3))(self, ownerPtr, eax, P->stepFlags);
    }

    /* 0x47BDFE: no flag */
    if (index != 0 && middle > 0xAu) {
        stateFlags = static_cast<uint8_t>(stateFlags | 1);
        return reinterpret_cast<StepSlot3Fn>(VFUNC(self, 3))(self, ownerPtr, index, P->stepFlags);
    }
    /* 0x47BE2D */
    enemyId = 0;
    return callback();
}

/* 0x47BC10 (thiscall, three stack arguments; ret 0xC): the thunk. The eax of the StepState call is kept. */
uint32_t CC_THISCALL S4R_CCatapultMixin_StepState(game::simulation::CCatapultMixin *self, void *owner, uint32_t clock, uint32_t flags)
{
    const uint32_t result = self->StepState(static_cast<game::simulation::CVehicle *>(owner), clock, flags);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0xC of this function */
    return result;
}

uint32_t CC_THISCALL S4R_CCatapultMixin_FindAcceptedCell(game::simulation::CCatapultMixin *self, game::simulation::ObjectBase *owner, game::simulation::ObjectBase *entry)
{
    const uint32_t result = self->FindAcceptedCell(owner, entry);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
    return result;
}

namespace game::simulation {

uint32_t CCatapultMixin::VirtualSlot1(ObjectBase *settler) { return Slot1(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(settler))); }
uint32_t CCatapultMixin::VirtualSlot2(ObjectBase *settler) { return Slot2(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(settler))); }
uint32_t CCatapultMixin::VirtualSlot3(ObjectBase *settler, uint32_t targetId, uint32_t engageMode)
{
    Slot3(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(settler)), targetId, engageMode);
    return 0;
}
void CCatapultMixin::VirtualSlot4(ObjectBase *settler) { Slot4(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(settler))); }

} /* namespace game::simulation */
