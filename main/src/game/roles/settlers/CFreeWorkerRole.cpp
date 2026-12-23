/**
 * @file CFreeWorkerRole.cpp
 * @brief CFreeWorkerRole (RTTI)
 * @details
 *   `src/game/roles/settlers/CFreeWorkerRole.cpp` (class CFreeWorkerRole, vtable 0x5C715C, role id 5 = FREE_WORKER)
 *   the free worker role, partly rebuilt. Rebuilt and hooked: Construct (0x44A1D0, the factory's case 5: the base constructor, the vtable, the bytes +0x2C and +0x2D, the word +0x2E and the dwords +0x30 and +0x34 cleared, the last two not named yet), GlobalValue (0x44A210, slot 0), RoleId (0x44A200, slot 18), Unlink (0x44A510, slot 3), MakeWalker (0x44A550, slot 5), ClearWalk (0x44A520, slot 11), the scalar deleting destructor (0x44A220, slot 2). Also rebuilt and hooked: HandleEvent (0x44B0E0, slot 14) and Release (0x44B330, slot 16). Also the dump (slot 1, 0x44A3A0), the logic step (0x44A580, slot 7) and the walk advance (slot 8, 0x44AA70). Original: the load constructor (0x44A240) and slot 10 (0x44AB80). Checked: checkrets 2124 hooks, 0 mismatches; seed traces identical with the constructor hook on and off for romans1, vikings1 and mayans1 (7/7 each in the menu route; the fast route 6/6 each).
 */

/* CFreeWorkerRole.cpp - CFreeWorkerRole (CFreeWorkerRole.hpp), partial: 0x44A210, 0x44A200, 0x44A510, 0x44A550, 0x44A520, 0x44B0B0, 0x44A580 (StateSwitch, slot 7).
   Also rebuilt: the dump (0x44A3A0, slot 1, Dump) and the walk advance (0x44AA70, slot 8, WalkAdvance).
   Not rebuilt yet: the load constructor (0x44A240), 0x44AB80 (slot 10, skipped: a cell scan with
   calls to unrebuilt functions 0x44B460, 0x4742F0, 0x470C70, 0x5B043E). HandleEvent (0x44B0E0) and Release (0x44B330)
   are rebuilt below. */
#include "game/roles/SettlerRoleId.hpp"
#include "s4.h"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CFreeWorkerRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/CDecoObject.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/BuildOverRule.hpp"

/* the role id of the free worker (the value of slot 18) */

/* walker type of the free worker (the first argument of 0x5257F0) */
#define FREE_WORKER_WALKER    1

/* the global of slot 0 (the owner is not known) */
#define FREE_WORKER_GLOBAL    GAME_VAR(int, 0x00629750)

/* the trace of an unknown event (0x44B2D9 path, the event type as %u) */
#define FREE_WORKER_TEXT_UNKNOWN_EVENT  ((const char *)0x006299C4)

/* original functions still called */

namespace game {
namespace roles {
namespace settlers {

/* 0x44A1D0 (thiscall, no arguments; ret 0; returns this) */
CFreeWorkerRole *CFreeWorkerRole::Construct()
{
    game::roles::ISettlerRole::Construct();
    *(void **)this = (void *)0x005C715C;
    byte2C = 0;
    byte2D = 0;
    word2E = 0;
    field30 = 0;
    field34 = 0;
    return this;
}

/* 0x44A210 (thiscall, no arguments; ret 0) */
int CFreeWorkerRole::GlobalValue()
{
    return FREE_WORKER_GLOBAL;
}

/* 0x44A200 (thiscall, no arguments; ret 0) */
int CFreeWorkerRole::RoleId()
{
    return static_cast<int>(game::roles::SettlerRoleId::FREE_WORKER);
}

/* 0x44A510 (thiscall, one argument: the settler; ret 4) */
void CFreeWorkerRole::Unlink(game::simulation::ObjectBase *settler)
{
    settler->Reregister();
}

/* 0x44A550 (thiscall, one argument: the settler; ret 4). The this pointer is not read. */
void *CFreeWorkerRole::MakeWalker(game::simulation::ObjectBase *settler)
{
    unsigned player = settler->Player();
    void *walker = S4R_CWalking_Create(FREE_WORKER_WALKER, (int)player);
    static_cast<game::movement::CWalking *>(walker)->SetPosition(-1, 0); /* slot 2 (0x523A20), a direct call */
    return walker;
}

/* 0x44A520 (thiscall, one argument: the settler; ret 4) */
void CFreeWorkerRole::ClearWalk(game::simulation::ObjectBase *settler)
{
    settler->Reregister();
    walkX = 0.0f;
    walkY = 0.0f;
    byte2D = 0;   /* the byte inside the base interface's walkStepX (+0x2C) */
    byte2C = 0;
}

/* 0x44B0B0 (thiscall, one argument: the settler; ret 4). Virtual slot 9: the queue step. The settler's current node
   moves to its next node (the settler's +0x5C). When that node is not the list's sentinel (the list at the settler's +0x58,
   its sentinel at +4) the logic step (virtual slot 10) runs; otherwise the state (+4) becomes 0x11. No null test: a settler
   without a list faults in the sentinel read, as in the original. */
void CFreeWorkerRole::QueueStep(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    mover.task = mover.task->next;
    if (mover.task != mover.taskList->sentinel) {
        LogicStep(settler);
        return;
    }
    state = 0x11;
}

/* 0x44B0E0 (thiscall, two arguments: the settler, the event; ret 8). The jump table of the event type (type - 1, 9 entries):
   1 object goal, 5 GATHER, 6 entity goal, 9 release; 2, 3, 4, 7, 8 and the others are the default. */
void CFreeWorkerRole::HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    const game::RaceKind kind = settler->Race();

    if (ev->type == 9) {
        if (state == 0x11)
            ReleaseVirtual(settler, static_cast<int>(ev->flags));
        if (!settler->HasFlag(game::simulation::ObjectFlags::EventHandled))
            settler->RegisterForLogicUpdate(1);
        return;
    }

    if (ev->type == 1) {
        uint8_t *entry = game::roles::GoalTable::Entry(kind, settler->type);
        game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[ev->objectId];
        word20 = target->id;
        if (!CheckGoal(settler))
            return;
        SetTarget(settler, static_cast<game::simulation::CBuilding *>(target)->point48);
        game::roles::GoalTable::Send(settler, kind, game::roles::GoalTable::Word(entry, 0));
        return;
    }

    if (ev->type == 5) {
        uint8_t *entry = game::roles::GoalTable::Entry(kind, settler->type);
        if (!CheckGoal(settler))
            return;
        SetTarget(settler, static_cast<int>(ev->flags));
        if (settler->type != 9 && settler->type != 0xA)
            SetTask(static_cast<int>(ev->entity));
        game::roles::GoalTable::Send(settler, kind, game::roles::GoalTable::Word(entry, 2));
        return;
    }

    if (ev->type == 6) {
        uint8_t *entry = game::roles::GoalTable::Entry(kind, settler->type);
        if (!CheckGoal(settler))
            return;
        word2E = static_cast<uint16_t>(ev->entity);
        SetTarget(settler, static_cast<int>(ev->flags));
        game::roles::GoalTable::Send(settler, kind, game::roles::GoalTable::Word(entry, 4));
        return;
    }

    /* the default: traced and passed on (no goal check here, as in the original) */
    if (!settler->HasFlag(game::simulation::ObjectFlags::EventHandled)) {
        S4R_Trace(FREE_WORKER_TEXT_UNKNOWN_EVENT, static_cast<int>(ev->type));
        settler->RegisterForLogicUpdate(1);
    }
}

/* 0x44B330 (thiscall, two arguments: the settler, the value; ret 8). Returns the base release's result (al). */
uint8_t CFreeWorkerRole::Release(game::simulation::ObjectBase *settler, int value)
{
    if (byte2D == 0) {
        if (word22 != 0) {
            game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[word22];
            if (obj != nullptr && obj->kind == game::simulation::ObjectKind::DecoObject
                && static_cast<game::simulation::CDecoObject *>(obj)->buildOver == game::simulation::BuildOverRule::TooBig) {
                const int x = obj->pos.X();
                const int y = obj->pos.Y();
                const int type = obj->type;
                const int mark = reinterpret_cast<int (CC_THISCALL *)(game::simulation::ObjectBase *)>(VFUNC(obj, 10))(obj);
                game::simulation::CDecoObjects::Instance().SetCellMarks(x, y, type, mark);
            }
            word22 = 0;
        }
        settler->AddFlag(game::simulation::ObjectFlags::Visible);
    }

    if (word2E != 0) {
        /* the goal table record of the settler (the pointer at 0x72E154 + 44 * n, n = the entry of the kind and type) holds the
           signed x and y offsets of the deco object at +0xD and +0xE */
        const game::RaceKind kind = settler->Race();
        uint8_t *entry = game::roles::GoalTable::Entry(kind, settler->type);
        uint8_t *record = *reinterpret_cast<uint8_t **>(entry + 0xC);
        const int xOffset = static_cast<int8_t>(record[0xD]);
        const int yOffset = static_cast<int8_t>(record[0xE]);
        const int x = targetPos.X() - xOffset;
        const int y = targetPos.Y() - yOffset;
        reinterpret_cast<void (CC_THISCALL *)(game::simulation::CDecoObjects *, int, int, int, int)>(0x0040ECA0)(
            &game::simulation::CDecoObjects::Instance(), x, y, word2E, 0);
        word2E = 0;
    }

    if (byte2C != 0) {
        if (byte2C < 0x2B)
            game::simulation::CPileManager::Instance()->DepositNear(settler->pos.X(), settler->pos.Y(), byte2C, 1);
        byte2C = 0;
    }

    return ReleaseBase(settler, value);
}

/* 0x44AA70 (thiscall, one argument: the settler; ret 4): virtual slot 8, the walk advance. The original's x87 code is written
   with float members: each fld / fadd / fstp of the walk floats is one float add with a store. The state (+4, signed) is tested
   as unsigned against 0x16, then the jump table gives the case: 0 (the frame of the settler modulo frames), 4 and 21 (the frame
   minus word8), 5 and 22 (the frame plus word8 against frames); the other states return at once. */
void CFreeWorkerRole::WalkAdvance(game::simulation::ObjectBase *settler)
{
    uint8_t &frame = MovingOf(settler).frame;
    const int st = static_cast<int8_t>(state);
    if (static_cast<unsigned>(st) > 0x16u)
        return;

    switch (st) {
    case 0: {
        const unsigned b7 = static_cast<uint8_t>(frames);
        if (b7 != 0) {
            const unsigned sum = static_cast<uint16_t>(word8) + frame;
            const uint8_t rem = static_cast<uint8_t>(sum % b7);
            frame = rem;
            if (rem == 0 && b7 > 1)
                frame = 1;
        } else {
            frame = 0;
        }
        /* word8 times: the walk target (+0x24, +0x28) gains the steps (+0x30, +0x34) */
        const unsigned count = static_cast<uint16_t>(word8);
        for (unsigned i = 0; i < count; ++i) {
            walkX = walkX + __builtin_bit_cast(float, field30);
            walkY = walkY + __builtin_bit_cast(float, field34);
        }
        break;
    }
    case 4:
    case 21: {
        const uint8_t a = frame;
        const uint16_t w = static_cast<uint16_t>(word8);
        if (a <= w)
            frame = 0;
        else
            frame = static_cast<uint8_t>(a - static_cast<uint8_t>(w));
        break;
    }
    case 5:
    case 22: {
        const unsigned t = static_cast<uint16_t>(word8) + frame;
        const unsigned b = static_cast<uint8_t>(frames);
        if (t < b)
            frame = static_cast<uint8_t>(t);
        else if (b != 0)
            frame = static_cast<uint8_t>(b - 1);
        else
            frame = 0;
        break;
    }
    default:
        break;
    }
}

/* 0x44A3A0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. The base dump (0x458920) runs first; then
   ' ' 1 ' ', the byte +0x2C and the byte +0x2D as unsigned values (each ' ' value ' '), the float bits +0x30 and +0x34 through
   OutFloatBits (its ' ' float ' ' and the field of the ios part set to 0x12 while it writes), then ' ' and the word +0x2E and ' '. */
void CFreeWorkerRole::Dump(msvc6::OStream &stream)
{
    ((void (CC_THISCALL *)(void *, void *))0x00458920)(this, &stream);
    stream << ' ' << 1u << ' ';
    stream << ' ' << static_cast<int>(static_cast<uint8_t>(byte2C)) << ' ';
    stream << ' ' << static_cast<int>(static_cast<uint8_t>(byte2D)) << ' ';
    stream.OutFloatBits(field30);
    stream.OutFloatBits(field34);
    stream << ' ' << word2E << ' ';
}

namespace {

/* 0x44A190 (cdecl, the text and the settler; ret 0): the log line of a logic step of a settler that is not registered. The
   line is "%s %u" with the text and the settler's id (word +8), unless the settler's flag 0x20000000 is set. */
void LogNotRegistered(const char *text, game::simulation::ObjectBase *settler)
{
    if ((static_cast<uint32_t>(settler->flags) & 0x20000000u) == 0)
        S4R_Trace("%s %u", text, static_cast<unsigned>(settler->id));
}

/* the step amount of the countdown states: the frames when the duration (signed) is above them, else the duration's byte */
uint8_t StepAmount(int8_t duration, uint8_t frames)
{
    if (static_cast<int>(duration) > static_cast<int>(frames))
        return frames;
    return static_cast<uint8_t>(duration);
}

/* the cell flag byte (0x681CF0 + y * width + x) of a packed position (x the low word, y the high word, signed) loses bit 0x20 */
void ClearCellBit20(int packed)
{
    const int32_t width = GAME_VAR(int32_t, 0x006829A8);
    uint8_t *flags = GAME_VAR(uint8_t *, 0x00681CF0);
    const int x = packed & 0xFFFF;
    const int y = packed >> 16;
    flags[y * width + x] = static_cast<uint8_t>(flags[y * width + x] & 0xDF);
}

}

/* 0x44A580 (thiscall, one argument: the settler; ret 4; virtual slot 7). The check (slot 31, 0x459750 = CheckGoal) runs first and
   ends the step when it is false; then WalkStep (0x458CE0). The state (+4, signed) selects the case of the original's jump table
   (9 entries): 0 GoVirtual (0x44A9E6), 1 and 16 the countdown with the cell release (0x44A8D6), 2 the release step (0x44A935),
   4 and 21 PutGood (0x44A5CF), 5 and 22 GetGood (0x44A63F), 6 the base step (0x44A5BC), 13 and 30 ResourceGather (0x44A6C0),
   25 Plant (0x44A80D), 28 and 29 Work (0x44A944); the other states and the states outside 0..30 do nothing (the default). The
   EH frame: none in this function. */
void CFreeWorkerRole::StateSwitch(game::simulation::ObjectBase *settler)
{
    if (!CheckGoal(settler))
        return;
    WalkStep(settler);

    const int st = static_cast<int>(static_cast<int8_t>(state));
    if (static_cast<unsigned>(st) > 0x1E)
        return;

    switch (st) {
    case 0: {                               /* 0x44A9E6: GoVirtual */
        duration = static_cast<int8_t>(static_cast<uint8_t>(duration) + 0xF7);
        if (duration > 0)
            settler->RegisterForLogicUpdate(9);
        else
            ReleaseStep(settler);
        LogNotRegistered("LogicUpdateJob - GoVirtual - not registered settler", settler);
        return;
    }

    case 1:
    case 16: {                              /* 0x44A8D6: the countdown; the cell mark of the target is released when it runs out */
        const uint8_t amount = StepAmount(duration, static_cast<uint8_t>(frames));
        duration = static_cast<int8_t>(static_cast<uint8_t>(duration) - amount);
        if (duration > 0) {
            settler->RegisterForLogicUpdate(static_cast<int>(amount));
            return;
        }
        const int pos = static_cast<int>(targetPos);
        if (pos != 0)
            ClearCellBit20(pos);
        ReleaseStep(settler);
        return;
    }

    case 2:                                 /* 0x44A935: the release step */
        ReleaseStep(settler);
        return;

    case 4:
    case 21: {                              /* 0x44A5CF: PutGood */
        const int half = static_cast<int>(static_cast<uint8_t>(frames) >> 1);
        duration = static_cast<int8_t>(static_cast<uint8_t>(duration) - static_cast<uint8_t>(half));
        if (static_cast<int>(duration) < half) {
            ReleaseStep(settler);
            return;
        }
        game::simulation::ObjectBase *source = game::simulation::CObjectList::Instance()[word20];
        void *role = static_cast<game::simulation::CBuilding *>(source)->role;
        const uint32_t pileId = ((uint32_t (CC_THISCALL *)(void *, unsigned))VFUNC(role, 14))(role, static_cast<unsigned>(byte2C));
        static_cast<game::simulation::CPile *>(game::simulation::CObjectList::Instance()[pileId])->AddAmount(1);
        byte2C = 0;
        settler->RegisterForLogicUpdate(half - 1);
        LogNotRegistered("LogicUpdateJob - PutGood - not registered settler ", settler);
        return;
    }

    case 5:
    case 22: {                              /* 0x44A63F: GetGood */
        const int half = static_cast<int>(static_cast<uint8_t>(frames) >> 1);
        duration = static_cast<int8_t>(static_cast<uint8_t>(duration) - static_cast<uint8_t>(half));
        if (static_cast<int>(duration) < half) {
            ReleaseStep(settler);
            LogNotRegistered("LogicUpdateJob - GetGood ready - not registered settler", settler);
            return;
        }
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[word22];
        const uint8_t got = ((uint8_t (CC_THISCALL *)(void *))VFUNC(obj, 15))(obj);
        byte2C = got;
        if (got >= 0x2B)
            byte2C = 0;
        if (byte2C != 0)
            ((void (CC_THISCALL *)(void *, int))VFUNC(obj, 8))(obj, 1);
        settler->RegisterForLogicUpdate(half);
        LogNotRegistered("LogicUpdateJob - GetGood - not registered settler", settler);
        return;
    }

    case 6:                                 /* 0x44A5BC: the base step */
        MovingOf(settler).stepRemaining = 0;
        BaseStep(settler);
        return;

    case 13:
    case 30: {                              /* 0x44A6C0: ResourceGather */
        const uint8_t amount = StepAmount(duration, static_cast<uint8_t>(frames));
        duration = static_cast<int8_t>(static_cast<uint8_t>(duration) - amount);
        if (duration > 0) {
            settler->RegisterForLogicUpdate(static_cast<int>(amount));
            LogNotRegistered("LogicUpdateJob - ResourceGather - not registered settler", settler);
            return;
        }
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[word22];
        uint8_t got = 0;
        if (obj != nullptr) {
            got = ((uint8_t (CC_THISCALL *)(void *))VFUNC(obj, 15))(obj);
            if (got >= 0x2B)
                got = 0;
        }
        byte2C = got;
        const int pos = static_cast<int>(targetPos);
        word22 = 0;
        byte2D = 0;
        if (pos >= 0)
            ClearCellBit20(pos);
        if (byte2C != 0) {
            ((void (CC_THISCALL *)(void *, int))VFUNC(obj, 9))(obj, 1);
            ReleaseStep(settler);
            LogNotRegistered("LogicUpdateJob - ResourceGather - not registered settler", settler);
            return;
        }
        S4R_Trace("FreeworkerRole: Could not get good! Race %d, Type %d",
                  static_cast<int>(settler->Race()), static_cast<int>(settler->type));
        targetPos = prevPos;
        game::roles::GoalTable::Send(settler, settler->Race(),
                                     game::roles::GoalTable::Word(game::roles::GoalTable::Entry(settler->Race(), settler->type), 0));
        LogNotRegistered("LogicUpdateJob - ResourceGather - not registered settler", settler);
        return;
    }

    case 25: {                              /* 0x44A80D: Plant */
        const uint8_t amount = StepAmount(duration, static_cast<uint8_t>(frames));
        duration = static_cast<int8_t>(static_cast<uint8_t>(duration) - amount);
        if (duration > 0) {
            settler->RegisterForLogicUpdate(static_cast<int>(amount));
            LogNotRegistered("LogicUpdateJob - Plant - not registered settler ", settler);
            return;
        }
        uint8_t *entry = game::roles::GoalTable::Entry(settler->Race(), settler->type);
        uint8_t *record = *reinterpret_cast<uint8_t **>(entry + 0xC);
        const int x = settler->pos.X() - static_cast<int8_t>(record[0xD]);
        const int y = settler->pos.Y() - static_cast<int8_t>(record[0xE]);
        game::simulation::CDecoObjects::Instance().RemoveAt(x, y, static_cast<uint32_t>(word2E), 0, 0);
        word2E = 0;
        ReleaseStep(settler);
        LogNotRegistered("LogicUpdateJob - Plant - not registered settler ", settler);
        return;
    }

    case 28:
    case 29: {                              /* 0x44A944: Work */
        const uint8_t amount = StepAmount(duration, static_cast<uint8_t>(frames));
        duration = static_cast<int8_t>(static_cast<uint8_t>(duration) - amount);
        if (duration > 0) {
            settler->RegisterForLogicUpdate(static_cast<int>(amount));
            LogNotRegistered("LogicUpdateJob - Work - not registered settler", settler);
            return;
        }
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[word22];
        if (obj != nullptr)
            ((void (CC_THISCALL *)(void *, int))VFUNC(obj, 8))(obj, 1);
        const int pos = static_cast<int>(targetPos);
        if (pos != 0)
            ClearCellBit20(pos);
        ReleaseStep(settler);
        LogNotRegistered("LogicUpdateJob - Work - not registered settler", settler);
        return;
    }

    default:
        return;
    }
}

}
}
}

/* the hook entries (thiscall, the original's ret 8) */
CC_THISCALL void S4R_CFreeWorkerRole_HandleEvent(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CFreeWorkerRole_Release(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler, int value)
{
    uint8_t result = self->Release(settler, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CFreeWorkerRole_StateSwitch(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler)
{
    self->StateSwitch(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CFreeWorkerRole_WalkAdvance(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler)
{
    self->WalkAdvance(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CFreeWorkerRole_Dump(game::roles::settlers::CFreeWorkerRole *self, msvc6::OStream *stream)
{
    self->Dump(*stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::settlers::CFreeWorkerRole *S4R_CFreeWorkerRole_Construct(game::roles::settlers::CFreeWorkerRole *self)
{
    return self->Construct();
}

CC_THISCALL int S4R_CFreeWorkerRole_GlobalValue(game::roles::settlers::CFreeWorkerRole *self)
{
    return self->GlobalValue();
}

CC_THISCALL int S4R_CFreeWorkerRole_RoleId(game::roles::settlers::CFreeWorkerRole *self)
{
    return self->RoleId();
}

CC_THISCALL void S4R_CFreeWorkerRole_Unlink(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler)
{
    self->Unlink(settler);
}

CC_THISCALL void *S4R_CFreeWorkerRole_MakeWalker(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler)
{
    return self->MakeWalker(settler);
}

CC_THISCALL void S4R_CFreeWorkerRole_ClearWalk(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler)
{
    self->ClearWalk(settler);
}

CC_THISCALL void S4R_CFreeWorkerRole_QueueStep(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
    S4R_NO_TAIL_JUMP();
}

/* 0x44A220 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. The body
   0x44A1C0 is ISettlerRole::SetVtableOnly (rebuilt, the base part of the interface); the object is freed only with bit 0. */
game::roles::settlers::CFreeWorkerRole *game::roles::settlers::CFreeWorkerRole::ScalarDeleting(unsigned flags)
{
    game::roles::ISettlerRole::SetVtableOnly();
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return this;
}

CC_THISCALL game::roles::settlers::CFreeWorkerRole *S4R_CFreeWorkerRole_ScalarDeleting(game::roles::settlers::CFreeWorkerRole *self, unsigned flags)
{
    game::roles::settlers::CFreeWorkerRole *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}
