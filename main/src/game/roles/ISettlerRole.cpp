/* ISettlerRole.cpp - ISettlerRole (ISettlerRole.hpp): 0x4586C0, 0x458FE0, 0x444AA0, 0x459750 */
#include "s4.h"
#include "game/roles/ISettlerRole.hpp"
#include "game/ObjectBase.hpp"
#include "game/ObjectIds.hpp"
#include "game/MovingEntity.hpp"

#define ISETTLER_VTABLE 0x005C67A8   /* the vtable of ISettlerRole (RTTI), stored at +0x00 by the constructor */

namespace game {
namespace roles {

/* 0x4586C0 (thiscall, no arguments; ret 0). The fields are set in the original's order; the bytes +0x0A and +0x0C
   are the array members pad0A and padC. The float walk values are zeroed as the original's dwords (0.0f is 0). */
void ISettlerRole::Construct()
{
    vtable = (void *)ISETTLER_VTABLE;
    state = 0;
    byte5 = 0;
    byte6 = 1;
    byte7 = 1;
    word8 = 0;
    pad0A[0] = 1;
    byteB = 0;
    padC[0] = 0;
    padC[1] = 0;
    short0E = 0;
    short10 = 0;
    word12 = 0;
    word14 = 0;
    pos = 0;
    prevPos = 0;
    word20 = 0;
    word22 = 0;
    walkX = 0.0f;
    walkY = 0.0f;
}

/* the original helper of the object's sub-object (its ecx is the object's +0x58 pointer; ret 4), called with the
   record's byte +9 when the object is of kind 8 (the original's call 0x42A3C0) */
#define ORIG_42A3C0(self, v) ((void (CC_THISCALL *)(void *, int))0x0042A3C0)(self, v)

/* the settler's fields by offset: ObjectBase is 0x24 bytes, the rest belongs to the settler's object (not in the
   struct yet): +0x24 and +0x26 are the task's step and word, +0x44 the priority, +0x45 the task flag (their names
   follow the use in the cursor copy; CFleeRole also writes +0x46). */
#define SETTLER_TASK_STEP        0x24
#define SETTLER_TASK_WORD        0x26
#define SETTLER_TASK_PRIORITY    0x44
#define SETTLER_TASK_FLAG        0x45

/* settler flag bits used by the cursor copy: 0x800 is set for the record kinds listed in CursorKindFlagged (its meaning is
   not known), 0x100 when the record's byte +0x14 is non-zero (its meaning is not known either) */
#define SETTLER_FLAG_0800        0x800
#define SETTLER_FLAG_0100        0x100

/* the cursor record's kinds (byte +4) that set the 0x800 flag of the settler */
static bool CursorKindFlagged(uint8_t kind)
{
    switch (kind) {
    case 0x00: case 0x01: case 0x1D: case 0x02: case 0x05: case 0x04: case 0x1E:
        return true;
    default:
        return false;
    }
}

/* the cursor record's fields (offsets of the record, the queue entry of the settler's queue node + 8) */
static uint16_t CursorWord(const uint8_t *record, int offset)
{
    return *reinterpret_cast<const uint16_t *>(record + offset);
}

/* 0x459020 (thiscall, two arguments: the settler, the cursor record; ret 8): the base pre-step of the logic. Copies the
   record into the role (state +4, byte +5 = 0x48, byte +6 and +7 from the record's +7 and +8, the target of the walk) and
   into the settler (the 0x800 and 0x100 flags, the priority +0x44, the task step +0x24 and word +0x26). The record's
   object (its byte +9, a kind id) is passed to the original helper when that object is of kind 8. */
void ISettlerRole::SetCursor(game::simulation::ObjectBase *settler, const uint8_t *record)
{
    uint8_t *s = reinterpret_cast<uint8_t *>(settler);

    /* the 0x800 flag of the settler, by the record's kind */
    if (CursorKindFlagged(record[4]))
        settler->field14 |= SETTLER_FLAG_0800;
    else
        settler->field14 &= ~SETTLER_FLAG_0800;
    s[SETTLER_TASK_FLAG] = 0;
    short0E = (int16_t)CursorWord(record, 0x0A);
    short10 = (int16_t)CursorWord(record, 0x0C);

    /* the priority, when the record's +6 is not negative (signed compare, as the original's jl) */
    if ((int8_t)record[6] >= 0)
        s[SETTLER_TASK_PRIORITY] = record[6];

    /* the 0x100 flag of the settler, by the record's byte +0x14 */
    if (record[0x14] != 0)
        settler->field14 |= SETTLER_FLAG_0100;
    else
        settler->field14 &= ~SETTLER_FLAG_0100;

    /* the object of the role's target (word +0x20): when the record has an object of its own and the object is of kind 8 */
    uint8_t kindObj = record[9];
    if (kindObj != 0 && word20 != 0) {
        uint8_t *obj = reinterpret_cast<uint8_t *>(g_objects[word20]);
        if (obj != nullptr && obj[0x0A] == 8)
            ORIG_42A3C0(*reinterpret_cast<void **>(obj + 0x58), kindObj);
    }

    byte5 = 0x48;
    state = (int8_t)record[4];
    byte6 = (int8_t)record[7];
    byte7 = (int8_t)record[8];
    if (CursorWord(record, 0x10) != 0)
        word22 = CursorWord(record, 0x10);
    if (record[5] != 0)
        byteB = record[5];
    s[SETTLER_TASK_STEP] = 0;
    *reinterpret_cast<uint16_t *>(s + SETTLER_TASK_WORD) = CursorWord(record, 0x0E);
    pad0A[0] = (char)record[0x15];
    /* the step is the role's byte +7 minus one when the record's byte +0x15 is zero, else 0 */
    s[SETTLER_TASK_STEP] = (record[0x15] == 0) ? (uint8_t)(byte7 - 1) : 0;
}

/* 0x459000 (thiscall, four arguments: the settler, x, y, the flag (unused); ret 0x10). The position is (y << 16) + x. */
void ISettlerRole::SetTargetPos(game::simulation::ObjectBase *settler, int x, int y)
{
    SetTarget(settler, (int)(((uint32_t)y << 16) + (uint32_t)x));
}

/* the settler's walk (0x479FD0): the settler is a MovingEntity, its walker is at +0x54 */
void ISettlerRole::WalkSettler(game::simulation::ObjectBase *settler, int pos, int flags)
{
    static_cast<game::simulation::MovingEntity *>(settler)->WalkTo(pos, flags);
}

/* 0x458FE0 (thiscall, two arguments: the settler, the value; ret 0xC) */
void ISettlerRole::SetTarget(game::simulation::ObjectBase *settler, int value)
{
    prevPos = settler->pos;
    pos = value;
}

/* 0x444AA0 (thiscall, one argument; ret 4) */
void ISettlerRole::SetWord22(uint16_t value)
{
    word22 = value;
}

/* 0x459750 (thiscall, one argument: the settler; ret 4). The release goes through the virtual slot 16 of the role
   (0x450460 for the hunter), so the derived class's release runs. */
bool ISettlerRole::CheckGoal(game::simulation::ObjectBase *settler)
{
    if (word20 != 0)
        return true;
    ReleaseVirtual(settler, -1);
    return false;
}

/* 0x452F40 (thiscall, the settler; ret 4). The settler's queue node (+0x5C) holds the cursor record at node + 8; the check
   needs its byte +4 (node + 0x0C) to be 7. The record is copied (SetCursor); the settler's byte +0x24 is kept when the
   word +0x26 did not change during the copy, it is 1 when it did (the original's order). The settler walks to the role's
   target (+0x18), its byte +0x46 becomes 5 and the role's state 6. Then, when the word +0x38 is not 0 and the difference
   +0x3C - +0x38 is 24 or more (the original divides it by 24; the test is "non-zero"), the role's byte +5 becomes 0x88 and
   the object gets the task 1 (SetTaskByManager); otherwise the role's base step (virtual slot 4) runs. Returns true. */
bool ISettlerRole::WalkCheck(game::simulation::ObjectBase *settler)
{
    uint8_t *s = reinterpret_cast<uint8_t *>(settler);
    const uint8_t *record = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(*(uint32_t *)(s + 0x5C)) + 8);
    if (record[4] != 7)
        return false;

    uint32_t oldWord26 = *(uint16_t *)(s + 0x26);
    uint32_t oldByte24 = s[0x24];
    SetCursor(settler, record);
    if (oldWord26 == *(uint16_t *)(s + 0x26) && oldByte24 >= 1 && oldByte24 < (uint8_t)byte7)
        s[0x24] = (uint8_t)oldByte24;
    else
        s[0x24] = 1;

    WalkSettler(settler, pos, 0);
    s[0x46] = 5;
    state = 6;

    uint32_t start = *(uint32_t *)(s + 0x38);
    if (start != 0) {
        int span = (int)(*(uint32_t *)(s + 0x3C) - start);
        if (span / 24 != 0) {    /* the original's divisor is 24 (imul 0x2AAAAAAB, sar 2), checked against the compiler's /24 */
            byte5 = (int8_t)0x88;
            settler->SetTaskByManager(1);
            return true;
        }
    }
    BaseStep(settler);
    return true;
}

}
}

CC_THISCALL void S4R_ISettlerRole_Construct(game::roles::ISettlerRole *self)
{
    self->Construct();
}

CC_THISCALL void S4R_ISettlerRole_SetTargetPos(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler, int x, int y, int unused)
{
    (void)unused; /* the original pushes a flag and never reads it */
    self->SetTargetPos(settler, x, y);
}

CC_THISCALL void S4R_ISettlerRole_SetCursor(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler, const uint8_t *record)
{
    self->SetCursor(settler, record);
}

CC_THISCALL void S4R_ISettlerRole_SetTarget(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler, int value, int unused)
{
    (void)unused; /* the third argument is pushed by the callers but the original never reads it */
    self->SetTarget(settler, value);
}

CC_THISCALL void S4R_ISettlerRole_SetWord22(game::roles::ISettlerRole *self, int value)
{
    self->SetWord22((uint16_t)value);
}

CC_THISCALL uint8_t S4R_ISettlerRole_CheckGoal(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler)
{
    return self->CheckGoal(settler) ? 1 : 0;
}

CC_THISCALL uint8_t S4R_ISettlerRole_WalkCheck(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler)
{
    return self->WalkCheck(settler) ? 1 : 0;
}
