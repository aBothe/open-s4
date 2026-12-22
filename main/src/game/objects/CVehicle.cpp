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
#include "s4.h"
#include "game/objects/DrawRecordConstants.hpp"
#include "game/objects/CVehicle.hpp"
#include "game/CEntityTask.hpp"
#include "game/CGameClock.hpp"
#include "game/ObjectIdList.hpp"
#include "game/objects/ObjectIdList.hpp"
#include "resources/CGfxManager.hpp"
#include "game/map/HexDistance.hpp"
#include "game/BucketUnlink.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/CObjectList.hpp"

namespace game::simulation {

/* the event manager (the global at 0xA32A28 holds its pointer; its +0x24 object is the sender, whose slot 4 sends) */
#define VEHICLE_EVENT_MANAGER_GLOBAL ((void **)(uintptr_t)0x00A32A28)
#define VEHICLE_EVENT_SENDER_OFFSET 0x24
/* the event sent when a vehicle's health reaches zero (its meaning is not named yet) */
#define VEHICLE_ZERO_HEALTH_EVENT 0x5B
/* the first argument of that event send (not named yet) */
#define VEHICLE_ZERO_HEALTH_EVENT_ARG 0x3F
/* the sender's slot for the event (0x10 / 4) */
#define VEHICLE_EVENT_SEND_SLOT 4
/* the CVehicle vtable, the list erase (ecx = list, two stack arguments: the out iterator and the node; ret 8), the
   MovingEntity base destructor (0x479CD0) and the layout of the list and buffer fields of the destructor */
#define VEHICLE_VTBL                ((void *)0x005CA9ACu)
#define VEHICLE_LIST_ERASE_ADDR     0x00420500u
#define VEHICLE_BASE_DESTRUCT_ADDR  0x00479CD0u
#define VEHICLE_OFF_LIST            0x98u   /* the list object: its sentinel at +0x9C, its size at +0xA0 */
#define VEHICLE_OFF_SENTINEL        0x9Cu
#define VEHICLE_OFF_SIZE            0xA0u
#define VEHICLE_OFF_BUFFER          0x8Cu   /* a buffer and its end and capacity words at +0x90 and +0x94 */
/* the health getter's virtual slot (0x28 / 4) */
#define VEHICLE_GET_HEALTH_SLOT 10
/* the table of the eight health frames of a vehicle (dwords; 0x51 .. 0x58 in the game) */
#define VEHICLE_HEALTH_FRAME_TABLE 0x0062C2D4u

/* 0x46AAD0: the amount above the type's cap is halved (at least 1) and taken from the health */
void CVehicle::TakeDamage(int amount)
{
    if (amount <= 0) {
        return;
    }
    /* the cap: the int at +0x34 of the type data (the pointee's type is not named) */
    int cap = *(int *)((uint8_t *)typeData + 0x34);
    int damage = 1;
    if (amount > cap && amount - cap > 1) {
        damage = (amount - cap) >> 1;
    }
    /* the position is read before the damage, as the original does */
    const game::map::MapPosition pos0 = pos;
    SubHealth(damage);
    if (((unsigned(CC_THISCALL *)(void *))VFUNC(this, VEHICLE_GET_HEALTH_SLOT))(this) != 0) {
        return;
    }
    /* the original passes (pos >> 16) and (pos & 0xFFFF) as the third and fourth arguments */
    void *manager = *VEHICLE_EVENT_MANAGER_GLOBAL;
    void *sender = *(void **)((uint8_t *)manager + VEHICLE_EVENT_SENDER_OFFSET);
    /* seven arguments: the original pushes 0, 0, 0 and then the position words, the event and its first argument */
    ((void (CC_THISCALL *)(void *, int, int, int, int, int, int, int))VFUNC(sender, VEHICLE_EVENT_SEND_SLOT))(
        sender, VEHICLE_ZERO_HEALTH_EVENT_ARG, VEHICLE_ZERO_HEALTH_EVENT, pos0.X(), pos0.Y(), 0, 0, 0);
}

/* 0x467D30: the frame of the vehicle's sprite by its health; the eight frames of the game's table (see the header) */
int CVehicle::HealthFrame()
{
    if (typeData == nullptr) {
        return 0;
    }
    /* the divisor at +0x30 of the type data (the type struct is not named; the name is a guess from its use) */
    const uint32_t divisor = *(const uint32_t *)((const uint8_t *)typeData + 0x30);
    if (divisor == 0) {
        return 0;
    }
    const uint32_t health = ((unsigned(CC_THISCALL *)(void *))VFUNC(this, VEHICLE_GET_HEALTH_SLOT))(this);
    const uint32_t q = (health * 7u) / divisor;
    const uint32_t index = 7u - q;
    return *(const int *)(uintptr_t)(VEHICLE_HEALTH_FRAME_TABLE + index * 4u);
}

/* 0x46A020: the motion of the vehicle by the clock. The raw offsets are those of the original (see CVehicle.hpp). */
#define VEHICLE_OFF_LAST_CLOCK 0x2C
#define VEHICLE_OFF_STATE 0x14
#define VEHICLE_OFF_STEP24 0x24
#define VEHICLE_OFF_FLAG64 0x64
#define VEHICLE_OFF_MOVING65 0x65
#define VEHICLE_OFF_KIND67 0x67
#define VEHICLE_OFF_COUNTER68 0x68
#define VEHICLE_OFF_DIV69 0x69
#define VEHICLE_OFF_DIV6A 0x6A
#define VEHICLE_STATE_FLAG_40000 0x00040000u
/* the helpers (thiscall; not rebuilt): 0x46A160 gets the time and returns the part of it that moves (eax); 0x479FF0
   gets the distance of the step */
#define VEHICLE_HELPER_46A160 0x0046A160u
#define VEHICLE_HELPER_479FF0 0x00479FF0u

void CVehicle::AdvanceMotion()
{
    const uint32_t clock = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    uint8_t *raw = (uint8_t *)this;
    uint32_t delta = clock - *(uint32_t *)(raw + VEHICLE_OFF_LAST_CLOCK);
    if (delta == 0) {
        return;
    }
    *(uint32_t *)(raw + VEHICLE_OFF_LAST_CLOCK) = clock;
    if (raw[VEHICLE_OFF_MOVING65] != 0) {
        delta = ((unsigned(CC_THISCALL *)(void *, uint32_t))(uintptr_t)VEHICLE_HELPER_46A160)(this, delta);
        if (delta == 0) {
            return;
        }
    }
    const uint8_t kind = raw[VEHICLE_OFF_KIND67];
    if (kind == 16) {
        /* kind 16: the counter at +0x24 keeps the remainder of its step (the step is the modulus at +0x69) */
        raw[VEHICLE_OFF_STEP24] = (uint8_t)((raw[VEHICLE_OFF_STEP24] + delta) % raw[VEHICLE_OFF_DIV69]);
        return;
    }
    if (kind != 6 && kind != 17) {
        return;
    }
    /* kinds 6 and 17: nothing moves when bit 3 of the byte at +0x64 is set */
    if (raw[VEHICLE_OFF_FLAG64] & 8) {
        return;
    }
    uint32_t remainder;
    if ((*(const uint32_t *)(raw + VEHICLE_OFF_STATE) & VEHICLE_STATE_FLAG_40000) == 0) {
        remainder = (raw[VEHICLE_OFF_STEP24] + delta) % raw[VEHICLE_OFF_DIV69];
    } else {
        /* the second counter at +0x68 with the modulus of twice the one at +0x69; the step's half is kept at +0x24 */
        const uint32_t modulus = (uint32_t)raw[VEHICLE_OFF_DIV69] << 1;
        remainder = (raw[VEHICLE_OFF_COUNTER68] + delta) % modulus;
        raw[VEHICLE_OFF_COUNTER68] = (uint8_t)remainder;
        remainder >>= 1;
    }
    raw[VEHICLE_OFF_STEP24] = (uint8_t)remainder;
    const uint32_t distance = (delta << 8) / raw[VEHICLE_OFF_DIV6A];
    ((void (CC_THISCALL *)(void *, uint32_t))(uintptr_t)VEHICLE_HELPER_479FF0)(this, distance);
}

}

/* 0x469250 (thiscall, no arguments; ret 0): the body of the vehicle base destructor (see CVehicle.hpp). The list
   erase is 0x420500 per node, from the head's successor on; the next node is read before the erase, as the original. */
void game::simulation::CVehicle::DestroyBase()
{
    *(void **)this = VEHICLE_VTBL;

    uint8_t *self = (uint8_t *)this;
    void **sentinel = *(void ***)(self + VEHICLE_OFF_SENTINEL);
    void **node = (void **)sentinel[0];
    while (node != sentinel) {
        void **next = (void **)node[0];
        void *out = nullptr;
        ((void (CC_THISCALL *)(void *, void **, void **))(uintptr_t)VEHICLE_LIST_ERASE_ADDR)(self + VEHICLE_OFF_LIST, (void **)&out, node);
        node = next;
    }

    game_delete(sentinel);
    *(void **)(self + VEHICLE_OFF_SENTINEL) = nullptr;
    *(uint32_t *)(self + VEHICLE_OFF_SIZE) = 0;

    game_delete(*(void **)(self + VEHICLE_OFF_BUFFER));
    *(void **)(self + VEHICLE_OFF_BUFFER) = nullptr;
    *(void **)(self + 0x90) = nullptr;
    *(void **)(self + 0x94) = nullptr;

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
    field14 |= 0x2000;
}

/* 0x4637D0 (see CVehicle.hpp): bit 0x2000 of field14 (+0x14) is cleared */
void game::simulation::CVehicle::ClearField14Bit2000()
{
    field14 &= ~0x2000;
}

/* 0x46AA20 (see CVehicle.hpp): the list at +0x98 gets a node with the object's id and the argument.
   The append is the rebuilt ObjectIdList::AppendIdAndNotify (0x47A0E0). */
void game::simulation::CVehicle::AppendOwnIdNode(uint32_t arg)
{
    game::simulation::ObjectIdList *list = reinterpret_cast<game::simulation::ObjectIdList *>(reinterpret_cast<uint8_t *>(this) + VEHICLE_OFF_LIST);
    S4R_ObjectIdList_AppendIdAndNotify(list, arg, static_cast<uint32_t>(id));
}

/* 0x46AA60 (see CVehicle.hpp): the list at +0x98 gets the argument through its slot-20 notification */
void game::simulation::CVehicle::NotifyListSlot20(uint32_t arg)
{
    void *list = reinterpret_cast<uint8_t *>(this) + VEHICLE_OFF_LIST;
    NotifyObjectIdsSlot20(list, arg);
}

/* 0x469DC0 (see CVehicle.hpp): the base draw routine. The table entry, the job and the gfx call match CCart::DrawSprite, without
   its work-state offset. */
void game::simulation::CVehicle::DrawSprite()
{
    const uint8_t *self = reinterpret_cast<const uint8_t *>(this);
    const uint8_t a = static_cast<uint8_t>(self[0x20] & 0x0Fu);
    const uint8_t *type = static_cast<const uint8_t *>(typeData);
    const uint8_t *entry = reinterpret_cast<const uint8_t *>(uintptr_t(0x005CA870)) + 20u * (self[0x66] & 0x7Fu);
    const uint32_t word0 = *reinterpret_cast<const uint32_t *>(entry);
    const uint32_t dir = *reinterpret_cast<const uint32_t *>(entry + 4);
    const uint32_t frame = *reinterpret_cast<const uint32_t *>(entry + 8);
    const uint32_t job = (word0 == 0) ? *reinterpret_cast<const uint32_t *>(type + 0x1C)
                                      : *reinterpret_cast<const uint32_t *>(type + 0x20) + word0 - 1u;
    resources::CGfxManager *gfx = static_cast<resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C));
    S4R_GfxGetImage30(gfx, reinterpret_cast<uintptr_t *>(uintptr_t(draw::kRecordBlock)), a, job, static_cast<int>(dir), frame, 0u, 0);
    GAME_VAR(uint32_t, 0x00732CA4) = 0;
}

/* 0x469E30 (see CVehicle.hpp): the byte at +0x6B, zero-extended */
uint32_t game::simulation::CVehicle::ReadByte6B()
{
    return reinterpret_cast<const uint8_t *>(this)[0x6B];
}

/* 0x469E20 (see CVehicle.hpp): 1 when the byte at +0x6B is nonzero, else 0 */
uint32_t game::simulation::CVehicle::HasByte6B()
{
    return reinterpret_cast<const uint8_t *>(this)[0x6B] != 0 ? 1u : 0u;
}

/* 0x469E40 (see CVehicle.hpp): the byte at +0x6B goes down by one when it is above zero */
void game::simulation::CVehicle::DecrementByte6B()
{
    uint8_t *b = reinterpret_cast<uint8_t *>(this);
    if (b[0x6B] > 0)
        --b[0x6B];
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
    uint8_t *b = reinterpret_cast<uint8_t *>(this);
    uint32_t sum = static_cast<uint32_t>(b[0x6B]) + amount;
    const uint8_t *type = static_cast<const uint8_t *>(this->typeData);
    const uint32_t cap = *reinterpret_cast<const uint32_t *>(type + 0x54);
    if (sum > cap)
        sum = cap;
    b[0x6B] = static_cast<uint8_t>(sum);
}

/* 0x469D70 (see CVehicle.hpp): an empty body; the argument is ignored */
void game::simulation::CVehicle::NoOpSlot32(uint32_t unusedA)
{
    (void)unusedA;
}

/* 0x469E80 (see CVehicle.hpp): this+0x70 = the type data's dword +0x4C + value */
void game::simulation::CVehicle::SetField70(uint32_t value)
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    uint8_t *typeData = *reinterpret_cast<uint8_t **>(self + 0x60);
    *reinterpret_cast<uint32_t *>(self + 0x70) = *reinterpret_cast<uint32_t *>(typeData + 0x4C) + value;
}

/* 0x469A90 (see CVehicle.hpp): kind 7 reads the byte +0x75, kind 0x14 the byte +0x77 */
bool game::simulation::CVehicle::IsCounterPending(uint32_t kind)
{
    const uint8_t *self = reinterpret_cast<const uint8_t *>(this);
    if (kind == 7) {
        return self[0x75] != 0;
    }
    if (kind == 0x14) {
        return self[0x77] != 0;
    }
    return false;
}

/* 0x469AC0 (see CVehicle.hpp): the counter of the kind goes down and the word +0x78 goes up */
void game::simulation::CVehicle::DecrementCounter(uint32_t kind)
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    if (kind == 7) {
        self[0x75] = static_cast<uint8_t>(self[0x75] - 1);
        ++*reinterpret_cast<uint16_t *>(self + 0x78);
    } else if (kind == 0x14) {
        self[0x77] = static_cast<uint8_t>(self[0x77] - 1);
        ++*reinterpret_cast<uint16_t *>(self + 0x78);
    }
}

/* 0x4699F0 (see CVehicle.hpp): clears the flags and the counters, then reads the counters from the type table at 0x7320C8 */
void game::simulation::CVehicle::ResetCounters()
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    *reinterpret_cast<uint32_t *>(self + 0x14) = (*reinterpret_cast<uint32_t *>(self + 0x14) & 0xFDFFFFFFu) | 0x01000100u;
    *reinterpret_cast<uint16_t *>(self + 0x78) = 0;
    *reinterpret_cast<uint16_t *>(self + 0x80) = 0;

    const uint32_t k = self[0x20] & 0xFu;
    const uint32_t index = *reinterpret_cast<uint16_t *>(self + 0xC) + 6u * k;
    const uint8_t *entry = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(0x007320C8u)) + 92u * index;
    const uint8_t first = entry[0];
    const uint8_t fourth = entry[4];
    self[0x74] = first;
    self[0x75] = first;
    self[0x76] = fourth;
    self[0x77] = fourth;

    const uint32_t sum = (static_cast<uint32_t>(fourth) + static_cast<uint32_t>(first)) & 0xFFFFu;
    *reinterpret_cast<uint16_t *>(self + 0x7A) = static_cast<uint16_t>(sum);
    *reinterpret_cast<uint16_t *>(self + 0x7C) = static_cast<uint16_t>(static_cast<int32_t>(0xFFFEu) / static_cast<int32_t>(sum));
    *reinterpret_cast<uint16_t *>(self + 0x7E) = 1;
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
    ((void (CC_THISCALL *)(void *))0x00469250)(this);
    if (flags & 1u)
        ((void (CC_CDECL *)(void *))0x005AFEF6)(this);
    return this;
}

/* 0x469980 (see CVehicle.hpp): slot 3, the type record and the registration */
void game::simulation::CVehicle::SetTypeRecordAndRegister()
{
    ObjectBase::ClearFlagBits9And10();

    /* the record index: word0C + 6 * (byte20 & 0xF), 92 bytes per record in the table at 0x7320C8 */
    const uint32_t index = static_cast<uint32_t>(this->word0C) + 6u * (static_cast<uint32_t>(this->byte20) & 0xFu);
    this->typeData = reinterpret_cast<void *>(0x007320C8 + 92u * index);

    ((void (CC_THISCALL *)(void *))VFUNC(this, 19))(this);

    /* kind 2 (byte +0xA) is registered with the ship search at the packed position */
    if (*(reinterpret_cast<const uint8_t *>(this) + 0xA) == 2) {
        const uint32_t packed = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + 0x18);
        ((int (CC_CDECL *)(uint32_t))0x00526CF0)(packed);
    }
}

/* 0x46A1C0 (see CVehicle.hpp): virtual slot 25, the logic update of the vehicle */
void game::simulation::CVehicle::LogicUpdate()
{
    AdvanceMotion();

    uint8_t *raw = reinterpret_cast<uint8_t *>(this);
    if ((*reinterpret_cast<uint32_t *>(raw + 0x14) & 0x1000000u) == 0) {
        raw[0x64] = 8;
        raw[0x65] = 0;
        raw[0x45] = 0;
        *reinterpret_cast<uint8_t *>(0x00731EF4) = 0;
        ConvertEventIntoGoal();
        if (*reinterpret_cast<uint8_t *>(0x00731EF4) != 0)
            ((void (CC_THISCALL *)(void *))VFUNC(this, 47))(this);
        else
            ((void (CC_THISCALL *)(void *))VFUNC(this, 36))(this);
        return;
    }

    const uint16_t word78 = *reinterpret_cast<uint16_t *>(raw + 0x78);
    const uint16_t word7A = *reinterpret_cast<uint16_t *>(raw + 0x7A);
    if (word78 < word7A) {
        RegisterForLogicUpdate(0x10);
        return;
    }

    /* the vehicle is complete: the debug report, then the virtual slot 40 */
    ((void (CC_CDECL *)(const char *, uint32_t))0x004F69B0)(
        reinterpret_cast<const char *>(0x0062C3A0), static_cast<uint32_t>(this->id));
    ((void (CC_THISCALL *)(void *))VFUNC(this, 40))(this);
}

/* 0x469AF0 (see CVehicle.hpp): virtual slot 40. The vehicle leaves its bucket of the table at 0x731EF8 and joins the bucket
   again with the flags 0x2030100 and the type data's dword at +0x28; the bucket counters (6-byte records at 0x731F16: a
   count that drops to zero and a count that rises) change with it. It is re-registered (0x526010), the virtual slot 47 is
   called, and the owner's statistics count the event (0x4B9780). For the human player's vehicles, a role message is shown
   for the kind (0x4F5D40), or the debug report for a kind outside 1..4 (0x4F69B0). */
void game::simulation::CVehicle::RelinkRoleAndNotify()
{
    void *table = reinterpret_cast<void *>(0x00731EF8);
    const uint32_t owner = static_cast<uint32_t>(this->byte20) >> 4;
    const uint32_t word0C = this->word0C;
    const uint32_t objId = this->id;

    game::simulation::UnlinkFromBucket(table, owner, word0C, objId);

    this->field14 = static_cast<int>(static_cast<uint32_t>(this->field14) & 0xFEFFFFFFu);

    /* the 6-byte record of the bucket (arg2 + 6 * owner): counter A drops to zero, counter B rises */
    uint16_t *counters = reinterpret_cast<uint16_t *>(0x00731F16);
    uint16_t *countA = counters + 3 * (word0C + 6 * owner);
    if (*countA != 0)
        *countA = static_cast<uint16_t>(*countA - 1);
    countA[1] = static_cast<uint16_t>(countA[1] + 1);

    const uint32_t typeFlags = *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(this->typeData) + 0x28);
    this->field14 = static_cast<int>(static_cast<uint32_t>(this->field14) | (typeFlags | 0x02030100u));

    game::simulation::InsertIntoBucket(table, owner, this->word0C, this->id);

    ObjectBase::Reregister();

    ((void (CC_THISCALL *)(void *))VFUNC(this, 47))(this);

    ((void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))0x004B9780)(
        reinterpret_cast<void *>(0x00795938), owner, this->word0C, 1u);

    const uint32_t human = static_cast<uint32_t>(ROLE_PLAYER);
    if (owner != human)
        return;

    const uint32_t kind = this->word0C;
    const uint32_t nibble = static_cast<uint32_t>(this->byte20) & 0xFu;
    if (kind - 1u > 3u) {
        /* the debug report for a kind that has no message */
        ((void (CC_CDECL *)(const char *, ...))0x004F69B0)(
            reinterpret_cast<const char *>(0x0062C348), nibble, kind);
        return;
    }

    uint32_t textId = 0;
    switch (kind) {
    case 1: textId = 0x7AB; break;
    case 2: textId = 0x77C; break;
    case 3: textId = 0x785; break;
    default:
        /* kind 4: the text depends on the low nibble of byte20 */
        if (nibble == 0) textId = 0x777;
        else if (nibble == 1) textId = 0x7AA;
        else if (nibble == 2) textId = 0x784;
        else textId = (nibble == 4) ? 0x122u : 0x777u;
        break;
    }

    const uint32_t packed = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + 0x18);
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
    uint8_t *self = (uint8_t *)this;
    int prev = (int8_t)self[0x44];
    int diff = dir - prev;
    if (diff == 0) {
        turnDistance = 0;
        return 0;
    }
    self[0x44] = (uint8_t)dir;
    bool clockwise = (diff > 0) ? (diff <= 3) : (diff < -3);
    int32_t tPrev = GAME_VAR(int32_t, 0x005CA84C + prev * 4);
    int32_t tDir = GAME_VAR(int32_t, 0x005CA84C + dir * 4);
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
    uint8_t *self = (uint8_t *)this;
    uint8_t *target = reinterpret_cast<uint8_t *>(game::simulation::CObjectList::Instance()[static_cast<unsigned>(id)]);
    uint32_t tpos = *(uint32_t *)(target + 0x18);
    uint32_t opos = *(uint32_t *)(self + 0x18);
    int dy = (int)((int32_t)tpos >> 16) - (int)((int32_t)opos >> 16);
    int dx = (int)(tpos & 0xffffu) - (int)(opos & 0xffffu);
    int dir = S4R_HexDirection(dx, dy);
    int dist = TurnToHeading(dir);

    uintptr_t gfx = (uintptr_t)GAME_VAR(void *, 0x00A32A28);
    void *sub = *(void **)(gfx + 0x20);
    uint16_t word = *(uint16_t *)(self + 0x8);
    uint32_t value = *(uint32_t *)(*(uint8_t **)(self + 0x60) + 0x48) + (uint32_t)dist;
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
    byte68 = 0;
    uint8_t a = (uint8_t)(((uint8_t *)this)[0x20] & 0xf);
    byte69 = (uint8_t)S4R_GfxFrames30(static_cast<resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C)), (int)a, job);
}

/* 0x46AA00 (see CVehicle.hpp): the kind byte is 0x11 or 0, and the state dword has bit 0x2000000 */
bool game::simulation::CVehicle::TestKindAndFlag2000000()
{
    uint8_t *self = (uint8_t *)this;
    uint8_t kind = self[VEHICLE_OFF_KIND67];
    bool kindOk = (kind == 0x11) || (kind == 0);
    return kindOk && (*(uint32_t *)(self + VEHICLE_OFF_STATE) & 0x2000000u) != 0;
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
void game::simulation::CVehicle::ApplyRecord(const uint8_t *rec)
{
    if (rec != nullptr) {
        if (static_cast<int8_t>(rec[6]) >= 0) {
            heading = static_cast<game::map::Heading>(rec[6]);
        }
        if (rec[0x14] != 0) {
            field14 |= 0x100;
        } else {
            field14 &= ~0x100;
        }
        kindByte = rec[4];
        SetGfxJob(*reinterpret_cast<const uint16_t *>(rec + 0xE));
    } else {
        field14 |= 0x100;
        kindByte = 0x11;
        SetGfxJob(*reinterpret_cast<const uint32_t *>(static_cast<uint8_t *>(typeData) + 0x18));
    }
    pad64[0] = 8;
    turnDistance = 0;
    stepRemaining = 0;
}

void CC_THISCALL S4R_CVehicle_ApplyRecord(game::simulation::CVehicle *self, const uint8_t *rec)
{
    self->ApplyRecord(rec);
    S4R_NO_TAIL_JUMP();
}

/* 0x46A420 (see CVehicle.hpp): the record ring step. The count is the signed (end - first) / 24, zero without a first entry. */
void game::simulation::CVehicle::StepRecordRing()
{
    uint8_t *self = (uint8_t *)this;
    uint8_t *first = *(uint8_t **)(self + 0x8C);
    uint8_t *end = *(uint8_t **)(self + 0x90);
    uint32_t count = 0;
    if (first != nullptr) {
        count = (uint32_t)((intptr_t)(end - first) / 24);
    }
    if ((uint32_t)self[0x6C] < count) {
        self[0x6C] = (uint8_t)(self[0x6C] + 1);
    } else {
        self[0x6C] = self[0x6D];
        if (self[0x6C] == 0) {
            /* the clear: the end becomes the first entry */
            *(uint8_t **)(self + 0x90) = first;
        }
    }
    ((void (CC_THISCALL *)(void *))VFUNC(this, 47))(this);
}

void CC_THISCALL S4R_CVehicle_StepRecordRing(game::simulation::CVehicle *self)
{
    self->StepRecordRing();
    S4R_NO_TAIL_JUMP();
}

/* 0x46A310 (see CVehicle.hpp): the walker result goes to virtual slot 54 (its ret 4 pops it); the flag is the second argument. */
void game::simulation::CVehicle::AdvanceWalkResult(uint32_t walkResult, uint32_t flag)
{
    uint8_t *self = (uint8_t *)this;
    ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(this, 54))(this, walkResult);

    /* the flag is read after the call: bit 0 of its low byte, with the bits 0x70 of the byte +0x64 */
    if ((self[0x64] & 0x70) != 0 && (flag & 1) != 0) {
        StepRecordRing();
        return;
    }

    /* the kind byte: 0x11 stays, any other kind becomes 6 */
    self[0x67] = (self[0x67] == 0x11) ? (uint8_t)0x11 : (uint8_t)6;
    const uint32_t job = *(const uint32_t *)((const uint8_t *)typeData + 0x18);
    if ((self[0x64] & 0xf) < 6) {
        /* the sum of the two bytes, not truncated */
        RegisterLogicUpdate((unsigned)self[0x6A] + (unsigned)self[0x65]);
    } else {
        RegisterLogicUpdate(1u);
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
    const uint8_t kind = ((const uint8_t *)this)[0x67];
    const uint32_t pos = *(const uint32_t *)((const uint8_t *)this + 0x18);
    game::movement::CWalking *w = walker;
    if (kind == 6) {
        const uint32_t result = ((uint32_t(CC_THISCALL *)(void *, uint32_t))VFUNC(w, 3))(w, pos);
        AdvanceWalkResult(result, 1u);
    } else if (kind == 0x11) {
        const uint32_t result = ((uint32_t(CC_THISCALL *)(void *, uint32_t, uint32_t))VFUNC(w, 4))(w, pos, 0u);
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
    uint8_t *self = (uint8_t *)this;
    const int a = *(const uint16_t *)(self + 0x78);
    const int b = *(const uint16_t *)(self + 0x7A);

    /* the sum times 0.01, stored as a float; a zero sum stores 1.0 */
    const float scale = static_cast<float>(a + b) * 0.01f;
    *(float *)(self + 0x84) = scale;
    if (scale == 0.0f) {
        *(float *)(self + 0x84) = 1.0f;
    }

    /* 100 - (b - a) / scale, truncated, then clamped to 0..100 */
    const double q = static_cast<double>(b - a) / static_cast<double>(*(float *)(self + 0x84));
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

#define VEHICLE_GLOBAL_WRITE_BOOL      0x00731EF4u /* the global bool written after the dword at +0x70 */

/* 0x469610 (see CVehicle.hpp) */
void game::simulation::CVehicle::Write(msvc6::OStream &stream)
{
    uint8_t *self = (uint8_t *)this;
    MovingEntity::Write(stream);
    game::simulation::WriteObjectIds(self + VEHICLE_OFF_LIST, stream);

    VehiclePutField(stream, 2u);
    for (int off = 0x64; off <= 0x6D; ++off)
        VehiclePutField(stream, (int)self[off]);
    VehiclePutField(stream, *(unsigned *)(self + 0x70));
    VehiclePutField(stream, GAME_VAR(uint8_t, VEHICLE_GLOBAL_WRITE_BOOL) != 0);
    for (int off = 0x74; off <= 0x77; ++off)
        VehiclePutField(stream, (int)self[off]);
    for (int off = 0x78; off <= 0x80; off += 2)
        VehiclePutField(stream, *(uint16_t *)(self + off));

    /* the float writes its own separators (' ' float ' ', msvc6::OStream::OutFloatBits) */
    stream.OutFloatBits(*(uint32_t *)(self + 0x84));
    VehiclePutField(stream, (int)self[0x45]);

    /* the CEntityTask list: the count (signed (end - begin) / 0x18, zero without a begin), then each element through its
       virtual slot 1; the end is read again on every step, as the original does */
    uint8_t *begin = *(uint8_t **)(self + VEHICLE_OFF_BUFFER);
    int diff = (int)((intptr_t)*(uint8_t **)(self + 0x90) - (intptr_t)begin);
    unsigned count = begin ? (unsigned)(diff / (int)sizeof(game::simulation::CEntityTask)) : 0u;
    VehiclePutField(stream, count);
    for (uint8_t *p = begin; p != *(uint8_t **)(self + 0x90); p += sizeof(game::simulation::CEntityTask)) {
        void **vtbl = *(void ***)p;
        ((void (CC_THISCALL *)(void *, msvc6::OStream *))vtbl[1])(p, &stream);
    }

    VehiclePutField(stream, *(uint16_t *)(self + 0x6E));
}

void CC_THISCALL S4R_CVehicle_DestroyBase(game::simulation::CVehicle *self)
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
void game::simulation::CVehicle::AddHealthStep(uint32_t foundId)
{
    (void)foundId;
    if (typeData == nullptr) {
        return;
    }
    const uint32_t divisor = *(const uint32_t *)((const uint8_t *)typeData + 0x30);
    const uint32_t current = ((unsigned(CC_THISCALL *)(void *))VFUNC(this, VEHICLE_GET_HEALTH_SLOT))(this);
    if (current < divisor) {
        this->health = static_cast<uint8_t>(this->health + *reinterpret_cast<const uint8_t *>(0x00731ED8));
    }
}

void CC_THISCALL S4R_CVehicle_AddHealthStep(game::simulation::CVehicle *self, unsigned foundId)
{
    self->AddHealthStep(foundId);
    S4R_NO_TAIL_JUMP();
}

/* 0x467C70 (thiscall, no arguments; ret 0): the scan of the cells around the vehicle for an object of kind 8 with word0C 0x1F.
   The packed position (+0x18, low word x, high word y, signed) is the centre. The 593 neighbours are the (dx, dy) pairs of the
   table at 0x5F8130: dx is the signed byte at 4k, dy the signed byte at 4k + 1 (the other two bytes of an entry are not read).
   A neighbour counts only when x + dx and y + dy are both below the map width (unsigned compares). Its cell word is the object id
   (zero is skipped); the id is taken when the object's kind byte (+0x0A) is 8, the test of the helper 0x402D90 (inlined here),
   and its word0C is 0x1F. Returns that id, or 0 when no neighbour matches. */
uint32_t game::simulation::CVehicle::FindNearbyMarkedObject()
{
    const uint32_t packed = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + 0x18);
    const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const uint32_t width = *reinterpret_cast<const uint32_t *>(0x006829A8);
    const int8_t *table = reinterpret_cast<const int8_t *>(0x005F8130);
    for (uint32_t k = 0; k < 593; ++k) {
        const int32_t dx = table[4 * k];
        const int32_t dy = table[4 * k + 1];
        const uint32_t nx = static_cast<uint32_t>(x + dx);
        const uint32_t ny = static_cast<uint32_t>(y + dy);
        if (nx >= width || ny >= width) {
            continue;
        }
        const uint16_t *grid = *reinterpret_cast<const uint16_t *const *>(0x00681E08);
        const uint32_t id = grid[width * ny + nx];
        if (id == 0) {
            continue;
        }
        const uint8_t *obj = reinterpret_cast<const uint8_t *>(game::simulation::CObjectList::Instance()[id]);
        if (obj == nullptr || obj[0x0A] != 8) {
            continue;
        }
        if (*reinterpret_cast<const uint16_t *>(obj + 0x0C) == 0x1F) {
            return id;
        }
    }
    return 0;
}

/* 0x46E6F0 (thiscall, no arguments; ret 0): the id of the first object of a neighbour scan of the vehicle's cell. The scan walks the 465 pairs of the offset table at 0x5F8130 (dx at 4k, dy at 4k + 1, signed bytes), reads the cell word of the grid 0x681E08 (width 0x6829A8) when both coordinates are below the width, calls the cdecl helper 0x402D90 on a non-zero cell word, and returns the first id whose object has word +0x0C equal to 0x17. Else 0. What the value 0x17 means is not established. */
uint32_t game::simulation::CVehicle::FindNearbyWord0C17()
{
    const uint32_t packed = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + 0x18);
    const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const uint32_t width = *reinterpret_cast<const uint32_t *>(0x006829A8);
    const int8_t *table = reinterpret_cast<const int8_t *>(0x005F8130);
    for (uint32_t k = 0; k < 465; ++k) {
        const int32_t dx = table[4 * k];
        const int32_t dy = table[4 * k + 1];
        const uint32_t nx = static_cast<uint32_t>(x + dx);
        const uint32_t ny = static_cast<uint32_t>(y + dy);
        if (nx >= width || ny >= width) {
            continue;
        }
        const uint16_t *grid = *reinterpret_cast<const uint16_t *const *>(0x00681E08);
        const uint32_t cell = grid[width * ny + nx];
        if (cell == 0) {
            continue;
        }
        const uint32_t id = ((uint32_t(CC_CDECL *)(uint32_t))0x00402D90)(cell);
        if (id == 0) {
            continue;
        }
        const uint8_t *obj = reinterpret_cast<const uint8_t *>(game::simulation::CObjectList::Instance()[id]);
        if (*reinterpret_cast<const uint16_t *>(obj + 0x0C) == 0x17) {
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
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    if ((self[0x20] & 0x0F) == 1) {
        return 0;
    }
    const uint32_t ownerRef = *reinterpret_cast<const uint32_t *>(*reinterpret_cast<uint8_t *const *>(self + 0x60) + 0x50);
    const uint32_t packed = *reinterpret_cast<const uint32_t *>(self + 0x18);
    const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const uint32_t width = *reinterpret_cast<const uint32_t *>(0x006829A8);
    const int8_t *table = reinterpret_cast<const int8_t *>(0x005F8130);
    for (uint32_t k = 0; k < 91; ++k) {
        const int32_t dx = table[4 * k];
        const int32_t dy = table[4 * k + 1];
        const uint32_t nx = static_cast<uint32_t>(x + dx);
        const uint32_t ny = static_cast<uint32_t>(y + dy);
        if (nx >= width || ny >= width) {
            continue;
        }
        const uint16_t *grid = *reinterpret_cast<const uint16_t *const *>(0x006829A4);
        const uint32_t cell = grid[width * ny + nx];
        if (cell == 0) {
            continue;
        }
        const uint32_t id = ((uint32_t(CC_CDECL *)(uint32_t))0x00402DB0)(cell);
        if (id == 0) {
            continue;
        }
        void *obj = game::simulation::CObjectList::Instance()[id];
        const uint32_t objRef = ((uint32_t(CC_THISCALL *)(void *))VFUNC(obj, 15))(obj);
        if (objRef != ownerRef) {
            continue;
        }
        if (static_cast<int32_t>(((int32_t(CC_THISCALL *)(void *))VFUNC(obj, 10))(obj)) > 0) {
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
