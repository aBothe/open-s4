/**
 * @file CFreeWorkerRole.cpp
 * @brief CFreeWorkerRole (RTTI)
 * @details
 *   `src/game/roles/settlers/CFreeWorkerRole.cpp` (class CFreeWorkerRole, vtable 0x5C715C, role id 5 = FREE_WORKER)
 *   the free worker role, partly rebuilt. Rebuilt and hooked: Construct (0x44A1D0, the factory's case 5: the base constructor, the vtable, the bytes +0x2C and +0x2D, the word +0x2E and the dwords +0x30 and +0x34 cleared, the last two not named yet), GlobalValue (0x44A210, slot 0), RoleId (0x44A200, slot 18), Unlink (0x44A510, slot 3), MakeWalker (0x44A550, slot 5), ClearWalk (0x44A520, slot 11), the scalar deleting destructor (0x44A220, slot 2). Also rebuilt and hooked: HandleEvent (0x44B0E0, slot 14) and Release (0x44B330, slot 16). Also the dump (slot 1, 0x44A3A0), the logic step (0x44A580, slot 7) and the walk advance (slot 8, 0x44AA70). Also the load constructor (0x44A240). Checked: checkrets 2124 hooks, 0 mismatches; seed traces identical with the constructor hook on and off for romans1, vikings1 and mayans1 (7/7 each in the menu route; the fast route 6/6 each).
 */

/* CFreeWorkerRole.cpp - CFreeWorkerRole (CFreeWorkerRole.hpp), partial: 0x44A210, 0x44A200, 0x44A510, 0x44A550, 0x44A520, 0x44B0B0, 0x44A580 (StateSwitch, slot 7).
   Also rebuilt: the dump (0x44A3A0, slot 1, Dump) and the walk advance (0x44AA70, slot 8, WalkAdvance).
   Also rebuilt: the logic step (0x44AB80, slot 10, LogicStep, hooked as S4R_CFreeWorkerRole_LogicStep).
   The load constructor (0x44A240) is rebuilt. HandleEvent (0x44B0E0) and Release (0x44B330)
   are rebuilt below. */
#include "engine/ExeImage.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "s4.h"
#include "game/roles/ISettlerRole.hpp"
#include "UnwindGuard.hpp"
#include "msvc6_stream.h"
#include "game/persistence/EntityLoad.hpp"
#include "msvc6_crt.h"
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
#include "game/map/Landscape.hpp"
#include "game/states/CStateGame.hpp"

/* the role id of the free worker (the value of slot 18) */

/* walker type of the free worker (the first argument of 0x5257F0) */
#define FREE_WORKER_WALKER    1

/* the global of slot 0 (the owner is not known) */

/* the trace of an unknown event (0x44B2D9 path, the event type as %u) */
#define FREE_WORKER_TEXT_UNKNOWN_EVENT  ("ConvertEventIntoGoal FreeWorkerRole - unknown event %u")

/* original functions still called */

namespace game {
namespace roles {
namespace settlers {

/* 0x44A1D0 (thiscall, no arguments; ret 0; returns this) */
CFreeWorkerRole *CFreeWorkerRole::Construct()
{
    game::roles::ISettlerRole::Construct();
    *(void **)this = (void *)EXE_ADDRESS(0x005C715C);
    byte2C = 0;
    byte2D = 0;
    word2E = 0;
    walkIncrementX = 0;
    walkIncrementY = 0;
    return this;
}

/* 0x44A240 (thiscall, one stack argument: the stream; ret 4; returns this): the load constructor (see the header). The original reads
   each float as a token: the characters after leading spaces up to and including a space, converted by atof (the token buffer is
   0x40 bytes; the rebuilt read stops at 0x3F characters, the original has no bound). */
CFreeWorkerRole *CFreeWorkerRole::ConstructForLoad(msvc6::IStream &stream)
{
    auto readFloatToken = [&stream]() {
        char buffer[0x40] = {};
        char first = 0;
        do {
            stream.InRead(&first, 1);
        } while (first == ' ');
        buffer[0] = first;
        int length = 1;
        while (buffer[length - 1] != ' ' && length < static_cast<int>(sizeof(buffer)) - 1) {
            stream.InRead(&buffer[length], 1);
            ++length;
        }
        return static_cast<float>(crt_atof(buffer)); /* MSVCRT atof, 0x5C173C */
    };

    game::roles::ISettlerRole::Load(stream);
    msvc6::UnwindGuard onThrow([this] { game::roles::ISettlerRole::SetVtableOnly(); }); /* 0x444C30 */
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005C715Cu));

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();

    short raw = 0;
    stream >> (&raw);
    byte2C = static_cast<uint8_t>(raw);
    stream >> (&raw);
    byte2D = static_cast<uint8_t>(raw);
    walkIncrementX = __builtin_bit_cast(uint32_t, readFloatToken());
    walkIncrementY = __builtin_bit_cast(uint32_t, readFloatToken());
    stream >> (&word2E);

    onThrow.Dismiss();
    return this;
}

/* 0x44A210 (thiscall, no arguments; ret 0) */
int CFreeWorkerRole::GlobalValue()
{
    return CFreeWorkerRole::StoredValue();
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
        targetId = target->id;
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
        if (taskObjectId != 0) {
            game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[taskObjectId];
            if (obj != nullptr && obj->kind == game::simulation::ObjectKind::DecoObject
                && static_cast<game::simulation::CDecoObject *>(obj)->buildOver == game::simulation::BuildOverRule::TooBig) {
                const int x = obj->pos.X();
                const int y = obj->pos.Y();
                const int type = obj->type;
                const int mark = static_cast<int>(obj->CallGetHealth());
                game::simulation::CDecoObjects::Instance().SetCellMarks(x, y, type, mark);
            }
            taskObjectId = 0;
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
        game::simulation::CDecoObjects::Instance().ClearKindCells(x, y, static_cast<uint32_t>(word2E), 0u);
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
   minus elapsedTicks), 5 and 22 (the frame plus elapsedTicks against frames); the other states return at once. */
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
            const unsigned framesWithTicks = static_cast<uint16_t>(elapsedTicks) + frame;
            const uint8_t remainingFrame = static_cast<uint8_t>(framesWithTicks % b7);
            frame = remainingFrame;
            if (remainingFrame == 0 && b7 > 1)
                frame = 1;
        } else {
            frame = 0;
        }
        /* elapsedTicks times: the walk target (+0x24, +0x28) gains the steps (+0x30, +0x34) */
        const unsigned tickCount = static_cast<uint16_t>(elapsedTicks);
        for (unsigned i = 0; i < tickCount; ++i) {
            walkX = walkX + __builtin_bit_cast(float, walkIncrementX);
            walkY = walkY + __builtin_bit_cast(float, walkIncrementY);
        }
        break;
    }
    case 4:
    case 21: {
        const uint8_t walkFrame = frame;
        const uint16_t elapsed = static_cast<uint16_t>(elapsedTicks);
        if (walkFrame <= elapsed)
            frame = 0;
        else
            frame = static_cast<uint8_t>(walkFrame - static_cast<uint8_t>(elapsed));
        break;
    }
    case 5:
    case 22: {
        const unsigned advancedFrame = static_cast<uint16_t>(elapsedTicks) + frame;
        const unsigned frameLimit = static_cast<uint8_t>(frames);
        if (advancedFrame < frameLimit)
            frame = static_cast<uint8_t>(advancedFrame);
        else if (frameLimit != 0)
            frame = static_cast<uint8_t>(frameLimit - 1);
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
    game::roles::ISettlerRole::DumpBase(this, stream);
    stream << ' ' << 1u << ' ';
    stream << ' ' << static_cast<int>(static_cast<uint8_t>(byte2C)) << ' ';
    stream << ' ' << static_cast<int>(static_cast<uint8_t>(byte2D)) << ' ';
    stream.OutFloatBits(walkIncrementX);
    stream.OutFloatBits(walkIncrementY);
    stream << ' ' << word2E << ' ';
}

namespace {

/* 0x44A190 (cdecl, the text and the settler; ret 0): the log line of a logic step of a settler that is not registered. The
   line is "%s %u" with the text and the settler's id (word +8), unless the settler's flag 0x20000000 is set. */
void LogNotRegistered(const char *text, game::simulation::ObjectBase *settler)
{
    if (settler->HasNoFlag(game::simulation::ObjectFlags::EventHandled))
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
    const int32_t width = game::map::Landscape::Get().Size();
    uint8_t *flags = game::map::Landscape::Get().CellFlags();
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
        game::simulation::ObjectBase *source = game::simulation::CObjectList::Instance()[targetId];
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
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[taskObjectId];
        const uint8_t got = ((uint8_t (CC_THISCALL *)(void *))VFUNC(obj, 15))(obj);
        byte2C = got;
        if (got >= 0x2B)
            byte2C = 0;
        if (byte2C != 0)
            obj->CallSubHealth(1);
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
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[taskObjectId];
        uint8_t got = 0;
        if (obj != nullptr) {
            got = ((uint8_t (CC_THISCALL *)(void *))VFUNC(obj, 15))(obj);
            if (got >= 0x2B)
                got = 0;
        }
        byte2C = got;
        const int pos = static_cast<int>(targetPos);
        taskObjectId = 0;
        byte2D = 0;
        if (pos >= 0)
            ClearCellBit20(pos);
        if (byte2C != 0) {
            obj->CallNoOp4(1);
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
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[taskObjectId];
        if (obj != nullptr)
            obj->CallSubHealth(1);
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

namespace {

/* the trace of the logic step's default (0x44B03A; the text at 0x62992C) */
#define FREE_WORKER_TEXT_UNKNOWN_TASK  ("FreeWorkerJob - TakeJob unknown task")
/* the trace of a working entity that differs from the stored one (0x44AD74 path; the text at 0x629954: settler type, race, entity) */
#define FREE_WORKER_TEXT_ENTITY_DIFFERS ("Freeworkerrole: Working entity differs from stored entity! Should not happen! Settler %u, Race %u, Entity %u")

/* the walk of the logic step (0x44AE57, the tail of states 10, 14, 19): WalkSettler (0x479FD0) to pos with flags, then the state
   becomes 6, the settler's action becomes Walk (5), and the base step (virtual slot 4) runs */
void StartWalkThenBaseStep(CFreeWorkerRole *role, game::simulation::ObjectBase *settler, int pos, int flags)
{
    game::roles::ISettlerRole::WalkSettler(settler, pos, flags);
    role->state = 6;
    game::roles::ISettlerRole::MovingOf(settler).action = game::EntityAction::Walk;
    role->BaseStep(settler);
}

/* 0x44AE0A (the tail of states 25, and 28 and 29 when the search finds the taskObjectId): the settler's action becomes 10 and the logic
   update is registered with the frame count minus one (the frame byte, unsigned, as an int) */
void RegisterFrameMinusOne(game::simulation::ObjectBase *settler, uint8_t frames)
{
    game::roles::ISettlerRole::MovingOf(settler).action = static_cast<game::EntityAction>(10);
    settler->RegisterForLogicUpdate(static_cast<int>(frames) - 1);
}

/* absolute value as the original computes it (cdq, xor, sub) */
int32_t AbsInt(int32_t value)
{
    const int32_t sign = value >> 31;
    return (value ^ sign) - sign;
}

/* the object's dword at +0x48 (CBuilding::point48 for a building; the goal's position) */
int ObjectPoint48(game::simulation::ObjectBase *obj)
{
    return static_cast<int>(static_cast<game::simulation::CBuilding *>(obj)->point48);
}

/* 0x44AE79 (state 0): the x87 part, from the step values (stepX, stepY: the role's words +0x0E and +0x10, signed) and the walk
   floats (+0x24, +0x28). Returns M * 9 (signed); the two float results go to f30 and f34 (zero when M * 9 is not above zero).
   The original's operations, in order: Y1 = sy * 255, X1 = sx * 255, A = X1 - Y1 * 0.5, B = A - (walkX + 127.5) (stored as a float),
   C = Y1 - (walkY + 255), n1 = |int C| * (1/255) + 0.5 truncated (_ftol), d = B - C * 0.5, n2 = |int d| * (1/255) + 0.5
   truncated, M = max(n1, n2) (n2 when not less), r = 1 / (M * 9), f30 = r * B and f34 = r * C (stored as floats). The
   constants are the exe's own (0x5C71E0 .. 0x5C71EC, 0x5C5D18). */
int32_t WalkStepsOfStateZero(int32_t stepX, int32_t stepY, float walkX, float walkY, float *f30, float *f34)
{
    const double k255 = static_cast<double>(game::roles::settlers::CFreeWorkerRole::ConstK255());   /* 255 */
    const double kHalf = static_cast<double>(game::roles::settlers::CFreeWorkerRole::ConstHalf());  /* 0.5 */
    const double k127_5 = static_cast<double>(game::roles::settlers::CFreeWorkerRole::ConstK127_5()); /* 127.5 */
    const double kInv255 = static_cast<double>(game::roles::settlers::CFreeWorkerRole::ConstInvK255());
    const double kOne = static_cast<double>(game::roles::settlers::CFreeWorkerRole::ConstOne());   /* 1.0 */
    const double kHalfQ = game::roles::settlers::CFreeWorkerRole::ConstHalfD();                     /* 0.5 as a qword */

    const double y1 = static_cast<double>(stepY) * k255;
    const double x1 = static_cast<double>(stepX) * k255;
    const double a = x1 - y1 * kHalf;
    const float b = static_cast<float>(a - (static_cast<double>(walkX) + k127_5));
    const double c = y1 - (static_cast<double>(walkY) + k255);

    const int32_t n1 = static_cast<int32_t>(static_cast<double>(AbsInt(static_cast<int32_t>(c))) * kInv255 + kHalf);
    const double d = static_cast<double>(b) - c * kHalf;
    const int32_t n2 = static_cast<int32_t>(static_cast<double>(AbsInt(static_cast<int32_t>(d))) * kInv255 + kHalfQ);
    const int32_t m = (n2 < n1) ? n1 : n2;
    const int32_t m9 = static_cast<int32_t>(static_cast<uint32_t>(m) * 9u);
    if (m9 <= 0) {
        *f30 = 0.0f;
        *f34 = 0.0f;
        return m9;
    }
    const double r = kOne / static_cast<double>(m9);
    *f30 = static_cast<float>(r * static_cast<double>(b));
    *f34 = static_cast<float>(r * c);
    return m9;
}

/* 0x44AC41 .. 0x44AD1D (states 1, 2, 13, 16 and 30, for a settler of type 9 with graphics job 0x52): the ring of 19 offsets at
   0x66E6EC (signed dx, dy, then a byte at +2 that is not read and the value byte at +3). The cell at (x + dx, y + dy) (the packed
   position; cells of the width 0x6829A8, the cell table at 0x6829A0 with the byte +1 of each 4-byte cell) decides: a cell whose
   byte +1 is at most 8, or whose high nibble is 6, sets the carried value to the entry's value byte; a cell with no high nibble
   bits and a non-zero low nibble in the flag map (0x681E0C) ends the search with the entry's value byte. Without such a cell the
   carried value is stored. The result is stored in the settler's heading byte (+0x44). */
void ScanRingHeading(game::simulation::ObjectBase *settler)
{
    const int32_t x = settler->pos.X();
    const int32_t y = settler->pos.Y();
    const int32_t width = game::map::Landscape::Get().Size();
    uint8_t *cells = game::map::Landscape::Get().Bytes();
    uint8_t *flagMap = game::map::Landscape::Get().LevelBytes();
    const int8_t *ring = game::movement::WalkTables::Spiral();
    uint8_t carried = 0;
    for (uint32_t j = 0; j < 19; ++j) {
        const int8_t *entry = ring + 4 * j;
        const int32_t dx = entry[0];
        const int32_t dy = entry[1];
        const int32_t cell = x + (y + dy) * width + dx;
        const uint8_t cellByte1 = cells[cell * 4 + 1];
        if (cellByte1 <= 8 || (cellByte1 & 0xF0) == 0x60)
            carried = static_cast<uint8_t>(entry[3]);
        const uint8_t flags = flagMap[cell];
        if ((flags & 0xF0) == 0 && (flags & 0x0F) != 0) {
            game::roles::ISettlerRole::MovingOf(settler).heading = static_cast<game::map::Heading>(static_cast<uint8_t>(entry[3]));
            return;
        }
    }
    game::roles::ISettlerRole::MovingOf(settler).heading = static_cast<game::map::Heading>(carried);
}

}

/* 0x44AB80 (thiscall, one argument: the settler; ret 4): virtual slot 10, the logic step (see the header). The jump table of the
   original, state (signed, unsigned compare with 0x1E) to case:
     0: the x87 walk steps (0x44AE79)                     1, 2, 13, 16, 30: the ring scan (0x44AC41)
     4, 21: frame and duration / 2 (0x44ABDA)              5, 22: duration / 2 - 1 (0x44AC11)
     10: walk to the target position (0x44AE26)            14: walk to the object's position (0x44AE31)
     17: the action None and one tick (0x44ABC3)            19: walk to the pile of the building (0x44AF99)
     24: the walk reset and the building's slot 19 (0x44AFF5)  25: one frame less (0x44AD37)
     28, 29: the entity search and the release (0x44AD4C)  others and the states above 30: the trace (0x44B03A)
   Every case but 10, 17 and the default first runs the goal check (ISettlerRole::CheckGoal, the vtable's slot 31). The EH frame
   and the other unrebuilt callees are called at their original addresses. */
void CFreeWorkerRole::LogicStep(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    mover.lastStepTick = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(static_cast<void *>(game::states::game::CStateGame::Current())) + 0x20);
    SetCursor(settler, mover.task->record);

    const int st = static_cast<int>(static_cast<int8_t>(state));
    switch (st) {
    case 0: {                                 /* 0x44AE79: the x87 walk steps */
        if (!CheckGoal(settler))
            return;
        mover.action = static_cast<game::EntityAction>(10);
        float f30 = 0.0f;
        float f34 = 0.0f;
        const int32_t m9 = WalkStepsOfStateZero(stepX, stepY, walkX, walkY, &f30, &f34);
        walkIncrementX = __builtin_bit_cast(uint32_t, f30);
        walkIncrementY = __builtin_bit_cast(uint32_t, f34);
        duration = static_cast<int8_t>(m9);
        settler->RegisterForLogicUpdate(m9 > 0 ? 9 : 1);
        return;
    }

    case 1:
    case 2:
    case 13:
    case 16:
    case 30: {                                /* 0x44AC41: the ring scan (type 9, graphics job 0x52) */
        if (!CheckGoal(settler))
            return;
        mover.action = static_cast<game::EntityAction>(10);
        const uint32_t frameCount = static_cast<uint8_t>(frames);
        settler->RegisterForLogicUpdate(frameCount > 1 ? static_cast<int>(frameCount) - 1 : 1);
        if (settler->type == 9 && mover.gfxJob == 0x52)
            ScanRingHeading(settler);
        return;
    }

    case 4:
    case 21: {                                /* 0x44ABDA: the frame minus one and duration / 2 */
        if (!CheckGoal(settler))
            return;
        mover.action = static_cast<game::EntityAction>(10);
        mover.frame = static_cast<uint8_t>(static_cast<uint8_t>(frames) - 1);
        settler->RegisterForLogicUpdate(static_cast<int>(duration) / 2);
        return;
    }

    case 5:
    case 22: {                                /* 0x44AC11: duration / 2 minus one */
        if (!CheckGoal(settler))
            return;
        mover.action = static_cast<game::EntityAction>(10);
        settler->RegisterForLogicUpdate(static_cast<int>(duration) / 2 - 1);
        return;
    }

    case 10: {                                /* 0x44AE26: walk to the target position (no goal check) */
        mover.frame = 1;
        StartWalkThenBaseStep(this, settler, static_cast<int>(targetPos), 0);
        return;
    }

    case 14: {                                /* 0x44AE31: walk to the target object's position */
        if (!CheckGoal(settler))
            return;
        mover.frame = 0;
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[targetId];
        StartWalkThenBaseStep(this, settler, ObjectPoint48(obj), 0);
        return;
    }

    case 17: {                                /* 0x44ABC3: the action None, one tick (no goal check) */
        mover.action = game::EntityAction::None;
        settler->RegisterForLogicUpdate(1);
        return;
    }

    case 19: {                                /* 0x44AF99: the building's slot 14 gives the pile, which the settler walks to */
        if (!CheckGoal(settler))
            return;
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[targetId];
        void *role = static_cast<game::simulation::CBuilding *>(obj)->role;
        const uint32_t pileId = ((uint32_t (CC_THISCALL *)(void *, unsigned))VFUNC(role, 14))(role, static_cast<unsigned>(byte2C));
        game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[pileId];
        StartWalkThenBaseStep(this, settler, static_cast<int>(pile->pos), 0x1000);
        return;
    }

    case 24: {                                /* 0x44AFF5: reset the walk, then the building's slot 19 with (object, id) */
        if (!CheckGoal(settler))
            return;
        walkX = 0.0f;
        walkY = 0.0f;
        targetPos = game::map::MapPosition(0);
        byte2D = 0;
        mover.action = static_cast<game::EntityAction>(10);
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[targetId];
        void *role = static_cast<game::simulation::CBuilding *>(obj)->role;
        ((void (CC_THISCALL *)(void *, void *, unsigned))VFUNC(role, 19))(role, obj, static_cast<unsigned>(settler->id));
        return;
    }

    case 25: {                                /* 0x44AD37: the frame minus one (no flag) */
        if (!CheckGoal(settler))
            return;
        RegisterFrameMinusOne(settler, static_cast<uint8_t>(frames));
        return;
    }

    case 28:
    case 29: {                                /* 0x44AD4C: the search 0x44B460 against taskObjectId */
        if (!CheckGoal(settler))
            return;
        const uint16_t word22Value = taskObjectId;
        const uint32_t found = GoalTable::OffsetObjectId(settler, 0u);
        if (found == word22Value) {
            byte2D = 1;
            RegisterFrameMinusOne(settler, static_cast<uint8_t>(frames));
            return;
        }
        const game::RaceKind race = settler->Race();
        S4R_Trace(FREE_WORKER_TEXT_ENTITY_DIFFERS, static_cast<unsigned>(settler->type), static_cast<unsigned>(race),
                  static_cast<unsigned>(word22Value));
        uint8_t *entry = game::roles::GoalTable::Entry(race, settler->type);
        SetTarget(settler, ObjectPoint48(game::simulation::CObjectList::Instance()[targetId]));
        /* the word is pushed first, as the second argument of the goal slot; the lookup 0x4742F0 pops only its own two */
        game::roles::GoalTable::Send(settler, race, game::roles::GoalTable::Word(entry, 0));
        return;
    }

    default:                                  /* 0x44B03A: the unknown task trace */
        S4R_Trace(FREE_WORKER_TEXT_UNKNOWN_TASK);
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

/* 0x44A190 (cdecl, the text and the settler; ret 0) */
void CC_CDECL S4R_CFreeWorkerRole_LogNotRegistered(const char *text, game::simulation::ObjectBase *settler)
{
    game::roles::settlers::LogNotRegistered(text, settler);
    S4R_NO_TAIL_JUMP();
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

CC_THISCALL void S4R_CFreeWorkerRole_LogicStep(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicStep(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::settlers::CFreeWorkerRole *S4R_CFreeWorkerRole_Construct(game::roles::settlers::CFreeWorkerRole *self)
{
    return self->Construct();
}

/* the hook entry of ConstructForLoad (0x44A240: thiscall, one stack argument, the stream; ret 4; returns this) */
CC_THISCALL game::roles::settlers::CFreeWorkerRole *S4R_CFreeWorkerRole_ConstructForLoad(game::roles::settlers::CFreeWorkerRole *self, void *stream)
{
    game::roles::settlers::CFreeWorkerRole *const result = self->ConstructForLoad(*static_cast<msvc6::IStream *>(stream));
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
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
