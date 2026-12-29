/**
 * @file CVehicle.cpp
 * @brief CVehicle
 * @details
 *   `src/game/objects/CVehicle.cpp` (with `CVehicle.hpp`)
 *   CVehicle::TakeDamage (0x46AAD0, the shared vehicle damage slot 8). Calls ObjectBase::SubHealth (0x4728D0, rebuilt) and
 *   the health getter (vtable slot 10, ObjectBase::GetHealth, rebuilt). The event send at zero health goes to the event
 *   manager at 0xA32A28 (not rebuilt).
 *   CVehicle::HealthFrame (0x467D30, thiscall, no arguments): the sprite frame of the health, from the table 0x62C2D4
 *   (see CVehicle.hpp). Its callers are the ferry and transport step slots (0x466E00, 0x468E20, not rebuilt) and the
 *   ship step 0x467600 (not rebuilt).
 */
#include "game/simulation/OwnerTables.hpp"
#include "config/ConfigVariables.hpp"
#include "msvc6_list.h"
#include "s4.h"
#include "util/BlockPool.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/CPlayerManager.hpp"
#include "game/objects/CVehicle.hpp"
#include "game/objects/CShip.hpp"
#include "game/objects/CCart.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/tasks/ReleaseObjectTasks.hpp"
#include "game/tasks/CEntityTask.hpp"
#include "game/CGameClock.hpp"
#include "game/map/SpiralSearch.hpp"
#include "game/simulation/ObjectIdList.hpp"
#include "game/objects/ObjectIdList.hpp"
#include "resources/CGfxManager.hpp"
#include "game/map/HexDistance.hpp"
#include "game/simulation/BucketUnlink.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/CEffects.hpp"
#include "game/RttiTypes.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/map/Landscape.hpp"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/objects/CPile.hpp"
#include "game/movement/ship/CShipSearch.hpp"
#include "UnwindGuard.hpp"

using game::BuildingKind;

using game::simulation::ObjectFlags;
using game::tasks::CEntityTask;

namespace game::simulation {

/* the event manager (the global at 0xA32A28 holds its pointer; its +0x24 object is the sender, whose slot 4 sends) */
#define VEHICLE_EVENT_SENDER_OFFSET 0x24
/* the event sent when a vehicle's health reaches zero (its meaning is not named yet) */
#define VEHICLE_ZERO_HEALTH_EVENT 0x5B
/* the first argument of that event send (not named yet) */
#define VEHICLE_ZERO_HEALTH_EVENT_ARG 0x3F
/* the sender's slot for the event (0x10 / 4) */
#define VEHICLE_EVENT_SEND_SLOT 4
/* the CVehicle vtable, the list erase (ecx = list, two stack arguments: the out iterator and the node; ret 8), the
   MovingEntity base destructor (0x479CD0) and the layout of the list and buffer fields of the destructor */
#define VEHICLE_LIST_ERASE_ADDR     0x00420500u
#define VEHICLE_BASE_DESTRUCT_ADDR  0x00479CD0u
/* the health getter's virtual slot (0x28 / 4) */
#define VEHICLE_GET_HEALTH_SLOT 10
/* the table of the eight health frames of a vehicle (dwords; 0x51 .. 0x58 in the game) */

/* 0x46AAD0: the amount above the type's cap is halved (at least 1) and taken from the health */
void CVehicle::TakeDamage(int amount)
{
    if (amount <= 0) {
        return;
    }
    /* the cap: the int at +0x34 of the type data (the pointee's type is not named) */
    int cap = typeData->damageCap34;
    int damage = 1;
    if (amount > cap && amount - cap > 1) {
        damage = (amount - cap) >> 1;
    }
    /* the position is read before the damage, as the original does */
    const game::map::MapPosition pos0 = pos;
    SubHealth(damage);
    if (CallGetHealth() != 0) {
        return;
    }
    /* the original passes (pos >> 16) and (pos & 0xFFFF) as the third and fourth arguments */
    void *manager = game::simulation::CLogic::Current();
    void *sender = *(void **)((uint8_t *)manager + VEHICLE_EVENT_SENDER_OFFSET);
    /* seven arguments: the original pushes 0, 0, 0 and then the position words, the event and its first argument */
    static_cast<game::CEffects *>(sender)->CallPlaceResourceEntry(VEHICLE_ZERO_HEALTH_EVENT_ARG, VEHICLE_ZERO_HEALTH_EVENT, pos0.X(), pos0.Y(), 0, 0, 0);
}

/* 0x467D30: the frame of the vehicle's sprite by its health; the eight frames of the game's table (see the header) */
int CVehicle::HealthFrame()
{
    if (typeData == nullptr) {
        return 0;
    }
    /* the divisor at +0x30 of the type data: the XML Hitpoints (the type struct is not named; the name is a guess from its use) */
    const uint32_t divisor = typeData->hitpoints;
    if (divisor == 0) {
        return 0;
    }
    const uint32_t health = CallGetHealth();
    const uint32_t q = (health * 7u) / divisor;
    const uint32_t index = 7u - q;
    return HealthFrameAt(index);
}

/* 0x46A020: the motion of the vehicle by the clock. See CVehicle.hpp for the fields. */
/* the helpers (thiscall; not rebuilt): 0x46A160 gets the time and returns the part of it that moves (eax); 0x479FF0
   gets the distance of the step */
#define VEHICLE_HELPER_46A160 0x0046A160u

void CVehicle::AdvanceMotion()
{
    const uint32_t clock = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    uint32_t delta = clock - lastStepTick;
    if (delta == 0) {
        return;
    }
    lastStepTick = clock;
    if (turnDistance != 0) {
        delta = ((unsigned(CC_THISCALL *)(void *, uint32_t))(uintptr_t)VEHICLE_HELPER_46A160)(this, delta);
        if (delta == 0) {
            return;
        }
    }
    const uint8_t kind = kindByte;
    if (kind == 16) {
        /* kind 16: the counter at +0x24 keeps the remainder of its step (the step is the modulus at +0x69) */
        frame = (uint8_t)((frame + delta) % gfxFrameCount);
        return;
    }
    if (kind != 6 && kind != 17) {
        return;
    }
    /* kinds 6 and 17: nothing moves when bit 3 of the byte at +0x64 is set */
    if (flags64 & 8) {
        return;
    }
    uint32_t remainder;
    if (this->HasNoFlag(ObjectFlags::Bit18)) {
        remainder = (frame + delta) % gfxFrameCount;
    } else {
        /* the second counter at +0x68 with the modulus of twice the one at +0x69; the step's half is kept at +0x24 */
        const uint32_t modulus = (uint32_t)gfxFrameCount << 1;
        remainder = (gfxFrameCounter + delta) % modulus;
        gfxFrameCounter = (uint8_t)remainder;
        remainder >>= 1;
    }
    frame = (uint8_t)remainder;
    const uint32_t distance = (delta << 8) / stepDivisor6A;
    reinterpret_cast<game::simulation::MovingEntity *>(this)->ReduceStepRemaining(distance); /* 0x479FF0 */
}

}

/* 0x469250 (thiscall, no arguments; ret 0): the body of the vehicle base destructor (see CVehicle.hpp). The list
   erase is 0x420500 per node, from the head's successor on; the next node is read before the erase, as the original. */
void game::simulation::CVehicle::DestroyBase()
{
    void **sentinel = reinterpret_cast<void **>(idList.sentinel);
    void **node = (void **)sentinel[0];
    while (node != sentinel) {
        void **next = (void **)node[0];
        void *out = nullptr;
        ((void (CC_THISCALL *)(void *, void **, void **))(uintptr_t)VEHICLE_LIST_ERASE_ADDR)(&idList, (void **)&out, node);
        node = next;
    }

    game_delete(sentinel);
    idList.sentinel = nullptr;
    idList.count = 0;

    game_delete(tasks.first);
    tasks.first = nullptr;
    tasks.last = nullptr;
    tasks.end = nullptr;

    ((void (CC_THISCALL *)(void *))(uintptr_t)VEHICLE_BASE_DESTRUCT_ADDR)(this);
}

/* 0x46AA80 (see CVehicle.hpp): the word at +0x6E, zero-extended */
unsigned game::simulation::CVehicle::GetFlags6E()
{
    return flags6E;
}

/* 0x4637C0 (see CVehicle.hpp): bit 0x2000 of field14 (+0x14) is set */
void game::simulation::CVehicle::SetField14Bit2000()
{
    this->AddFlag(ObjectFlags::Selectable);
}

/* 0x4637D0 (see CVehicle.hpp): bit 0x2000 of field14 (+0x14) is cleared */
void game::simulation::CVehicle::ClearField14Bit2000()
{
    this->RemoveFlag(ObjectFlags::Selectable);
}

/* 0x46AA20 (see CVehicle.hpp): the list at +0x98 gets a node with the object's id and the argument.
   The append is the rebuilt ObjectIdList::AppendIdAndNotify (0x47A0E0). */
void game::simulation::CVehicle::AppendOwnIdNode(uint32_t arg)
{
    game::simulation::ObjectIdList *list = &idList;
    list->AppendIdAndNotify(arg, static_cast<uint32_t>(id));
}

/* 0x46AA60 (see CVehicle.hpp): the list at +0x98 gets the argument through its slot-20 notification */
void game::simulation::CVehicle::NotifyListSlot20(uint32_t arg)
{
    void *list = &idList;
    NotifyObjectIdsSlot20(list, arg);
}

/* 0x469DC0 (see CVehicle.hpp): the base draw routine. The table entry, the job and the gfx call match CCart::DrawSprite, without
   its work-state offset. */
void game::simulation::CVehicle::BeginDraw()
{
    DrawRecord::RecordPickIfRequested(this);
    AdvanceMotion(); /* 0x46A020: AdvanceMotion */
}

void game::simulation::CVehicle::StoreMoverRecord(DrawRecord &record, uint8_t drawKind) const
{
    record.ownerColour = static_cast<uint8_t>(game::CPlayerManager::Info(Player()).colour);
    record.direction = static_cast<uint8_t>(heading);
    record.stepRemaining = stepRemaining;
    record.SetKindAndVisibility(drawKind, flags);
}

void game::simulation::CVehicle::StoreProgress(DrawRecord &record) const
{
    record.progress = 0xFFFEu - static_cast<uint32_t>(progressStepPerDelivery) * static_cast<uint32_t>(countedDeliveries);
}

void game::simulation::CVehicle::MarkSelection(DrawRecord &record, SelectionMark selected, SelectionMark selectedAux) const
{
    if (HasFlag(ObjectFlags::Selected))
        record.selectionMark = selected;
    else if (HasFlag(ObjectFlags::SelectedAux))
        record.selectionMark = selectedAux;
}

void game::simulation::CVehicle::DrawSprite()
{
    const game::RaceKind a = Race();
    const VehicleTypeData *type = typeData;
    const uint8_t *entry = reinterpret_cast<const uint8_t *>(uintptr_t(0x005CA870u)) + 20u * (turnState & 0x7Fu);
    const uint32_t word0 = *reinterpret_cast<const uint32_t *>(entry);
    const uint32_t dir = *reinterpret_cast<const uint32_t *>(entry + 4);
    const uint32_t frame = *reinterpret_cast<const uint32_t *>(entry + 8);
    const uint32_t job = (word0 == 0) ? type->job1C
                                      : type->jobBase20 + word0 - 1u;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    S4R_GfxGetImage30(gfx, reinterpret_cast<uintptr_t *>(&DrawRecord::Instance()), static_cast<unsigned>(a), job, static_cast<int>(dir), frame, 0u, 0);
    DrawRecord::Instance().word0C = 0;
}

/* 0x469E30 (see CVehicle.hpp): the byte at +0x6B, zero-extended */
uint32_t game::simulation::CVehicle::ReadByte6B()
{
    return ammoCount;
}

/* 0x469E20 (see CVehicle.hpp): 1 when the byte at +0x6B is nonzero, else 0 */
uint32_t game::simulation::CVehicle::HasByte6B()
{
    return ammoCount != 0 ? 1u : 0u;
}

/* 0x469E40 (see CVehicle.hpp): the byte at +0x6B goes down by one when it is above zero */
void game::simulation::CVehicle::DecrementByte6B()
{
    if (ammoCount > 0)
        --ammoCount;
}

/* 0x469220 (see CVehicle.hpp): an empty body; the argument is ignored */
void game::simulation::CVehicle::NoOpSlot37(uint32_t unusedA)
{
    (void)unusedA;
}

void game::simulation::CVehicle::AddByte6B(uint32_t amount)
{
    // The original tests the argument as signed, then compares the sum against the cap as unsigned.
    if (static_cast<int32_t>(amount) <= 0)
        return;
    uint32_t sum = static_cast<uint32_t>(ammoCount) + amount;
    const VehicleTypeData *type = typeData;
    const uint32_t cap = type->ammoCapacity54;
    if (sum > cap)
        sum = cap;
    ammoCount = static_cast<uint8_t>(sum);
}

/* 0x469D70 (see CVehicle.hpp): an empty body; the argument is ignored */
void game::simulation::CVehicle::NoOpSlot32(uint32_t unusedA)
{
    (void)unusedA;
}

/* 0x469E80 (see CVehicle.hpp): this+0x70 = the type data's dword +0x4C + value */
void game::simulation::CVehicle::SetField70(uint32_t value)
{
        readyAtTick = typeData->delay4C + value;
}

/* 0x469A90 (see CVehicle.hpp): kind 7 reads the byte +0x75, kind 0x14 the byte +0x77 */
bool game::simulation::CVehicle::IsCounterPending(uint32_t kind)
{
    if (kind == 7) {
        return count75 != 0;
    }
    if (kind == 0x14) {
        return count77 != 0;
    }
    return false;
}

/* 0x469AC0 (see CVehicle.hpp): the counter of the kind goes down and the word +0x78 goes up */
void game::simulation::CVehicle::DecrementCounter(uint32_t kind)
{
    if (kind == 7) {
        count75 = static_cast<uint8_t>(count75 - 1);
        ++countedDeliveries;
    } else if (kind == 0x14) {
        count77 = static_cast<uint8_t>(count77 - 1);
        ++countedDeliveries;
    }
}

/* 0x4699F0 (see CVehicle.hpp): clears the flags and the counters, then reads the counters from the type table at 0x7320C8 */
void game::simulation::CVehicle::ResetCounters()
{
    this->RemoveFlag(ObjectFlags::Bit25);
    this->AddFlag(ObjectFlags::Visible | ObjectFlags::UnderConstruction);
    countedDeliveries = 0;
    word80 = 0;

    const game::RaceKind k = Race();
    const uint32_t index = this->type + 6u * static_cast<unsigned>(k);
    const VehicleTypeData *entry = &VehicleTypeData::At(index);
    const uint8_t first = entry->boards;
    const uint8_t fourth = entry->ironbars;
    kind7CountStart = first;
    count75 = first;
    kind14CountStart = fourth;
    count77 = fourth;

    const uint32_t sum = (static_cast<uint32_t>(fourth) + static_cast<uint32_t>(first)) & 0xFFFFu;
    deliveryTarget = static_cast<uint16_t>(sum);
    progressStepPerDelivery = static_cast<uint16_t>(static_cast<int32_t>(0xFFFEu) / static_cast<int32_t>(sum));
    word7E = 1;
}

/* 0x469DB0 (see CVehicle.hpp): an empty body; both arguments are ignored */
void game::simulation::CVehicle::NoOpSlot34(uint32_t unusedA, uint32_t unusedB)
{
    (void)unusedA;
    (void)unusedB;
}

/* 0x4699D0 (see CVehicle.hpp): slot 19, the same test as ObjectBase::RegisterIfFlag25 (0x472A70): with bit 25 of field14
   the table registration (0x526010) follows. No arguments; ret 0. */
void game::simulation::CVehicle::RegisterIfFlag25()
{
    ObjectBase::RegisterIfFlag25();
}

/* 0x469230 (see CVehicle.hpp): slot 2, the deleting destructor */
game::simulation::CVehicle *game::simulation::CVehicle::DeletingDestructor(unsigned flags)
{
    DestroyBase(); /* 0x469250 */
    if (flags & 1u)
        msvc6::OperatorDelete(this);
    return this;
}

/* 0x469980 (see CVehicle.hpp): slot 3, the type record and the registration */
void game::simulation::CVehicle::SetTypeRecordAndRegister()
{
    ObjectBase::ClearFlagBits9And10();

    /* the record index: word0C + 6 * (playerAndRace & 0xF), 92 bytes per record in the table at 0x7320C8 */
    const uint32_t index = static_cast<uint32_t>(this->type) + 6u * (static_cast<unsigned>(this->Race()));
    this->typeData = &VehicleTypeData::At(index);

    CallRegisterIfFlag25();

    /* kind 2 (byte +0xA) is registered with the ship search at the packed position */
    if (static_cast<uint8_t>(kind) == 2) {
        const uint32_t packed = static_cast<uint32_t>(static_cast<int>(pos));
        S4R_ShipSearch_RegisterAndMark(packed); /* 0x526CF0 */
    }
}

/* 0x46A1C0 (see CVehicle.hpp): virtual slot 25, the logic update of the vehicle */
void game::simulation::CVehicle::LogicUpdate()
{
    AdvanceMotion();

    if (this->HasNoFlag(ObjectFlags::UnderConstruction)) {
        flags64 = 8;
        turnDistance = 0;
        stepRemaining = 0;
        game::simulation::CShip::EventFlag() = 0;
        ConvertEventIntoGoal();
        if (game::simulation::CShip::EventFlag() != 0)
            CallApplyCurrentRecord();
        else
            CallStepWalk();
        return;
    }

    const uint16_t countedDeliveries = this->countedDeliveries;
    const uint16_t deliveryTarget = this->deliveryTarget;
    if (countedDeliveries < deliveryTarget) {
        RegisterForLogicUpdate(0x10);
        return;
    }

    /* the vehicle is complete: the debug report, then the virtual slot 40 */
    S4R_Trace("Vehicle %u is complete done", static_cast<uint32_t>(this->id)); /* 0x4F69B0 */
    CallRelinkRoleAndNotify();
}

/* 0x469AF0 (see CVehicle.hpp): virtual slot 40. The vehicle leaves its bucket of the table at 0x731EF8 and joins the bucket
   again with the flags 0x2030100 and the type data's dword at +0x28; the bucket counters (6-byte records at 0x731F16: a
   count that drops to zero and a count that rises) change with it. It is re-registered (0x526010), the virtual slot 47 is
   called, and the owner's statistics count the event (0x4B9780). For the human player's vehicles, a role message is shown
   for the kind (0x4F5D40), or the debug report for a kind outside 1..4 (0x4F69B0). */
void game::simulation::CVehicle::RelinkRoleAndNotify()
{
    void *table = static_cast<void *>(&util::BlockPool::Instance());
    const uint32_t owner = this->Player();
    const uint32_t word0C = this->type;
    const uint32_t objId = this->id;

    game::simulation::UnlinkFromBucket(table, owner, word0C, objId);

    this->RemoveFlag(ObjectFlags::UnderConstruction);

    /* the 6-byte record of the bucket (word0C + 6 * owner): counter A drops to zero, counter B rises */
    uint16_t *counters = reinterpret_cast<uint16_t *>(game::simulation::OwnerTables::Instance().counters1C + 2); /* 0x731F16 */
    uint16_t *countA = counters + 3 * (word0C + 6 * owner);
    if (*countA != 0)
        *countA = static_cast<uint16_t>(*countA - 1);
    countA[1] = static_cast<uint16_t>(countA[1] + 1);

    const uint32_t typeFlags = this->typeData->flags28;
    AddFlag(static_cast<ObjectFlags>(typeFlags) | ObjectFlags::Visible | ObjectFlags::Bit16 | ObjectFlags::Bit17 | ObjectFlags::Bit25);

    game::simulation::InsertIntoBucket(table, owner, this->type, this->id);

    ObjectBase::Reregister();

    CallApplyCurrentRecord();

    game::statistics::CStatistic::Instance().AddToSlotTable3(owner, static_cast<uint32_t>(this->type), 1u); /* 0x4B9780 */

    const uint32_t human = static_cast<uint32_t>(game::CPlayerManager::LocalPlayer());
    if (owner != human)
        return;

    const uint32_t kind = this->type;
    const game::RaceKind nibble = this->Race();
    if (kind - 1u > 3u) {
        /* the debug report for a kind that has no message */
        S4R_Trace("Workshopbuildingrole: Text message for this vehicle Race %u, Type %u not implemented", static_cast<unsigned>(nibble), kind); /* 0x4F69B0 */
        return;
    }

    uint32_t textId = 0;
    switch (kind) {
    case 1: textId = 0x7AB; break;
    case 2: textId = 0x77C; break;
    case 3: textId = 0x785; break;
    default:
        /* kind 4: the text depends on the low nibble of playerAndRace */
        if (nibble == game::RaceKind::Romans) textId = 0x777;
        else if (nibble == game::RaceKind::Vikings) textId = 0x7AA;
        else if (nibble == game::RaceKind::Mayans) textId = 0x784;
        else textId = (nibble == game::RaceKind::Trojans) ? 0x122u : 0x777u;
        break;
    }

    const uint32_t packed = static_cast<uint32_t>(static_cast<int>(pos));
    const int y = static_cast<int>(static_cast<int32_t>(packed) >> 16);
    const int x = static_cast<int>(packed & 0xFFFFu);
    game::CTextMsgHandler::ShowMessageAtFmt(static_cast<int>(textId), human, x, y, 0, 0);
}

/* 0x469DA0 (see CVehicle.hpp): an empty body; both arguments are ignored */
void game::simulation::CVehicle::NoOpSlot33(uint32_t unusedA, uint32_t unusedB)
{
    (void)unusedA;
    (void)unusedB;
}

/* 0x469D90 (see CVehicle.hpp): an empty body; the argument is ignored */
void game::simulation::CVehicle::NoOpSlot31(uint32_t unusedA)
{
    (void)unusedA;
}

/* 0x469D80 (see CVehicle.hpp): an empty body; both arguments are ignored */
void game::simulation::CVehicle::NoOpSlot30(uint32_t unusedA, uint32_t unusedB)
{
    (void)unusedA;
    (void)unusedB;
}

/* 0x4674B0 (see CVehicle.hpp): the packed map position, the dword at +0x18 */
int game::simulation::CVehicle::GetPositionPacked(uint32_t unusedA, uint32_t unusedB)
{
    (void)unusedA;
    (void)unusedB;
    return static_cast<int>(this->pos);
}

/* 0x46AA90 (see CVehicle.hpp): ORs the low word of the argument into the word at +0x6E; the result is that word */
unsigned game::simulation::CVehicle::SetFlags6E(unsigned bits)
{
    flags6E = (uint16_t)(flags6E | (uint16_t)bits);
    return flags6E;
}

/* 0x46AAB0 (see CVehicle.hpp): clears the low word of the argument from the word at +0x6E; the result is that word */
unsigned game::simulation::CVehicle::ClearFlags6E(unsigned bits)
{
    flags6E = (uint16_t)(flags6E & (uint16_t)~bits);
    return flags6E;
}

/* 0x46A0E0 (see CVehicle.hpp): the turn step toward a heading, on the 16-step ring of the table at 0x5CA84C */
int game::simulation::CVehicle::TurnToHeading(int dir)
{
    int prev = static_cast<int8_t>(heading);
    int diff = dir - prev;
    if (diff == 0) {
        turnDistance = 0;
        return 0;
    }
    heading = static_cast<game::map::Heading>(dir);
    bool clockwise = (diff > 0) ? (diff <= 3) : (diff < -3);
    int32_t tPrev = TurnRingEntry(prev);
    int32_t tDir = TurnRingEntry(dir);
    int step = (tPrev + (clockwise ? 1 : -1)) & 0xf;
    turnState = clockwise ? (uint8_t)(step | 0x80) : (uint8_t)step;
    int d = step - tDir;
    int sign = d >> 31;
    int abs = (d ^ sign) - sign;
    if (abs > 8)
        abs = 16 - abs;
    turnDistance = (uint8_t)abs;
    return abs;
}

/* 0x46A280 (see CVehicle.hpp): turns toward the object of the id, then the speed step and the three calls */
void game::simulation::CVehicle::TurnTowardObject(int id)
{
    const game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[static_cast<unsigned>(id)];
    uint32_t tpos = static_cast<uint32_t>(static_cast<int>(target->pos));
    uint32_t opos = static_cast<uint32_t>(static_cast<int>(pos));
    int dy = (int)((int32_t)tpos >> 16) - (int)((int32_t)opos >> 16);
    int dx = (int)(tpos & 0xffffu) - (int)(opos & 0xffffu);
    int dir = S4R_HexDirection(dx, dy);
    int dist = TurnToHeading(dir);

    uintptr_t gfx = (uintptr_t)game::simulation::CLogic::Current();
    void *sub = *(void **)(gfx + 0x20);
    uint16_t word = id;
    uint32_t value = typeData->turnEventBase + (uint32_t)dist;
    void **subVt = *(void ***)sub;
    ((void (CC_THISCALL *)(void *, int, unsigned, unsigned, int, unsigned))subVt[3])(sub, 6, value, (unsigned)word, id, tpos);

    SetField70(static_cast<uint32_t>(game::CGameClock::Instance().GetTick()));

    void **vt = *(void ***)this;
    ((void (CC_THISCALL *)(void *))vt[53])(this);
}

/* 0x46A250 (see CVehicle.hpp): the job word, the frame and the byte +0x68 are set; the byte +0x69 is the frame count
   of the job from the graphics object (GfxFrames30 = 0x586100, with a = the low nibble of the byte +0x20) */
void game::simulation::CVehicle::SetGfxJob(unsigned job)
{
    gfxJob = (uint16_t)job;
    frame = 0;
    gfxFrameCounter = 0;
    const game::RaceKind a = Race();
    gfxFrameCount = (uint8_t)S4R_GfxFrames30(resources::CGfxManager::Current(), (int)static_cast<unsigned>(a), job);
}

/* 0x46AA00 (see CVehicle.hpp): the kind byte is 0x11 or 0, and the state dword has bit 0x2000000 */
bool game::simulation::CVehicle::TestKindAndFlag2000000()
{
    uint8_t kind = kindByte;
    bool kindOk = (kind == 0x11) || (kind == 0);
    return kindOk && this->HasFlag(ObjectFlags::Bit25);
}

/* 0x46A160 (see CVehicle.hpp). The original keeps the argument in its stack slot as a temporary for the bit 0x80; a local holds it here. */
uint32_t game::simulation::CVehicle::AdvanceTurn(uint32_t amount)
{
    const uint8_t oldDistance = turnDistance;
    const uint32_t part = amount > oldDistance ? oldDistance : amount;
    const uint8_t oldRing = turnState;
    const uint8_t clockwise = static_cast<uint8_t>(oldRing & 0x80u);
    turnDistance = static_cast<uint8_t>(oldDistance - part);
    const int32_t step = clockwise != 0 ? static_cast<int32_t>(part) : -static_cast<int32_t>(part);
    const uint8_t ring = static_cast<uint8_t>(((oldRing & 0x7F) + step) & 0xF);
    turnState = static_cast<uint8_t>(ring | clockwise);
    return amount - part;
}

uint32_t CC_THISCALL S4R_CVehicle_AdvanceTurn(game::simulation::CVehicle *self, uint32_t amount)
{
    const uint32_t r = self->AdvanceTurn(amount);
    S4R_NO_TAIL_JUMP();
    return r;
}

int CC_THISCALL S4R_CVehicle_TurnToHeading(game::simulation::CVehicle *self, int dir)
{
    int r = self->TurnToHeading(dir);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x46A3B0 (see CVehicle.hpp): applies a record, or with null, the type's default. The record's offsets read here are
   +4 the kind byte, +6 the heading (used when not negative), +0xE the graphics job, +0x14 the flag 0x100 of field14. */
void game::simulation::CVehicle::ApplyRecord(const CEntityTask *rec)
{
    if (rec != nullptr) {
        if (static_cast<int8_t>(rec->dir) >= 0) {
            heading = static_cast<game::map::Heading>(rec->dir);
        }
        if (rec->visible != 0) {
            this->AddFlag(ObjectFlags::Visible);
        } else {
            this->RemoveFlag(ObjectFlags::Visible);
        }
        kindByte = rec->type;
        SetGfxJob(rec->gfxJob);
    } else {
        this->AddFlag(ObjectFlags::Visible);
        kindByte = 0x11;
        SetGfxJob(typeData->job18);
    }
    flags64 = 8;
    turnDistance = 0;
    stepRemaining = 0;
}

void CC_THISCALL S4R_CVehicle_ApplyRecord(game::simulation::CVehicle *self, const game::tasks::CEntityTask *rec)
{
    self->ApplyRecord(rec);
    S4R_NO_TAIL_JUMP();
}

/* 0x46A420 (see CVehicle.hpp): the record ring step. The count is the signed (end - first) / 24, zero without a first entry. */
void game::simulation::CVehicle::StepRecordRing()
{
    CEntityTask *first = tasks.first;
    CEntityTask *end = tasks.last;
    uint32_t count = 0;
    if (first != nullptr) {
        count = (uint32_t)(end - first);
    }
    if ((uint32_t)taskCursor < count) {
        taskCursor = (uint8_t)(taskCursor + 1);
    } else {
        taskCursor = taskLoopStart;
        if (taskCursor == 0) {
            /* the clear: the end becomes the first entry */
            tasks.last = first;
        }
    }
    CallApplyCurrentRecord();
}

void CC_THISCALL S4R_CVehicle_StepRecordRing(game::simulation::CVehicle *self)
{
    self->StepRecordRing();
    S4R_NO_TAIL_JUMP();
}

/* 0x46A310 (see CVehicle.hpp): the walker result goes to virtual slot 54 (its ret 4 pops it); the flag is the second argument. */
void game::simulation::CVehicle::AdvanceWalkResult(uint32_t walkResult, uint32_t flag)
{
    CallMoveByWalkResult(walkResult);

    /* the flag is read after the call: bit 0 of its low byte, with the bits 0x70 of the byte +0x64 */
    if ((flags64 & 0x70) != 0 && (flag & 1) != 0) {
        StepRecordRing();
        return;
    }

    /* the kind byte: 0x11 stays, any other kind becomes 6 */
    kindByte = (kindByte == 0x11) ? (uint8_t)0x11 : (uint8_t)6;
    const uint32_t job = typeData->job18;
    if ((flags64 & 0xf) < 6) {
        /* the sum of the two bytes, not truncated */
        RegisterForLogicUpdate((unsigned)stepDivisor6A + (unsigned)turnDistance);
    } else {
        RegisterForLogicUpdate(1u);
    }
    if ((uint32_t)gfxJob != job) {
        SetGfxJob(job);
    }
}

void CC_THISCALL S4R_CVehicle_AdvanceWalkResult(game::simulation::CVehicle *self, uint32_t walkResult, uint32_t flag)
{
    self->AdvanceWalkResult(walkResult, flag);
    S4R_NO_TAIL_JUMP();
}

/* 0x46A950 (see CVehicle.hpp): the walk of a kind 6 or 0x11 vehicle, its result goes to AdvanceWalkResult */
void game::simulation::CVehicle::StepWalk()
{
    const uint8_t kind = kindByte;
    const uint32_t pos = static_cast<uint32_t>(static_cast<int>(this->pos));
    game::movement::CWalking *w = walker;
    if (kind == 6) {
        const uint32_t result = static_cast<uint32_t>(w->CallWalk(static_cast<int>(pos)));
        AdvanceWalkResult(result, 1u);
    } else if (kind == 0x11) {
        const uint32_t result = static_cast<uint32_t>(w->CallScan(static_cast<int>(pos), 0));
        AdvanceWalkResult(result, 0u);
    }
}

void CC_THISCALL S4R_CVehicle_StepWalk(game::simulation::CVehicle *self)
{
    self->StepWalk();
    S4R_NO_TAIL_JUMP();
}

/* 0x46A990 (see CVehicle.hpp): the walk progress in percent; the float +0x84 is the scale of the walk (1.0 for a zero sum) */
int game::simulation::CVehicle::UpdateProgress()
{
    const int a = countedDeliveries;
    const int b = deliveryTarget;

    /* the sum times 0.01, stored as a float; a zero sum stores 1.0 */
    const float scale = static_cast<float>(a + b) * 0.01f;
    progressScale = scale;
    if (scale == 0.0f) {
        progressScale = 1.0f;
    }

    /* 100 - (b - a) / scale, truncated, then clamped to 0..100 */
    const double q = static_cast<double>(b - a) / static_cast<double>(progressScale);
    int value = static_cast<int>(100.0 - q);
    if (value > 100) {
        value = 100;
    }
    if (value < 0) {
        value = 0;
    }
    return value;
}

int CC_THISCALL S4R_CVehicle_UpdateProgress(game::simulation::CVehicle *self)
{
    const int value = self->UpdateProgress();
    S4R_NO_TAIL_JUMP();
    return value;
}

void CC_THISCALL S4R_CVehicle_TurnTowardObject(game::simulation::CVehicle *self, int id)
{
    self->TurnTowardObject(id);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CVehicle_SetGfxJob(game::simulation::CVehicle *self, unsigned job)
{
    self->SetGfxJob(job);
    S4R_NO_TAIL_JUMP();
}

unsigned CC_THISCALL S4R_CVehicle_GetFlags6E(game::simulation::CVehicle *self)
{
    unsigned r = self->GetFlags6E();
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CVehicle_SetField14Bit2000(game::simulation::CVehicle *self)
{
    self->SetField14Bit2000();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CVehicle_ClearField14Bit2000(game::simulation::CVehicle *self)
{
    self->ClearField14Bit2000();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CVehicle_AppendOwnIdNode(game::simulation::CVehicle *self, uint32_t arg)
{
    self->AppendOwnIdNode(arg);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CVehicle_NotifyListSlot20(game::simulation::CVehicle *self, uint32_t arg)
{
    self->NotifyListSlot20(arg);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CVehicle_DrawSprite(game::simulation::CVehicle *self)
{
    self->DrawSprite();
    S4R_NO_TAIL_JUMP();
}

uint32_t CC_THISCALL S4R_CVehicle_ReadByte6B(game::simulation::CVehicle *self)
{
    const uint32_t r = self->ReadByte6B();
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_THISCALL S4R_CVehicle_HasByte6B(game::simulation::CVehicle *self)
{
    const uint32_t r = self->HasByte6B();
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CVehicle_DecrementByte6B(game::simulation::CVehicle *self)
{
    self->DecrementByte6B();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CVehicle_AddByte6B(game::simulation::CVehicle *self, uint32_t amount)
{
    self->AddByte6B(amount);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CVehicle_NoOpSlot37(game::simulation::CVehicle *self, uint32_t unusedA)
{
    self->NoOpSlot37(unusedA);
    S4R_NO_TAIL_JUMP();
}

int CC_THISCALL S4R_CVehicle_GetPositionPacked(game::simulation::CVehicle *self, uint32_t unusedA, uint32_t unusedB)
{
    const int r = self->GetPositionPacked(unusedA, unusedB);
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CVehicle_NoOpSlot32(game::simulation::CVehicle *self, uint32_t unusedA)
{
    self->NoOpSlot32(unusedA);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CVehicle_SetField70(game::simulation::CVehicle *self, uint32_t value)
{
    self->SetField70(value);
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_CVehicle_IsCounterPending(game::simulation::CVehicle *self, uint32_t kind)
{
    const bool result = self->IsCounterPending(kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CVehicle_DecrementCounter(game::simulation::CVehicle *self, uint32_t kind)
{
    self->DecrementCounter(kind);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CVehicle_ResetCounters(game::simulation::CVehicle *self)
{
    self->ResetCounters();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CVehicle_NoOpSlot30(game::simulation::CVehicle *self, uint32_t unusedA, uint32_t unusedB)
{
    self->NoOpSlot30(unusedA, unusedB);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CVehicle_NoOpSlot31(game::simulation::CVehicle *self, uint32_t unusedA)
{
    self->NoOpSlot31(unusedA);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CVehicle_NoOpSlot33(game::simulation::CVehicle *self, uint32_t unusedA, uint32_t unusedB)
{
    self->NoOpSlot33(unusedA, unusedB);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CVehicle_NoOpSlot34(game::simulation::CVehicle *self, uint32_t unusedA, uint32_t unusedB)
{
    self->NoOpSlot34(unusedA, unusedB);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CVehicle_RegisterIfFlag25(game::simulation::CVehicle *self)
{
    self->RegisterIfFlag25();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CVehicle_RelinkRoleAndNotify(game::simulation::CVehicle *self)
{
    self->RelinkRoleAndNotify();
    S4R_NO_TAIL_JUMP();
}

game::simulation::CVehicle *CC_THISCALL S4R_CVehicle_DeletingDestructor(game::simulation::CVehicle *self, unsigned flags)
{
    game::simulation::CVehicle *r = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CVehicle_SetTypeRecordAndRegister(game::simulation::CVehicle *self)
{
    self->SetTypeRecordAndRegister();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CVehicle_LogicUpdate(game::simulation::CVehicle *self)
{
    self->LogicUpdate();
    S4R_NO_TAIL_JUMP();
}

unsigned CC_THISCALL S4R_CVehicle_SetFlags6E(game::simulation::CVehicle *self, unsigned bits)
{
    unsigned r = self->SetFlags6E(bits);
    S4R_NO_TAIL_JUMP();
    return r;
}

unsigned CC_THISCALL S4R_CVehicle_ClearFlags6E(game::simulation::CVehicle *self, unsigned bits)
{
    unsigned r = self->ClearFlags6E(bits);
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CVehicle_TestKindAndFlag2000000(game::simulation::CVehicle *self)
{
    bool r = self->TestKindAndFlag2000000();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* one field of the save record: ' ' value ' ' (the original's esi(' ') around each operator<<) */
static void VehiclePutField(msvc6::OStream &s, int v) { s << ' ' << v << ' '; }
static void VehiclePutField(msvc6::OStream &s, unsigned v) { s << ' ' << v << ' '; }
static void VehiclePutField(msvc6::OStream &s, bool v) { s << ' ' << v << ' '; }
static void VehiclePutField(msvc6::OStream &s, uint16_t v) { s << ' ' << v << ' '; }

/* 0x469610 (see CVehicle.hpp) */
void game::simulation::CVehicle::Write(msvc6::OStream &stream)
{
    MovingEntity::Write(stream);
    game::simulation::WriteObjectIds(&idList, stream);

    VehiclePutField(stream, 2u);
    for (const uint8_t *p = &flags64; p <= &taskLoopStart; ++p)   /* +0x64..+0x6D */
        VehiclePutField(stream, (int)*p);
    VehiclePutField(stream, readyAtTick);
    /* the global bool 0x731EF4, written after the dword at +0x70 (CShip::EventFlag) */
    VehiclePutField(stream, CShip::EventFlag() != 0);
    for (const uint8_t *p = &kind7CountStart; p <= &count77; ++p)   /* +0x74..+0x77 */
        VehiclePutField(stream, (int)*p);
    for (const uint16_t *p = &countedDeliveries; p <= &word80; ++p)   /* +0x78..+0x80 */
        VehiclePutField(stream, *p);

    /* the float writes its own separators (' ' float ' ', msvc6::OStream::OutFloatBits) */
    stream.OutFloatBits(__builtin_bit_cast(uint32_t, progressScale));
    VehiclePutField(stream, (int)stepRemaining);

    /* the CEntityTask list: the count (signed (end - begin) / 0x18, zero without a begin), then each element through its
       virtual slot 1; the end is read again on every step, as the original does */
    CEntityTask *begin = tasks.first;
    unsigned count = begin ? (unsigned)(tasks.last - begin) : 0u;
    VehiclePutField(stream, count);
    for (CEntityTask *p = begin; p != tasks.last; ++p) {
        void **vtbl = static_cast<void **>(p->vtbl);
        ((void (CC_THISCALL *)(void *, msvc6::OStream *))vtbl[1])(p, &stream);
    }

    VehiclePutField(stream, flags6E);
}

void CC_THISCALL S4R_CVehicle_DestroyBase(game::simulation::CVehicle *self)
{
    self->DestroyBase();
    S4R_NO_TAIL_JUMP();
}

/* 0x45FA80 (thiscall, no arguments; ret 0): jmp 0x469250 (CVehicle::DestroyBase) */
void CC_THISCALL S4R_CVehicle_BaseDestructorJump(game::simulation::CVehicle *self)
{
    self->DestroyBase();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CVehicle_TakeDamage(game::simulation::CVehicle *self, int amount)
{
    self->TakeDamage(amount);
    S4R_NO_TAIL_JUMP();
}

int CC_THISCALL S4R_CVehicle_HealthFrame(game::simulation::CVehicle *self)
{
    const int frame = self->HealthFrame();
    S4R_NO_TAIL_JUMP();
    return frame;
}

/* 0x467D00 (thiscall, one stack argument, ret 4): the caller (0x467730, 0x465420, 0x468C20 and the ferry code) pushes the id that
   0x467C70 found, and the original never reads it. The health (virtual slot 10) below the dword at +0x30 of the type data adds the
   byte at 0x731ED8 to the health (+0x21, a byte, so the sum wraps). A null type data is dereferenced by the original; here it does
   nothing. The name is a guess from the use. */
namespace {

/* the byte at 0x731ED8 that AddHealthStep adds to the health (the name is from that use) */
const uint8_t &HealthStepAmount() { return reinterpret_cast<const uint8_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::Vehicle_ShipRepairRate)); }

} /* namespace */

void game::simulation::CVehicle::AddHealthStep(uint32_t foundId)
{
    (void)foundId;
    if (typeData == nullptr) {
        return;
    }
    const uint32_t divisor = typeData->hitpoints;
    const uint32_t current = CallGetHealth();
    if (current < divisor) {
        this->health = static_cast<uint8_t>(this->health + HealthStepAmount());
    }
}

void CC_THISCALL S4R_CVehicle_AddHealthStep(game::simulation::CVehicle *self, unsigned foundId)
{
    self->AddHealthStep(foundId);
    S4R_NO_TAIL_JUMP();
}

// BEGIN exe table kNeighbourSteps
/* exe 0x5F8130: the 593 (dx, dy) neighbour pairs (the bytes at 4k and 4k + 1) */
static constexpr int8_t kNeighbourSteps[1186] = {
    0, 0, 1, 0, 1, 1, 0, 1, -1, 0, -1, -1, 0, -1, 2, 0,
    2, 1, 2, 2, 1, 2, 0, 2, -1, 1, -2, 0, -2, -1, -2, -2,
    -1, -2, 0, -2, 1, -1, 3, 0, 3, 1, 3, 2, 3, 3, 2, 3,
    1, 3, 0, 3, -1, 2, -2, 1, -3, 0, -3, -1, -3, -2, -3, -3,
    -2, -3, -1, -3, 0, -3, 1, -2, 2, -1, 4, 0, 4, 1, 4, 2,
    4, 3, 4, 4, 3, 4, 2, 4, 1, 4, 0, 4, -1, 3, -2, 2,
    -3, 1, -4, 0, -4, -1, -4, -2, -4, -3, -4, -4, -3, -4, -2, -4,
    -1, -4, 0, -4, 1, -3, 2, -2, 3, -1, 5, 0, 5, 1, 5, 2,
    5, 3, 5, 4, 5, 5, 4, 5, 3, 5, 2, 5, 1, 5, 0, 5,
    -1, 4, -2, 3, -3, 2, -4, 1, -5, 0, -5, -1, -5, -2, -5, -3,
    -5, -4, -5, -5, -4, -5, -3, -5, -2, -5, -1, -5, 0, -5, 1, -4,
    2, -3, 3, -2, 4, -1, 6, 0, 6, 1, 6, 2, 6, 3, 6, 4,
    6, 5, 6, 6, 5, 6, 4, 6, 3, 6, 2, 6, 1, 6, 0, 6,
    -1, 5, -2, 4, -3, 3, -4, 2, -5, 1, -6, 0, -6, -1, -6, -2,
    -6, -3, -6, -4, -6, -5, -6, -6, -5, -6, -4, -6, -3, -6, -2, -6,
    -1, -6, 0, -6, 1, -5, 2, -4, 3, -3, 4, -2, 5, -1, 7, 0,
    7, 1, 7, 2, 7, 3, 7, 4, 7, 5, 7, 6, 7, 7, 6, 7,
    5, 7, 4, 7, 3, 7, 2, 7, 1, 7, 0, 7, -1, 6, -2, 5,
    -3, 4, -4, 3, -5, 2, -6, 1, -7, 0, -7, -1, -7, -2, -7, -3,
    -7, -4, -7, -5, -7, -6, -7, -7, -6, -7, -5, -7, -4, -7, -3, -7,
    -2, -7, -1, -7, 0, -7, 1, -6, 2, -5, 3, -4, 4, -3, 5, -2,
    6, -1, 8, 0, 8, 1, 8, 2, 8, 3, 8, 4, 8, 5, 8, 6,
    8, 7, 8, 8, 7, 8, 6, 8, 5, 8, 4, 8, 3, 8, 2, 8,
    1, 8, 0, 8, -1, 7, -2, 6, -3, 5, -4, 4, -5, 3, -6, 2,
    -7, 1, -8, 0, -8, -1, -8, -2, -8, -3, -8, -4, -8, -5, -8, -6,
    -8, -7, -8, -8, -7, -8, -6, -8, -5, -8, -4, -8, -3, -8, -2, -8,
    -1, -8, 0, -8, 1, -7, 2, -6, 3, -5, 4, -4, 5, -3, 6, -2,
    7, -1, 9, 0, 9, 1, 9, 2, 9, 3, 9, 4, 9, 5, 9, 6,
    9, 7, 9, 8, 9, 9, 8, 9, 7, 9, 6, 9, 5, 9, 4, 9,
    3, 9, 2, 9, 1, 9, 0, 9, -1, 8, -2, 7, -3, 6, -4, 5,
    -5, 4, -6, 3, -7, 2, -8, 1, -9, 0, -9, -1, -9, -2, -9, -3,
    -9, -4, -9, -5, -9, -6, -9, -7, -9, -8, -9, -9, -8, -9, -7, -9,
    -6, -9, -5, -9, -4, -9, -3, -9, -2, -9, -1, -9, 0, -9, 1, -8,
    2, -7, 3, -6, 4, -5, 5, -4, 6, -3, 7, -2, 8, -1, 10, 0,
    10, 1, 10, 2, 10, 3, 10, 4, 10, 5, 10, 6, 10, 7, 10, 8,
    10, 9, 10, 10, 9, 10, 8, 10, 7, 10, 6, 10, 5, 10, 4, 10,
    3, 10, 2, 10, 1, 10, 0, 10, -1, 9, -2, 8, -3, 7, -4, 6,
    -5, 5, -6, 4, -7, 3, -8, 2, -9, 1, -10, 0, -10, -1, -10, -2,
    -10, -3, -10, -4, -10, -5, -10, -6, -10, -7, -10, -8, -10, -9, -10, -10,
    -9, -10, -8, -10, -7, -10, -6, -10, -5, -10, -4, -10, -3, -10, -2, -10,
    -1, -10, 0, -10, 1, -9, 2, -8, 3, -7, 4, -6, 5, -5, 6, -4,
    7, -3, 8, -2, 9, -1, 11, 0, 11, 1, 11, 2, 11, 3, 11, 4,
    11, 5, 11, 6, 11, 7, 11, 8, 11, 9, 11, 10, 11, 11, 10, 11,
    9, 11, 8, 11, 7, 11, 6, 11, 5, 11, 4, 11, 3, 11, 2, 11,
    1, 11, 0, 11, -1, 10, -2, 9, -3, 8, -4, 7, -5, 6, -6, 5,
    -7, 4, -8, 3, -9, 2, -10, 1, -11, 0, -11, -1, -11, -2, -11, -3,
    -11, -4, -11, -5, -11, -6, -11, -7, -11, -8, -11, -9, -11, -10, -11, -11,
    -10, -11, -9, -11, -8, -11, -7, -11, -6, -11, -5, -11, -4, -11, -3, -11,
    -2, -11, -1, -11, 0, -11, 1, -10, 2, -9, 3, -8, 4, -7, 5, -6,
    6, -5, 7, -4, 8, -3, 9, -2, 10, -1, 12, 0, 12, 1, 12, 2,
    12, 3, 12, 4, 12, 5, 12, 6, 12, 7, 12, 8, 12, 9, 12, 10,
    12, 11, 12, 12, 11, 12, 10, 12, 9, 12, 8, 12, 7, 12, 6, 12,
    5, 12, 4, 12, 3, 12, 2, 12, 1, 12, 0, 12, -1, 11, -2, 10,
    -3, 9, -4, 8, -5, 7, -6, 6, -7, 5, -8, 4, -9, 3, -10, 2,
    -11, 1, -12, 0, -12, -1, -12, -2, -12, -3, -12, -4, -12, -5, -12, -6,
    -12, -7, -12, -8, -12, -9, -12, -10, -12, -11, -12, -12, -11, -12, -10, -12,
    -9, -12, -8, -12, -7, -12, -6, -12, -5, -12, -4, -12, -3, -12, -2, -12,
    -1, -12, 0, -12, 1, -11, 2, -10, 3, -9, 4, -8, 5, -7, 6, -6,
    7, -5, 8, -4, 9, -3, 10, -2, 11, -1, 13, 0, 13, 1, 13, 2,
    13, 3, 13, 4, 13, 5, 13, 6, 13, 7, 13, 8, 13, 9, 13, 10,
    13, 11, 13, 12, 13, 13, 12, 13, 11, 13, 10, 13, 9, 13, 8, 13,
    7, 13, 6, 13, 5, 13, 4, 13, 3, 13, 2, 13, 1, 13, 0, 13,
    -1, 12, -2, 11, -3, 10, -4, 9, -5, 8, -6, 7, -7, 6, -8, 5,
    -9, 4, -10, 3, -11, 2, -12, 1, -13, 0, -13, -1, -13, -2, -13, -3,
    -13, -4, -13, -5, -13, -6, -13, -7, -13, -8, -13, -9, -13, -10, -13, -11,
    -13, -12, -13, -13, -12, -13, -11, -13, -10, -13, -9, -13, -8, -13, -7, -13,
    -6, -13, -5, -13, -4, -13, -3, -13, -2, -13, -1, -13, 0, -13, 1, -12,
    2, -11, 3, -10, 4, -9, 5, -8, 6, -7, 7, -6, 8, -5, 9, -4,
    10, -3, 11, -2, 12, -1, 14, 0, 14, 1, 14, 2, 14, 3, 14, 4,
    14, 5, 14, 6, 14, 7, 14, 8, 14, 9, 14, 10, 14, 11, 14, 12,
    14, 13, 14, 14, 13, 14, 12, 14, 11, 14, 10, 14, 9, 14, 8, 14,
    7, 14, 6, 14, 5, 14, 4, 14, 3, 14, 2, 14, 1, 14, 0, 14,
    -1, 13, -2, 12, -3, 11, -4, 10, -5, 9, -6, 8, -7, 7, -8, 6,
    -9, 5, -10, 4, -11, 3, -12, 2, -13, 1, -14, 0, -14, -1, -14, -2,
    -14, -3,
};
// END exe table kNeighbourSteps

/* 0x467C70 (thiscall, no arguments; ret 0): the scan of the cells around the vehicle for an object of kind 8 with word0C 0x1F.
   The packed position (+0x18, low word x, high word y, signed) is the centre. The 593 neighbours are the (dx, dy) pairs of the
   table at 0x5F8130: dx is the signed byte at 4k, dy the signed byte at 4k + 1 (the other two bytes of an entry are not read).
   A neighbour counts only when x + dx and y + dy are both below the map width (unsigned compares). Its cell word is the object id
   (zero is skipped); the id is taken when the object's kind byte (+0x0A) is 8, the test of the helper 0x402D90 (inlined here),
   and its word0C is 0x1F. Returns that id, or 0 when no neighbour matches. */
uint32_t game::simulation::CVehicle::FindNearbyMarkedObject()
{
    const uint32_t packed = static_cast<uint32_t>(static_cast<int>(pos));
    const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const int8_t *table = kNeighbourSteps;
    for (uint32_t k = 0; k < 593; ++k) {
        const int32_t dx = table[2 * k];
        const int32_t dy = table[2 * k + 1];
        const uint32_t nx = static_cast<uint32_t>(x + dx);
        const uint32_t ny = static_cast<uint32_t>(y + dy);
        if (nx >= width || ny >= width) {
            continue;
        }
        const uint16_t *grid = game::map::Landscape::Get().CellWords();
        const uint32_t id = grid[width * ny + nx];
        if (id == 0) {
            continue;
        }
        const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
        if (obj == nullptr || obj->kind != game::simulation::ObjectKind::Building) {
            continue;
        }
        if (obj->buildingKind == BuildingKind::Shipyard) {
            return id;
        }
    }
    return 0;
}

/* 0x46E6F0 (thiscall, no arguments; ret 0): the id of the first object of a neighbour scan of the vehicle's cell. The scan walks the 465 pairs of the offset table at 0x5F8130 (dx at 4k, dy at 4k + 1, signed bytes), reads the cell word of the grid 0x681E08 (width 0x6829A8) when both coordinates are below the width, calls the cdecl helper 0x402D90 on a non-zero cell word, and returns the first id whose object has word +0x0C equal to 0x17. Else 0. What the value 0x17 means is not established. */
uint32_t game::simulation::CVehicle::FindNearbyWord0C17()
{
    const uint32_t packed = static_cast<uint32_t>(static_cast<int>(pos));
    const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const int8_t *table = kNeighbourSteps;
    for (uint32_t k = 0; k < 465; ++k) {
        const int32_t dx = table[2 * k];
        const int32_t dy = table[2 * k + 1];
        const uint32_t nx = static_cast<uint32_t>(x + dx);
        const uint32_t ny = static_cast<uint32_t>(y + dy);
        if (nx >= width || ny >= width) {
            continue;
        }
        const uint16_t *grid = game::map::Landscape::Get().CellWords();
        const uint32_t cell = grid[width * ny + nx];
        if (cell == 0) {
            continue;
        }
        const uint32_t id = game::simulation::CObjectList::KindEightIdOrZero(cell); /* 0x402D90 */
        if (id == 0) {
            continue;
        }
        const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
        if (obj->type == 0x17) {
            return id;
        }
    }
    return 0;
}

uint32_t CC_THISCALL S4R_CVehicle_FindNearbyWord0C17(game::simulation::CVehicle *self)
{
    const uint32_t id = self->FindNearbyWord0C17();
    S4R_NO_TAIL_JUMP();
    return id;
}

uint32_t CC_THISCALL S4R_CVehicle_FindNearbyMarkedObject(game::simulation::CVehicle *self)
{
    const uint32_t id = self->FindNearbyMarkedObject();
    S4R_NO_TAIL_JUMP();
    return id;
}

/* 0x4640D0 (thiscall, no arguments; ret 0): see CVehicle.hpp. The helper 0x402DB0 (cdecl, hooked) returns its argument when
   the object at that id has kind 0x10, else 0. The owner reference is the dword at +0x50 of the block at +0x60. */
uint32_t game::simulation::CVehicle::FindOwnedNeighbour()
{
    if (Race() == game::RaceKind::Vikings) {
        return 0;
    }
    const uint32_t ownerRef = typeData->ownerRef50;
    const uint32_t packed = static_cast<uint32_t>(static_cast<int>(pos));
    const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const int8_t *table = kNeighbourSteps;
    for (uint32_t k = 0; k < 91; ++k) {
        const int32_t dx = table[2 * k];
        const int32_t dy = table[2 * k + 1];
        const uint32_t nx = static_cast<uint32_t>(x + dx);
        const uint32_t ny = static_cast<uint32_t>(y + dy);
        if (nx >= width || ny >= width) {
            continue;
        }
        const uint16_t *grid = game::map::Landscape::Get().ObjectStore();
        const uint32_t cell = grid[width * ny + nx];
        if (cell == 0) {
            continue;
        }
        const uint32_t id = game::simulation::CPile::IdIfPile(cell); /* 0x402DB0 */
        if (id == 0) {
            continue;
        }
        void *obj = game::simulation::CObjectList::Instance()[id];
        const uint32_t objRef = static_cast<ObjectBase *>(obj)->CallSlot15();
        if (objRef != ownerRef) {
            continue;
        }
        if (static_cast<int32_t>(static_cast<ObjectBase *>(obj)->CallGetHealth()) > 0) {
            return id;
        }
    }
    return 0;
}

uint32_t CC_THISCALL S4R_CVehicle_FindOwnedNeighbour(game::simulation::CVehicle *self)
{
    const uint32_t id = self->FindOwnedNeighbour();
    S4R_NO_TAIL_JUMP();
    return id;
}

void CC_THISCALL S4R_CVehicle_AdvanceMotion(game::simulation::CVehicle *self)
{
    self->AdvanceMotion();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CVehicle_Write(game::simulation::CVehicle *self, msvc6::OStream *stream)
{
    self->Write(*stream);
    S4R_NO_TAIL_JUMP();
}

namespace {

/* the record a new walk task starts from: every byte the original writes; dir and duration 0xFF */
CEntityTask WalkTask(uint8_t type, uint8_t frames, uint16_t x, uint16_t y, uint16_t job, uint16_t word10)
{
    CEntityTask task;
    task.vtbl = reinterpret_cast<void *>(0x005C3018u);
    task.type = type;
    task.entity = 0;
    task.dir = 0xFF;
    task.duration = 0xFF;
    task.frames = frames;
    task.trigger = 0;
    task.x = x;
    task.y = y;
    task.gfxJob = job;
    task.word10 = word10;
    task.word12 = 0;
    task.visible = 1;
    task.forward = 1;
    return task;
}

} /* namespace */

/* 0x46A520 (see CVehicle.hpp). The original's inserts are the vector's (0x46ACE0 one record, 0x46AFA0 the fill insert of one),
   its clear is the erase of the whole list. */
uint8_t game::simulation::CVehicle::QueueWalkTasks(uint32_t x, uint32_t y, uint32_t flags)
{
    const uint16_t job = static_cast<uint16_t>(typeData->job18);
    const uint8_t frames = static_cast<uint8_t>(S4R_GfxFrames30(resources::CGfxManager::Current(),
                                                                static_cast<int>(static_cast<unsigned>(Race())), typeData->job18));
    auto clearTasks = [this]() {
        CEntityTask::ListEraseRange(&tasks, tasks.first, tasks.last);
        taskCursor = 0;
    };
    auto append = [this](const CEntityTask &task) { tasks.PushBack(task); };

    if ((flags & 1u) != 0) {
        /* a repeating list: the first time the present list is kept (bit 1) or cleared, and gets the loop's start record */
        if (taskLoopStart == 0) {
            if ((flags & 2u) == 0)
                clearTasks();
            append(WalkTask(8, frames, 0xFFFF, 0xFFFF, job, 0));
            taskLoopStart = static_cast<uint8_t>(tasks.Size());
        }
        append(WalkTask(8, frames, static_cast<uint16_t>(x), static_cast<uint16_t>(y), job, 0));
    } else {
        if ((flags & 2u) == 0) {
            clearTasks();
            taskLoopStart = 0;
        } else if (taskLoopStart != 0) {
            return 0;
        }
        const uint8_t walkType = (flags & 4u) != 0 ? 6 : 7;
        if ((flags & 0x10u) != 0) {
            append(WalkTask(0x24, frames, 0, 0, job, 0));
        } else {
            /* with bit 2 a vehicle looks for another object near the target */
            uint16_t otherId = 0;
            if (kind == ObjectKind::Vehicle && (flags & 4u) != 0) {
                game::map::SpiralSearch search;
                search.Init(static_cast<int32_t>(x), static_cast<int32_t>(y), 10);
                search.mask = static_cast<uint32_t>((1 << Player()) >> 1);
                search.limit = 0xC00;
                game::simulation::ObjectBase *found = nullptr;
                while ((search.Step(&found) & 0xFFu) != 0) {
                    if (found->id != id) {
                        otherId = found->id;
                        break;
                    }
                }
            }
            if (otherId != 0)
                append(WalkTask(0x0A, frames, 0, 0, job, otherId));
            else
                append(WalkTask(walkType, frames, static_cast<uint16_t>(x), static_cast<uint16_t>(y), job, 0));
        }
    }

    if (taskCursor != 0)
        return 0;
    taskCursor = 1;
    return 1;
}

uint8_t CC_THISCALL S4R_CVehicle_QueueWalkTasks(game::simulation::CVehicle *self, uint32_t x, uint32_t y, uint32_t flags)
{
    const uint8_t result = self->QueueWalkTasks(x, y, flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x469300 (thiscall, one argument: the stream; ret 4; returns this): the base load constructor of a vehicle.
   Frame: handler 0x5B40CD (__CxxFrameHandler, FuncInfo 0x610978), trylevel 0 after MovingEntity::Read, 1 while the
   record list is empty and the list loads, 2 after the list loaded. Unwind actions: state 0 MovingEntity::Destruct (0x479CD0),
   state 1 frees the list's block (0x46AC80: operator delete of _First, then the three pointers zeroed), state 2 the list's
   destructor body (0x41EE10 in the exe; msvc6::List::Destroy here).
   Stream order: MovingEntity::Read; the three list pointers zeroed; ObjectIdList::Load at +0x98; the vptr 0x5CA9AC; the
   version (dword). A version of 0 stops there. Otherwise: ten bytes (short reads, low byte) at +0x64..+0x6D, the dword +0x70,
   the global bool 0x731EF4, the bytes +0x74..+0x77 (short reads), the words +0x78..+0x80, a float text token (spaces
   skipped, then characters up to a space, atof) at +0x84, the byte +0x45 (short read, low byte), and the dword count of
   the records: each record is read by PersistenceRegistry::ReadObject (0x4088D0), cast by __RTDynamicCast to CEntityTask
   (type 0x626D38, from CPersistence 0x626890) and inserted at the end of the list (0x46AFA0, insert of one).
   A version of 2 or more reads the word +0x6E last. The original's throw after that (taken for `version <= 1 && version >= 3`)
   is never true, so it is not ported.
   Not reproduced: the byte at +0x88 (the list's allocator slot, which nothing reads) is copied from an uninitialised stack
   byte in the original; the port leaves it. */
void game::simulation::CVehicle::InitialiseLoaded(msvc6::IStream &stream)
{
    /* state 1: the record list is empty; the unwind action frees its block (0x46AC80) */
    tasks.first = nullptr;
    tasks.last = nullptr;
    tasks.end = nullptr;
    msvc6::UnwindGuard onTasksThrow([this] {
        msvc6::OperatorDelete(tasks.first);
        tasks.first = nullptr;
        tasks.last = nullptr;
        tasks.end = nullptr;
    });
    idList.Load(stream);

    /* state 2: the list is loaded; the unwind action is the list's destructor body (0x41EE10) */
    msvc6::UnwindGuard onListThrow([this] {
        reinterpret_cast<msvc6::List<uint32_t> *>(&idList)->Destroy();
    });
    uint32_t version = 0;
    stream >> &version;
    if (version >= 1) {
        int16_t shortTemp = 0;
        /* the original reads a short into one temporary and stores its low byte */
        auto readLowByte = [&stream, &shortTemp]() -> uint8_t {
            stream >> &shortTemp;
            return static_cast<uint8_t>(shortTemp);
        };
        flags64 = readLowByte();
        turnDistance = readLowByte();
        turnState = readLowByte();
        kindByte = readLowByte();
        gfxFrameCounter = readLowByte();
        gfxFrameCount = readLowByte();
        stepDivisor6A = readLowByte();
        ammoCount = readLowByte();
        taskCursor = readLowByte();
        taskLoopStart = readLowByte();
        stream >> &readyAtTick;
        /* the global bool 0x731EF4 (the ship event flags byte, CShip::EventFlag): read as a bool straight into the global */
        stream >> reinterpret_cast<bool *>(&CShip::EventFlag());
        kind7CountStart = readLowByte();
        count75 = readLowByte();
        kind14CountStart = readLowByte();
        count77 = readLowByte();
        stream >> &countedDeliveries;
        stream >> &deliveryTarget;
        stream >> &progressStepPerDelivery;
        stream >> &word7E;
        stream >> &word80;

        /* the float: skip spaces, then read up to and including the next space (no bounds check, as the original) */
        char buffer[256] = {};
        do {
            stream.InRead(buffer, 1);
        } while (buffer[0] == ' ');
        char *cursor = buffer + 1;
        bool isSpace = false;
        do {
            stream.InRead(cursor, 1);
            isSpace = (*cursor == ' ');
            ++cursor;
        } while (!isSpace);
        progressScale = static_cast<float>(crt_atof(buffer));

        stepRemaining = readLowByte();

        uint32_t recordCount = 0;
        stream >> &recordCount;
        const void *const persistenceType = game::RttiTypes::CPersistence();
        const void *const entityTaskType = reinterpret_cast<const void *>(static_cast<uintptr_t>(0x00626D38u));
        for (uint32_t index = 0; index < recordCount; ++index) {
            void *const object = S4R_PersistenceRegistry_ReadObject(&stream);
            CEntityTask *const record = static_cast<CEntityTask *>(
                msvc6::RTDynamicCast(object, 0, persistenceType, entityTaskType, 1));
            /* the original's element copy (0x413E30) ends with the CEntityTask vtable 0x5C3018, not the record's */
            CEntityTask *const element = tasks.Insert(tasks.last, record);
            element->vtbl = reinterpret_cast<void *>(static_cast<uintptr_t>(0x005C3018u));
        }

        if (version >= 2)
            stream >> &flags6E;
    }

    onListThrow.Dismiss();
    onTasksThrow.Dismiss();
}

/* state 0 of the original's frame: MovingEntity::Read is done, and its unwind action is MovingEntity::Destruct (0x479CD0) */
game::simulation::CVehicle::CVehicle(msvc6::IStream &stream) : MovingEntity(stream)
{
    msvc6::UnwindGuard onBaseThrow([this] { MovingEntity::Destruct(); });
    InitialiseLoaded(stream);
    onBaseThrow.Dismiss();
}

/* 0x469300 (thiscall, one argument: the stream; ret 4; returns this) as a hook entry */
game::simulation::CVehicle *CC_THISCALL S4R_CVehicle_LoadBase(game::simulation::CVehicle *self, msvc6::IStream *stream)
{
    /* a base constructor: the derived constructors are C++ now, so only the hook reaches this; it keeps the binary's vtable */
    self->MovingEntity::Read(stream);
    msvc6::UnwindGuard onBaseThrow([self] { self->MovingEntity::Destruct(); });
    self->InitialiseLoaded(*stream);
    self->StoreExeVtable(0x005CA9ACu);
    onBaseThrow.Dismiss();
    S4R_NO_TAIL_JUMP();
    return self;
}



namespace game::simulation {

CVehicle::~CVehicle() { DestroyBase(); }

void CVehicle::WriteSaveRecord(msvc6::OStream &stream) { CVehicle::Write(stream); }
void CVehicle::ClearSelectionMarks() { SetTypeRecordAndRegister(); }
void CVehicle::EntitySlot4() { game::tasks::ReleaseObjectTasks(this); }
void CVehicle::ApplyDamage(int amount) { TakeDamage(amount); }
/* 0x46AA40 was rebuilt as a member of the cart (NotifyObjectReleased); it uses the fields of CVehicle only */
void CVehicle::EntitySlot16(int value) { reinterpret_cast<CCart *>(this)->NotifyObjectReleased(static_cast<uint32_t>(value)); }
void CVehicle::RegisterCellIfFlagged() { RegisterIfFlag25(); }
uint32_t CVehicle::ReceiveEvent(void *event)
{
    reinterpret_cast<CBuilding *>(this)->PostEvent(static_cast<const game::tasks::CEntityEvent *>(event)); /* 0x471130 */
    return 0;
}
unsigned CVehicle::EntitySlot21() { return GetFlags6E(); }
unsigned CVehicle::EntitySlot23(int value) { return SetFlags6E(static_cast<unsigned>(value)); }
unsigned CVehicle::EntitySlot24(int value) { return ClearFlags6E(static_cast<unsigned>(value)); }
void CVehicle::VirtualLogicUpdate() { LogicUpdate(); }
void CVehicle::VirtualDiscardEvents() { ClearEvents(); }
/* 0x46A8F0 was rebuilt as CShip::HandleEvent; it uses the fields of CVehicle only */
void CVehicle::VirtualHandleEvent(game::tasks::CEntityEvent *event) { reinterpret_cast<CShip *>(this)->CShip::HandleEvent(event); }
void CVehicle::VirtualSetTaskList(game::tasks::EntityTaskList *list, int unused) { SetTaskList(list, unused); }
bool CVehicle::VirtualTestKind() { return TestKindAndFlag2000000(); }
void CVehicle::VirtualSlot30(uint32_t first, uint32_t second) { NoOpSlot30(first, second); }
void CVehicle::VirtualSlot31(uint32_t argument) { NoOpSlot31(argument); }
uint32_t CVehicle::VirtualSlot32(uint32_t argument) { NoOpSlot32(argument); return 0; }
void CVehicle::VirtualSlot33(uint32_t first, uint32_t second) { NoOpSlot33(first, second); }
void CVehicle::VirtualSlot34(uint32_t first, uint32_t second) { NoOpSlot34(first, second); }
uint32_t CVehicle::VirtualSlot35(uint32_t first, uint32_t second) { return static_cast<uint32_t>(GetPositionPacked(first, second)); }
void CVehicle::VirtualStepWalk() { StepWalk(); }
void CVehicle::VirtualSlot37(uint32_t argument) { NoOpSlot37(argument); }
void CVehicle::VirtualAddByte6B(uint32_t amount) { AddByte6B(amount); }
void CVehicle::VirtualRelinkRoleAndNotify() { RelinkRoleAndNotify(); }
void CVehicle::VirtualAppendOwnIdNode(uint32_t argument) { AppendOwnIdNode(argument); }
void CVehicle::VirtualNotifyListSlot20(uint32_t argument) { NotifyListSlot20(argument); }
void CVehicle::VirtualSetField14Bit2000() { SetField14Bit2000(); }
void CVehicle::VirtualClearField14Bit2000() { ClearField14Bit2000(); }
void CVehicle::VirtualSlot45(uint32_t) {} /* 0x45FA20: only the return */
void CVehicle::VirtualDrawSprite() { DrawSprite(); }
void CVehicle::VirtualSlot48(uint32_t) {} /* 0x45FA30: only the return */
uint32_t CVehicle::VirtualHasByte6B() { return HasByte6B(); }
uint32_t CVehicle::VirtualReadByte6B() { return ReadByte6B(); }
uint32_t CVehicle::VirtualSlot53() { DecrementByte6B(); return 0; }

} /* namespace game::simulation */
