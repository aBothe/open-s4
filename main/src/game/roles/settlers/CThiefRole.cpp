/**
 * @file CThiefRole.cpp
 * @brief CThiefRole (RTTI, vtable 0x5C98C0, role id 0x13 = THIEF), derived from ISelectableSettlerRole
 * @details
 *   `src/game/roles/settlers/CThiefRole.cpp` (with `CThiefRole.hpp`)
 *   Construct (0x45D7F0: ISelectableSettlerRole::Construct, the byte +0x30 (undefined in the original, stored as 0; BUGS.md row 138), the list sentinel at +0x34, dword +0x38 and +0x3C = 0, byte +0x40 = 0; hooked). Also hooked: ResetQueue (0x45DB70, slot 3), RandomWalk (0x45DC90, slot 6), LogicUpdate (0x45DCC0, slot 7; the states 6, 21, 22), AdjustWalkValue (0x45DE00, slot 8; the states 21, 22), CellOfOwnerTeam (0x45E660, stdcall helper of the handler; the cell's record against the owner's team), RoleId (0x45D860), Slot0Value (0x45D870), ScalarDelete (0x45D880), Assign (0x45DBD0), CreateTask (0x45DC10), Release (0x45DC40), LogicStep (0x45DE70), QueueStep (0x45E160). HandleEvent (0x45E190, slot 14: the jump table on the event type 7, 9, 17, 24, 25; the others logged; the goal sends through GoalTable::Send and SendOwnGoal). Load (0x45D900, the loader constructor: the base load 0x452CC0, the byte +0x30 from the stream argument's stack slot (BUGS.md row 140), the list sentinel and one node per entry read through the persistence registry 0x4088D0 and the RTTI cast 0x5B03B0 (cdecl, five arguments), the version (1 only; else the settler exception 0x5B0280 through ThrowSettlerLoadError), the carry +0x40 and the byte +0x0C as 16-bit values). Not reproduced: the EH frame of 0x45D900 (its handler only restores the chain). Original: slot 1 (the dump 0x45DA60); the helpers 0x452FF0, 0x458C10, 0x41A8C0, 0x470C70 (the helper 0x452E80 is rebuilt, see CEventHelper.cpp), 0x526010, 0x41B6F0, the trace 0x4F69B0 and the manager/AI vtable calls are called as original. Also hooked: RemoveId (0x4AF230, the thief's TailCall calls it, see game/CSelection.cpp). Checked: checkrets 2144 hooks, 0 mismatches; seed trace dark-test (`1-dark-test.map`) 6/6 IDENTICAL with the thief hooks skipped and on (the dark-test may not reach the handler, so HandleEvent and CellOfOwnerTeam are not confirmed in a game run).
 */

/* CThiefRole.cpp - CThiefRole (CThiefRole.hpp): 0x45D7F0 (Construct), 0x45E160 (QueueStep, slot 9), 0x45DE70 (LogicStep, slot 10),
   0x45DC40 (Release, slot 16), 0x45DBD0 (Assign, slot 11), 0x45DC10 (CreateTask, slot 5), 0x45D880 (ScalarDelete, slot 2),
   0x45D870 (Slot0Value, slot 0), 0x45D860 (RoleId, slot 18) */
#include "s4.h"
#include "game/CPileManager.hpp"
#include "game/EntityConstants.hpp"
#include "game/CPileManager.hpp"
#include "game/roles/settlers/CThiefRole.hpp"
#include "game/CPersistenceRegistry.hpp"
#include "game/animals/CAnimal.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/CSelection.hpp"
#include "game/roles/CEventHelper.hpp"
#include "game/roles/CCallReport.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/CPileManager.hpp"
#include "game/roles/settlers/SettlerConstants.hpp"
#include "game/CPileManager.hpp"
#include "game/ObjectIds.hpp"
#include "game/CPileManager.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/CPileManager.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/CPileManager.hpp"
#include "game/ObjectBase.hpp"
#include "game/CPileManager.hpp"
#include "game/movement/CWalking.hpp"
#include "game/CPileManager.hpp"

/* states of the thief's logic step (the role's byte +4); the numbers are the case labels of the original */
#define THIEF_STATE_START     7      /* walk: the position moves by the role's offset; the flag 0x20 path runs the walk to the target */
#define THIEF_STATE_WALK      0x0A   /* walk on with the direction of the carry */
#define THIEF_STATE_HALT      0x0E   /* back to the previous position, the base step */
#define THIEF_STATE_IDLE      0x11   /* idle: the carry is cleared */
#define THIEF_STATE_GIVE      0x15   /* the carry is handed over (the half of byte +6) */
#define THIEF_STATE_TARGET    0x16   /* the goal: the object of the role's word +0x14 (the distance and the release) */
#define THIEF_STATE_OBJECT    0x18   /* the object of the role (word at +0x20) */

#define THIEF_WORD26_WAIT     0x12D  /* the settler's word +0x26 values of the wait (0x12D becomes 0x12E when the carry is set) */
#define THIEF_WORD26_CARRY    0x12E

/* original functions still called (their calling convention and stack cleanup as in the disassembly) */
#define ORIG_45E4F0      ((uint8_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x0045E4F0)       /* ret 4: the carry check */
#define ORIG_51BBE0(dx, dy) ((uint8_t (*)(int, int))0x0051BBE0)(dx, dy)                                     /* cdecl: the direction of (dx, dy) */
#define ORIG_5257F0(zero, kind) ((void *(*)(int, int))0x005257F0)(zero, kind)                                /* cdecl: the task object of (0, kind) */
#define ORIG_526010(s)   S4R_CWalking_Reregister(reinterpret_cast<game::movement::CWalking *>(s))           /* cdecl, one argument */
#define ORIG_45D8A0(p)   ((void (CC_THISCALL *)(void *))0x0045D8A0)(p)                                        /* ret 0: the list destructor */
#define ORIG_4F69B0      S4R_Trace                                                                           /* the trace printf (0x4F69B0) */
#define ORIG_452FF0(s)   ((uint32_t (CC_STDCALL *)(void *))0x00452FF0)(s)                                    /* stdcall, one argument: the random interval of the settler (not identified) */
#define ORIG_458C10(s)   ((void (CC_THISCALL *)(void *, void *))0x00458C10)(this, s)                         /* thiscall, one argument: the settler-role base step (not identified) */
#define ORIG_41A8C0(obj, a) ((void (CC_THISCALL *)(void *, int))0x0041A8C0)(obj, a)                         /* thiscall (ecx = obj), one argument, ret 4: the object's release of the carry (not identified) */
#define ORIG_470C70(s, v) ((void (CC_THISCALL *)(void *, int))0x00470C70)(s, v)                              /* thiscall (ecx = settler), one argument, ret 4: the settler's value (not identified) */

#define TEXT_TAKEJOB_UNKNOWN ((const char *)0x0062C068)   /* "ThiefRole - TakeJob unknown task" */
#define TEXT_LOGICUPDATE_WRONG ((const char *)0x0062C040) /* "Thief role wrong task in LogicUpdate" */

#define THIEF_STATE_MOVING    6      /* the walk back: set by the start and walk states of the logic step */

namespace game {
namespace roles {
namespace settlers {

namespace {

/* the byte or word at an offset of a settler (its fields past ObjectBase's size, ObjectBase is 0x24 bytes) */
template <typename T>
T &At(void *p, int offset)
{
    return *reinterpret_cast<T *>(static_cast<char *>(p) + offset);
}

/* the byte +6 of the role halved as the original does it: the cdq of the original sign-extends eax, so the value is
   (b6 - sign(b6)) >> 1 (the byte +7 minus 1 that the original stores in dl is not subtracted) */
int HalfOfByte6Thief(int b6)
{
    int sign = b6 < 0 ? -1 : 0;
    return (b6 - sign) >> 1;
}

}

/* 0x45D7F0 (thiscall, no arguments; ret 0; returns this) */
CThiefRole *CThiefRole::Construct()
{
    ISelectableSettlerRole::Construct();
    char *s = reinterpret_cast<char *>(this);
    /* the original copies the byte [esp+0x0B] of its own frame into +0x30; no instruction writes that slot, so the value is
       undefined (BUGS.md row 138). The rebuild stores 0. */
    kind30 = 0;
    void *sentinel = InitListSentinel(game_new(0x20));
    list34 = sentinel;
    count38 = 0;
    *(void **)s = (void *)0x005C98C0;
    count3C = 0;
    carry40 = 0;
    return this;
}

/* 0x45D900 (thiscall, one argument: the stream; ret 4; returns this): the loader constructor. Steps, as the original:
   1. ISelectableSettlerRole::Load (0x452CC0). Then the byte +0x30 is copied from the stream argument's stack slot, which
      no instruction of the original writes: its value is the low byte of the stream pointer (BUGS.md row 140; the
      rebuild reads the low byte of the stream's address, the same value).
   2. The list: a sentinel node of 0x20 bytes with self pointers at +0x34, the count +0x38 = 0, the vtable 0x5C98C0.
   3. The version (unsigned) must be 1, else the settler exception (ThrowSettlerLoadError).
   4. The carry +0x40 is a 16-bit value (its low byte).
   5. The count (unsigned). For each entry: the persistence registry reads an object (S4R_PersistenceRegistry_ReadObject),
      the object is cast to CEntityTask (__RTDynamicCast), and a node is inserted after the sentinel with its EntityTask
      copy at +8; the count +0x38 goes up by one per entry.
   6. The byte +0x0C (byteC) is a 16-bit value (its low byte). */
CThiefRole &CThiefRole::Load(msvc6::IStream &stream)
{
    ISelectableSettlerRole::Load(stream);
    kind30 = (uint8_t)(uintptr_t)&stream; /* bug of the original kept: an unwritten stack byte (BUGS.md row 140) */

    /* the list: a sentinel node that points to itself */
    void *sentinel = InitListSentinel(game_new(0x20));
    list34 = sentinel;
    count38 = 0;
    *reinterpret_cast<void **>(this) = (void *)0x005C98C0;

    unsigned version = 0;
    stream >> &version;
    if (version != 1)
        game::roles::ThrowSettlerLoadError();

    carry40 = game::roles::ReadByteField(stream);

    unsigned count = 0;
    stream >> &count;
    for (unsigned i = 0; i < count; ++i) {
        void *entity = game::roles::ReadEntityObject(stream);
        game::roles::PushBackEntity(list34, entity); /* at the end of the list (before the sentinel head) */
        ++count38;
    }

    byteC = game::roles::ReadByteField(stream);
    return *this;
}

/* 0x45DB70 (thiscall, one argument: the settler; ret 4): the queue reset, the same routine as the gardener's
   CGardenerRole::ResetQueue (0x44BA10) with this role's list. The cursor +0x5C of the settler is moved on by the role's
   byte +0x0C (byteC) entries (the original's do-while: it runs once per count, not for a count of 0). */
void CThiefRole::ResetQueue(game::simulation::ObjectBase *settler)
{
    ORIG_526010(settler);

    if (count38 != 0) {
        At<uint16_t>(settler, 0x48) = 0xFFFF;   /* the settler's mark word (not named further) */
        At<void *>(settler, 0x58) = &kind30;    /* the settler's queue ref: this role's list fields */
    }

    if (At<void *>(settler, 0x58) != nullptr) {
        uint32_t *ref = reinterpret_cast<uint32_t *>(At<void *>(settler, 0x58));
        At<uint32_t>(settler, 0x5C) = *reinterpret_cast<uint32_t *>(ref[1]);
    } else {
        At<uint32_t>(settler, 0x5C) = 0;
    }

    if (At<uint8_t>(this, 0x0C) != 0) {
        do {
            At<uint32_t>(settler, 0x5C) = *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(At<uint32_t>(settler, 0x5C)));
        } while (--At<uint8_t>(this, 0x0C) != 0);
    }

    count3C = 0;
    At<uint8_t>(this, 0x0B) = carry40;   /* the role's byteB takes the carry flag */
}

/* 0x45DC90 (thiscall, one argument: the settler; ret 4): the random walk of the stock. When the game tick (the first
   dword of g_pGameType, 0xA326C0) has reached count3C (unsigned compare), count3C = tick + 0x452FF0(settler); then the
   settler-role base step 0x458C10 runs. */
void CThiefRole::RandomWalk(game::simulation::ObjectBase *settler)
{
    uint32_t tick = static_cast<uint32_t>(*GAME_VAR(int *, 0x00A326C0));
    if (tick >= static_cast<uint32_t>(count3C))
        count3C = static_cast<int>(ORIG_452FF0(settler) + tick);
    ORIG_458C10(settler);
}

/* 0x45D870 (thiscall, no arguments; ret 0) */
uint32_t CThiefRole::Slot0Value() const
{
    return GAME_VAR(uint32_t, 0x0062C03C);
}

/* 0x45D880 (thiscall, one argument: the flags; ret 4) */
CThiefRole *CThiefRole::ScalarDelete(unsigned flags)
{
    ORIG_45D8A0(this);
    if (flags & 1)
        CALL_OPERATOR_DELETE(this);
    return this;
}

/* 0x45DC10 (thiscall, one argument: the settler; ret 4) */
void *CThiefRole::CreateTask(game::simulation::ObjectBase *settler)
{
    int kind = settler->byte20 >> 4;
    void *task = ORIG_5257F0(0, kind);
    ((void (CC_THISCALL *)(void *, int, int))VFUNC(task, 2))(task, -1, 0);
    return task;
}

/* 0x45DBD0 (thiscall, one argument: the event; ret 4) */
void CThiefRole::Assign(game::roles::RoleEvent *ev)
{
    word12 = (uint16_t)ev->subType;
    ev->flags |= 0x32000;
    ORIG_526010(ev);
    count3C = 0;
    carry40 = 0;
    byteB = 0;
    /* the event's value at +0x18 (beyond the fields of RoleEvent; read as a dword) goes to the role's previous position */
    prevPos = At<int>(ev, 0x18);
}

/* 0x45E160 (thiscall, one argument: the settler; ret 4): the cursor moves on; at the end of the queue the state is 0x11 */
void CThiefRole::QueueStep(game::simulation::ObjectBase *settler)
{
    uint32_t next = *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(At<uint32_t>(settler, 0x5C)));
    At<uint32_t>(settler, 0x5C) = next;
    uint32_t endNode = reinterpret_cast<const uint32_t *>(At<void *>(settler, 0x58))[1];
    if (next == endNode) {
        state = THIEF_STATE_IDLE;
        return;
    }
    LogicStep(settler);
}

/* 0x45DE70 (thiscall, one argument: the settler; ret 4) */
void CThiefRole::LogicStep(game::simulation::ObjectBase *settler)
{
    if (WalkCheck(settler))
        return;

    uint16_t oldWord26 = At<uint16_t>(settler, 0x26);
    uint8_t oldByte24 = At<uint8_t>(settler, 0x24);
    game::roles::ISettlerRole::SetCursor(settler, reinterpret_cast<const uint8_t *>(At<int>(settler, 0x5C) + 8));
    if (At<uint16_t>(settler, 0x26) == THIEF_WORD26_WAIT && carry40 != 0)
        At<uint16_t>(settler, 0x26) = THIEF_WORD26_CARRY;

    switch (state) {
    case THIEF_STATE_START: {
        /* 0x45E054: the walk of the offset; the settler's byte +0x24 keeps its old value unless the word is unchanged
           and the old value reaches the role's byte +7 */
        if (oldWord26 == At<uint16_t>(settler, 0x26) && oldByte24 >= (uint8_t)byte7)
            At<uint8_t>(settler, 0x24) = 1;
        else
            At<uint8_t>(settler, 0x24) = oldByte24;
        int newPos = (int)((unsigned)pos & 0xFFFF) + (int)(((unsigned)((pos >> 16) + short10) << 16) + (unsigned)(int)short0E);
        pos = newPos;
        game::roles::ISettlerRole::WalkSettler(settler, newPos, 0);
        state = 6;
        At<uint8_t>(settler, 0x46) = 5;
        byte5 = (int8_t)0x88;
        settler->SetTaskByManager(1);
        return;
    }

    case THIEF_STATE_WALK: {
        /* 0x45DF7D: a settler with the flag 0x20 walks to the target like the priest's state 7; otherwise the
           carry walk runs while 0x45E4F0 allows it, else the state goes to 0x11 */
        if ((settler->field14 & 0x20) != 0) {
            At<uint8_t>(settler, 0x24) = 1;
            if (short0E > 0 || short10 > 0)
                game::roles::ISettlerRole::SetTargetPos(settler, short0E, short10);
            game::roles::ISettlerRole::WalkSettler(settler, pos, 0);
            state = 6;
            At<uint8_t>(settler, 0x46) = 5;
            BaseStep(settler);
            return;
        }
        if (ORIG_45E4F0(this, settler)) {
            if (oldWord26 != At<uint16_t>(settler, 0x26) || At<uint8_t>(settler, 0x24) >= (uint8_t)byte7)
                At<uint8_t>(settler, 0x24) = 1;
            int newPos = (int)((unsigned)pos & 0xFFFF) + (int)(((unsigned)((pos >> 16) + short10) << 16) + (unsigned)(int)short0E);
            pos = newPos;
            game::roles::ISettlerRole::WalkSettler(settler, newPos, 0x1000);
            state = 6;
            At<uint8_t>(settler, 0x46) = 5;
            byte5 = (int8_t)0x88;
            settler->SetTaskByManager(1);
            return;
        }
        state = THIEF_STATE_IDLE;
        settler->SetTaskByManager(1);
        return;
    }

    case THIEF_STATE_HALT: {
        /* 0x45E0B7: back to the previous position, the base step */
        At<uint8_t>(settler, 0x24) = 1;
        game::roles::ISettlerRole::WalkSettler(settler, prevPos, 0);
        state = 6;
        At<uint8_t>(settler, 0x46) = 5;
        BaseStep(settler);
        return;
    }

    case THIEF_STATE_IDLE: {
        /* 0x45DED6 */
        At<uint8_t>(settler, 0x46) = 0;
        settler->SetTaskByManager(1);
        return;
    }

    case THIEF_STATE_GIVE: {
        /* 0x45DEEA: the settler's byte +0x24 takes byte +7 minus 1 (dl); the value is the half of byte +6 */
        At<uint8_t>(settler, 0x46) = 0xA;
        At<uint8_t>(settler, 0x24) = (uint8_t)(byte7 - 1);
        settler->SetTaskByManager(HalfOfByte6Thief((int8_t)byte6));
        return;
    }

    case THIEF_STATE_TARGET: {
        /* 0x45DF0E: without a target word the release runs (slot 16 with -1); otherwise the distance to the object of
           the word +0x14 goes to the settler's byte +0x44 and the half of byte +6 minus 1 is the walk value */
        if (word14 == 0) {
            ReleaseVirtual(settler, -1);
            return;
        }
        game::simulation::ObjectBase *obj = g_objects[word14];
        int dx = (int)((unsigned)obj->pos & 0xFFFF) - (int)((unsigned)settler->pos & 0xFFFF);
        int dy = (obj->pos >> 16) - (settler->pos >> 16);
        At<uint8_t>(settler, 0x44) = ORIG_51BBE0(dx, dy);
        At<uint8_t>(settler, 0x46) = 0xA;
        settler->SetTaskByManager(HalfOfByte6Thief((int8_t)byte6) - 1);
        return;
    }

    case THIEF_STATE_OBJECT: {
        /* 0x45E0DF: the object of the role (word at +0x20) is told the settler's id (slot 32); no target change */
        uint16_t objId = word20;
        if (objId == 0)
            return;
        game::simulation::ObjectBase *target = g_objects[objId];
        ((void (CC_THISCALL *)(void *, int))VFUNC(target, OBJECT_VT_STATE))(target, (int)settler->id);
        return;
    }

    default:
        ORIG_4F69B0(TEXT_TAKEJOB_UNKNOWN);
        return;
    }
}

/* 0x45DCC0 (thiscall, one argument: the settler; ret 4): the logic update of the states 6 (the walk back), 21 (the carry is
   handed over) and 22 (the goal); every other state logs the message and copies the carry to byte +0x0B. The byte +6 step
   of 21 and 22: byte +6 minus the half of byte +7 is stored, and the result (signed) below the half takes the slot 9 step. */
void CThiefRole::LogicUpdate(game::simulation::ObjectBase *settler)
{
    /* byte +6 - (byte +7 >> 1) is stored in byte +6; returns whether the stored value (signed) is below the half */
    auto stepByte6 = [this](int &half) {
        half = static_cast<uint8_t>(byte7) >> 1;
        uint8_t stored = static_cast<uint8_t>(byte6 - half);
        byte6 = static_cast<int8_t>(stored);
        return static_cast<int>(static_cast<int8_t>(stored)) < half;
    };

    switch (state) {
    case THIEF_STATE_MOVING:   /* 0x45DDDD */
        At<uint8_t>(settler, 0x45) = 0;
        BaseStep(settler);
        byteB = carry40;
        return;

    case THIEF_STATE_GIVE: {   /* 0x45DD89 */
        int half = 0;
        if (stepByte6(half)) {
            ReleaseStep(settler);
            byteB = carry40;
            return;
        }
        /* the carry is deposited at the settler's position (the same call as the release), the settler's value is half - 1 */
        int x = (int)((unsigned)settler->pos & 0xFFFF);
        int y = settler->pos >> 16;
        game::simulation::CPileManager::Instance()->DepositNear(x, y, (int)carry40, 1);
        ORIG_470C70(settler, half - 1);
        carry40 = 0;
        byteB = carry40;
        return;
    }

    case THIEF_STATE_TARGET: { /* 0x45DCF7 */
        int half = 0;
        if (stepByte6(half)) {
            ReleaseStep(settler);
            byteB = carry40;
            return;
        }
        if (word14 == 0) {
            ReleaseVirtual(settler, -1);
            return;
        }
        game::simulation::ObjectBase *obj = g_objects[word14];
        carry40 = ((uint8_t (CC_THISCALL *)(void *))VFUNC(obj, 15))(obj);   /* slot 15 (0x3C) of the object */
        ORIG_41A8C0(g_objects[word14], (int)At<uint16_t>(settler, 0x08));
        ORIG_470C70(settler, half);
        byteB = carry40;
        return;
    }

    default:
        ORIG_4F69B0(TEXT_LOGICUPDATE_WRONG);
        byteB = carry40;
        return;
    }
}

/* 0x45DE00 (slot 8, thiscall, one argument: the settler; ret 4): the settler's walk value (byte +0x24) for the states 22 and
   21. State 22: the value plus the role's word +8 is kept while it is below byte +7; otherwise the value is byte +7 - 1
   (0 when byte +7 is 0). State 21: the value becomes 0 when it does not exceed the role's word +8, else value - word +8
   (low byte). Other states change nothing. */
void CThiefRole::AdjustWalkValue(game::simulation::ObjectBase *settler)
{
    if (state == THIEF_STATE_TARGET) {
        uint32_t limit = static_cast<uint8_t>(byte7);
        uint32_t sum = static_cast<uint32_t>(word8) + At<uint8_t>(settler, 0x24);
        if (static_cast<int>(sum) < static_cast<int>(limit)) {
            At<uint8_t>(settler, 0x24) = static_cast<uint8_t>(sum);
            return;
        }
        At<uint8_t>(settler, 0x24) = limit == 0 ? 0 : static_cast<uint8_t>(limit - 1);
        return;
    }
    if (state == THIEF_STATE_GIVE) {
        int value = At<uint8_t>(settler, 0x24);
        if (value <= static_cast<int>(word8))
            At<uint8_t>(settler, 0x24) = 0;
        else
            At<uint8_t>(settler, 0x24) = static_cast<uint8_t>(value - static_cast<uint8_t>(word8));
    }
}

/* 0x45E660 (stdcall, two arguments: the settler, the packed position; ret 8). The cell index is y * width + x (the width at
   0x6829A8, y = the high word as signed); the cell's word from 0x681DFC gives the record (20 bytes at 0x9040F8). The
   record's low nibble is compared with the team table entry (0x8076DC) of the settler's owner (byte +0x20 >> 4). */
bool CThiefRole::CellOfOwnerTeam(game::simulation::ObjectBase *settler, uint32_t pos)
{
    int width = GAME_VAR(int, 0x006829A8);
    int x = static_cast<int>(pos & 0xFFFF);
    int y = static_cast<int32_t>(pos) >> 16;
    int cell = y * width + x;
    uint16_t record = GAME_VAR(uint16_t *, 0x00681DFC)[cell];
    uint32_t flags = *reinterpret_cast<uint32_t *>(0x009040F8 + record * 20);
    uint32_t owner = static_cast<uint8_t>(settler->byte20) >> 4;
    int team = GAME_VAR(const int *, 0x008076DC)[owner];
    return static_cast<int>(flags & 0xF) == team;
}

/* 0x45DC40 (thiscall, two arguments: the settler, the value; ret 8). The base release always gets -1 (the original's
   `push -1`), the value argument is not read. */
bool CThiefRole::Release(game::simulation::ObjectBase *settler, int value)
{
    (void)value;
    if (carry40 != 0) {
        int x = (int)((unsigned)settler->pos & 0xFFFF);
        int y = settler->pos >> 16;
        game::simulation::CPileManager::Instance()->DepositNear(x, y, (int)carry40, 1);
        carry40 = 0;
    }
    ReleaseBase(settler, -1);
    return false;
}

}
}
}

CC_THISCALL game::roles::settlers::CThiefRole *S4R_CThiefRole_Construct(game::roles::settlers::CThiefRole *self)
{
    return self->Construct();
}

/* hook entry: 0x45D900 (thiscall, one argument: the stream; ret 4); returns the role */
void *CC_THISCALL S4R_CThiefRole_Load(game::roles::settlers::CThiefRole *self, void *stream)
{
    self->Load(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

CC_THISCALL void S4R_CThiefRole_ResetQueue(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler)
{
    self->ResetQueue(settler);
}

CC_THISCALL void S4R_CThiefRole_RandomWalk(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler)
{
    self->RandomWalk(settler);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}

CC_THISCALL void S4R_CThiefRole_LogicUpdate(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicUpdate(settler);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}

CC_THISCALL void S4R_CThiefRole_AdjustWalkValue(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler)
{
    self->AdjustWalkValue(settler);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}

CC_STDCALL bool S4R_CThiefRole_CellOfOwnerTeam(game::simulation::ObjectBase *settler, uint32_t pos)
{
    bool result = game::roles::settlers::CThiefRole::CellOfOwnerTeam(settler, pos);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
    return result;
}

CC_THISCALL int S4R_CThiefRole_RoleId(game::roles::settlers::CThiefRole *self)
{
    return self->RoleId();
}

CC_THISCALL uint32_t S4R_CThiefRole_Slot0Value(game::roles::settlers::CThiefRole *self)
{
    return self->Slot0Value();
}

CC_THISCALL game::roles::settlers::CThiefRole *S4R_CThiefRole_ScalarDelete(game::roles::settlers::CThiefRole *self, unsigned flags)
{
    return self->ScalarDelete(flags);
}

CC_THISCALL void *S4R_CThiefRole_CreateTask(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler)
{
    return self->CreateTask(settler);
}

CC_THISCALL void S4R_CThiefRole_Assign(game::roles::settlers::CThiefRole *self, game::roles::RoleEvent *ev)
{
    self->Assign(ev);
}

CC_THISCALL void S4R_CThiefRole_QueueStep(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
}

CC_THISCALL void S4R_CThiefRole_LogicStep(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicStep(settler);
}

CC_THISCALL bool S4R_CThiefRole_Release(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler, int value)
{
    return self->Release(settler, value);
}

namespace game {
namespace roles {
namespace settlers {
namespace {

/* the original helpers the handler calls (their addresses are the originals') */

/* 0x452E80 (thiscall, the settler and the event; ret 8): true when the helper takes the event (its al is not zero) */
bool TakenByHelper(CThiefRole *self, game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    return S4R_CEventHelper_Take(static_cast<game::roles::ISettlerRole *>(self), settler, ev); /* 0x452E80, rebuilt in game/roles/CEventHelper.cpp */
}

/* 0x526010 (cdecl, the settler; ret 0): the settler's walk registration */
void ReregisterWalk(game::simulation::ObjectBase *settler)
{
    ((void(CC_CDECL *)(game::simulation::ObjectBase *))0x00526010)(settler);
}

/* 0x455660 (thiscall on ROLE_STAT_OBJECT, three arguments: the settler's id, x, y; ret 0xC): the report of the call event */
void ReportCall(uint16_t id, int x, int y)
{
    S4R_CCallReport_Report(game::roles::CCallReport::Instance(), id, x, y); /* 0x455660, rebuilt in game/roles/CCallReport.cpp */
}

/* 0x4AF230 (thiscall on ROLE_TAIL_OBJECT, one argument: the settler's id; ret 4) */
void TailCall(uint16_t id)
{
    S4R_CSelection_RemoveId(game::CSelection::Instance(), id); /* 0x4AF230, rebuilt in game/CSelection.cpp */
}

/* the AI manager's virtual call at slot 0x2C (11): (event type, owner, the settler's id, the value); the original pushes
   the value first, so it is the fourth argument */
void AIEvent(int type, unsigned owner, uint16_t id, uint32_t value)
{
    void *ai = game::ai::CAIMain::Current();
    ((void(CC_THISCALL *)(void *, int, unsigned, unsigned, uint32_t))VFUNC(ai, 11))(ai, type, owner, id, value);
}

/* the goal of the settler of its own kind (the low nibble of byte +0x20) with the word: the tail of the cases */
void SendGoal(game::simulation::ObjectBase *settler, unsigned word)
{
    game::roles::GoalTable::Send(settler, settler->byte20 & 0xF, static_cast<uint16_t>(word));
}

unsigned OwnerOf(const game::simulation::ObjectBase *settler)
{
    return settler->byte20 >> 4;
}

/* the event type 9: the settler's task by the manager (0x470C70 with 1) */
void CaseType9(game::simulation::ObjectBase *settler)
{
    settler->SetTaskByManager(1);
}

/* any other event (the default of the jump table, 0x45E48F): logged unless the settler's flag 0x20000000 is set */
void UnknownEvent(game::simulation::ObjectBase *settler, uint32_t type)
{
    if ((settler->field14 & 0x20000000) != 0) {
        return;
    }
    S4R_Trace("ConvertEventIntoGoal ThiefRole - unknown event %u", type);
    settler->SetTaskByManager(1);
}

}

/* 0x45E1B8 (event type 17, the sub-type 0xD only): the thief takes the cell of its owner team (or the first one) */
void CThiefRole_Event17(CThiefRole *self, game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    if (ev->subType != 0xD) {
        return;
    }
    if (self->word14 != 0) {
        ((void(CC_THISCALL *)(void *, game::simulation::ObjectBase *, int))VFUNC(self, 16))(self, settler, -1);
    }
    if (TakenByHelper(self, settler, ev)) {
        return;
    }
    uint32_t objectId = ev->objectId;
    uint32_t entity = ev->entity;
    if (CThiefRole::CellOfOwnerTeam(settler, static_cast<uint32_t>(settler->pos))) {
        self->prevPos = settler->pos;
    } else if (self->prevPos == 0) {
        self->prevPos = settler->pos;
    }
    self->pos = static_cast<int>(entity);
    if ((objectId & 4) != 0) {
        SendGoal(settler, self->carry40 != 0 ? 0xE3 : 0xE4);
        return;
    }
    if (CThiefRole::CellOfOwnerTeam(settler, entity)) {
        if (self->carry40 != 0) {
            SendGoal(settler, 0xE2);
            return;
        }
    } else if (self->carry40 != 0) {
        game::simulation::CPileManager::Instance()->DepositNear(settler->pos & 0xFFFF, settler->pos >> 16, self->carry40, 1);
        self->carry40 = 0;
    }
    SendGoal(settler, 0xE1);
}

/* 0x45E3FE (event type 25): the report of the call, the registration of the walk, the settler's own goal */
void CThiefRole_Event25(CThiefRole *self, game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    ReportCall(settler->id, static_cast<int>(ev->entity & 0xFFFF), static_cast<int>(ev->entity) >> 16);
    ReregisterWalk(settler);
    settler->field14 = (settler->field14 & ~0x8000) | 0x2100;
    game::roles::GoalTable::SendOwnGoal(settler);
    AIEvent(0x15, OwnerOf(settler), settler->id, self->word20);
}

/* 0x45E450 (event type 7): the settler's own goal, then the AI event with the event's object */
void CThiefRole_Event7(CThiefRole *self, game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    settler->field14 = (settler->field14 & ~0x8000) | 0x2000;
    game::roles::GoalTable::SendOwnGoal(settler);
    AIEvent(0x15, OwnerOf(settler), settler->id, ev->objectId);
}

/* 0x45E2BD (event type 24): the object of the event answers the goal of the settler; the role takes its target */
void CThiefRole_Event24(CThiefRole *self, game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    unsigned kind = settler->byte20 & 0xF;
    uint8_t *entry = game::roles::GoalTable::Entry(kind, settler->word0C);
    game::simulation::ObjectBase *obj = reinterpret_cast<game::simulation::ObjectBase *const *>(0x00738A4C)[ev->objectId];
    int result = ((int(CC_THISCALL *)(void *, int, int))VFUNC(obj, 35))(obj, static_cast<uint8_t>(settler->kind), settler->id);
    if (result == 0 || (settler->field14 & 0x3000000) == 0) {
        settler->field14 |= 0x2000;
        SendGoal(settler, settler->word0C);
        return;
    }
    self->SetTarget(settler, result);
    ((void(CC_THISCALL *)(void *, int))VFUNC(obj, 41))(obj, settler->id);
    settler->field14 &= ~0x2200;
    void *mgr = ROLE_MANAGER_OBJ;
    ((void(CC_THISCALL *)(void *, int))VFUNC(mgr, 7))(mgr, settler->id);
    uint16_t goalWord = game::roles::GoalTable::Word(entry, 0);
    game::roles::GoalTable::Send(settler, kind, goalWord);
    unsigned owner = OwnerOf(settler);
    if (static_cast<int>(owner) == ROLE_PLAYER) {
        TailCall(settler->id);
    }
    AIEvent(0x12, owner, settler->id, self->word20);
}

}
}
}

/* 0x45E190 (thiscall, the settler and the event; ret 8): the handler of the thief's goal events. The jump table is on the
   event type (7, 9, 17, 24, 25); the other types go to UnknownEvent. */
void game::roles::settlers::CThiefRole::HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    /* the case of each event type 7..25 (index = type - 7): 0 type 7, 1 type 9, 2 type 17, 3 type 24, 4 type 25, 5 other */
    static const uint8_t kEventCase[19] = {0, 5, 1, 5, 5, 5, 5, 5, 5, 5, 2, 5, 5, 5, 5, 5, 5, 3, 4};
    uint32_t type = ev->type;
    uint32_t index = type - 7;
    if (index > 0x12) {
        UnknownEvent(settler, type);
        return;
    }
    switch (kEventCase[index]) {
    case 0:
        game::roles::settlers::CThiefRole_Event7(this, settler, ev);
        break;
    case 1:
        CaseType9(settler);
        break;
    case 2:
        game::roles::settlers::CThiefRole_Event17(this, settler, ev);
        break;
    case 3:
        game::roles::settlers::CThiefRole_Event24(this, settler, ev);
        break;
    case 4:
        game::roles::settlers::CThiefRole_Event25(this, settler, ev);
        break;
    default:
        UnknownEvent(settler, type);
        break;
    }
}

CC_THISCALL void S4R_CThiefRole_HandleEvent(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}
