/**
 * @file CDonkeyRole.cpp
 * @brief CDonkeyRole (RTTI)
 * @details
 *   `src/game/roles/settlers/CDonkeyRole.cpp` (class CDonkeyRole, vtable 0x5C6D18, role id 0x14 = DONKEY)
 *   the donkey role, partly rebuilt. Rebuilt and hooked: Construct (0x448050, the factory's type 0x14: the base constructor, the vtable, the fields zeroed; the bytes past the struct written as raw offsets), GlobalValue (0x4480D0, slot 0), RoleId (0x4480B0, slot 18), IsIdle (0x4480C0), and 0x448580, 0x448670, 0x448820, 0x448590, and the target setter 0x449050 (SetTargetPos, not in a vtable; the catapult mixin's slot 4 calls it for role id 0x14). Also the load constructor (0x448110). Original: the dump (0x4482F0, slot 1), the deleting destructor (0x4480E0, slot 2), the load constructor (0x448110), the step after a release (0x448A90, slot 9), the logic step (0x448850, slot 10), the job step (0x4486A0, slot 7), the handler (0x449490, slot 14), the check of slot 17 (0x4485E0). Slot 33 (0x4493D0, Slot33) is rebuilt. Checked: checkrets 2127 hooks, 0 mismatches; seed traces identical with the constructor hook on and off for romans1, vikings1, mayans1 (6/6 each, fast start).
 */

/* CDonkeyRole.cpp - CDonkeyRole (CDonkeyRole.hpp), partial: 0x448050, 0x4480D0, 0x4480B0, 0x4480C0, 0x448580, 0x448670, 0x448820,
   0x448590, 0x449050, 0x448A90 (QueueStep, slot 9) and 0x4485E0 (CheckTarget, slot 17). Also the helpers 0x448AC0 (CarriedCount),
   0x448B90 (TakeCarried), 0x449190 (ReturnTargetToPrev),
   0x448640 (WakeTarget), 0x448EA0 (SetField38), 0x449800 (ResetSwapState), 0x448D50 (DropCargo) and 0x448F20 (CleanupJob), called
   directly by the rebuilt code (their raw calls are gone). Not rebuilt yet: the dump (0x4482F0, slot 1),
   the logic step (0x448850, slot 10), the job step (0x4486A0, slot 7), the handler (0x449490,
   slot 14), slot 33 (0x4493D0). The task-end check 0x449370 (TaskEndCheck) is rebuilt.
   Rebuilt, not hooked yet: the field getters 0x448DD0 (ReturnField34) and 0x448EB0 (ReturnField38). */
#include "game/map/TileRecord.hpp"
#include "game/tasks/KeyPairList.hpp"
#include "game/objects/CPile.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "game/net/CNetGame.hpp"
#include "util/Traces.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/settlers/CDonkeyRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/CGameType.hpp"
#include "game/EntityAction.hpp"
#include "game/map/MapPosition.hpp"
#include "game/tasks/TaskOwnerFields.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "engine/IEventEngine.hpp"
#include "game/info/CVehicleLoadInfo.hpp"
#include "game/map/CellIndex.hpp"
#include "game/tasks/ObjectTaskDispatch.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/objects/CVehicle.hpp"

using game::simulation::ObjectFlags;

/* the goal word of the donkey's check (slot 17) */
#define DONKEY_GOAL_WORD      0xA2

/* the role id of the donkey (the value of slot 18) */

/* the state of a donkey that walks (the state byte at +0x04 that WalkAdvance tests) */
#define DONKEY_STATE_WALK     0x20

/* the global of slot 0 (the owner is not known) */

/* operator delete (cdecl, one argument: the block) */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

/* the ISettlerRole vtable that the base destructor body stores (0x448100 in the original) */

/* original functions still called */

namespace game {
namespace roles {
namespace settlers {

/* 0x448110 (thiscall, one stack argument: the stream; ret 4; returns this): the load constructor (see the header). The reads are
   the original's in order: the byte +0x2C as a short; the bools +0x2D, +0x2E, +0x2F; the ints +0x30, +0x34, +0x38, +0x3C, +0x40, +0x44;
   the short +0x48; the unsigned shorts +0x4A and +0x4C; then the entries: first, +4 and the field +0x50 for entry 0, then first, +4 and
   entry 0's +8 (+0x5C) for entry 1. The version check throws after the base load and the vtable. */
CDonkeyRole *CDonkeyRole::ConstructForLoad(io::stream::TextReader &stream)
{
    auto readInt = [&stream]() {
        int value = 0;
        stream >> (&value);
        return value;
    };
    auto readShort = [&stream]() {
        short value = 0;
        stream >> (&value);
        return static_cast<uint8_t>(value);
    };
    auto readFlag = [&stream]() {
        bool value = false;
        stream >> (&value);
        return static_cast<uint8_t>(value ? 1 : 0);
    };

    ISettlerRole::Load(stream);
    carryTakenTotal = 0;
    carryAddedTotal = 0;
    swapPositionSource = 0;
    taskEndPending = 0;

    unsigned version = 0;
    stream >> (&version);
    if (version < 1 || version > 5)
        game::persistence::ThrowInvalidEntityVersion();

    byte2C = readShort();
    byte2D = readFlag();
    byte2E = readFlag();
    byte2F = readFlag();
    donkeyId = static_cast<uint32_t>(readInt());
    firstTargetId = readInt();
    secondTargetId = readInt();
    releaseObjectId = readInt();
    taskState = readInt();
    field44 = static_cast<uint32_t>(readInt());
    byte48 = readShort();
    stream >> (&word4A);
    stream >> (&word4C);
    entries[0].first = static_cast<uint32_t>(readInt());
    entries[0].field04 = static_cast<uint32_t>(readInt());
    firstCarryKind = static_cast<uint32_t>(readInt());
    entries[1].first = static_cast<uint32_t>(readInt());
    entries[1].field04 = static_cast<uint32_t>(readInt());
    entries[0].field08 = static_cast<uint32_t>(readInt());
    if (version >= 2)
        entries[1].byte08 = readFlag();
    if (version >= 3)
        carryTakenTotal = static_cast<uint32_t>(readInt());
    if (version >= 4)
        swapPositionSource = static_cast<uint32_t>(readInt());
    if (version == 5)
        taskEndPending = readFlag();

    return this;
}

/* 0x448050 (thiscall, no arguments; ret 0; returns this) */
CDonkeyRole *CDonkeyRole::Construct()
{
    game::roles::ISettlerRole::Construct();
    releaseObjectId = 0;
    field44 = 0;
    entries[1].byte08 = 0;
    carryTakenTotal = 0;
    carryAddedTotal = 0;
    swapPositionSource = 0;
    taskEndPending = 0;
    byte2C = 0;
    firstCarryKind = 0;
    entries[0].first = 0;
    entries[0].field08 = 0;
    entries[1].first = 0;
    secondTargetId = 0;
    firstTargetId = 0;
    word4C = 0;
    word4A = 0;
    taskState = 0;
    byte2E = 0;
    byte2F = 0;
    return this;
}

/* 0x4480D0 (thiscall, no arguments; ret 0) */
int CDonkeyRole::GlobalValue()
{
    return CDonkeyRole::StoredValue();
}

/* 0x4480B0 (thiscall, no arguments; ret 0) */
int CDonkeyRole::RoleId()
{
    return static_cast<int>(game::roles::SettlerRoleId::DONKEY);
}

/* 0x4480C0 (thiscall, no arguments; ret 0) */
int CDonkeyRole::IsIdle()
{
    return taskState == 0 ? 1 : 0;
}

/* 0x448580 (thiscall, one argument: the settler; ret 4) */
void CDonkeyRole::Unlink(game::simulation::ObjectBase *settler)
{
    settler->Reregister();
}

/* 0x448670 (thiscall, one argument: the settler; ret 4). The this pointer is not read (the original overwrites ecx with the
   argument before the first use). */
void *CDonkeyRole::MakeWalker(game::simulation::ObjectBase *settler)
{
    unsigned player = settler->Player();
    void *walker = S4R_CWalking_Create(0, (int)player);
    static_cast<game::movement::CWalking *>(walker)->SetPosition(-1, 0); /* slot 2 (0x523A20), a direct call */
    return walker;
}

/* 0x448820 (thiscall, one argument: the settler; ret 4). Only in the walk state (0x20); the settler's byte at +0x24 is a
   field of the settler's own object (beyond ObjectBase's 0x24 bytes), so it is addressed as a byte. */
void CDonkeyRole::WalkAdvance(game::simulation::ObjectBase *settler)
{
    if (state != DONKEY_STATE_WALK)
        return;
    uint8_t &walkByte = MovingOf(settler).frame;
    walkByte = (uint8_t)(walkByte + (uint8_t)elapsedTicks);
    if (walkByte >= (uint8_t)frames)
        walkByte = 0;
}

/* 0x448590 (thiscall, one argument: the settler; ret 4). The settler's flags keep the bits of 0xFFFCDDFF and get 0x4000. */
void CDonkeyRole::Assign(game::simulation::ObjectBase *settler)
{
    donkeyId = settler->id;
    settler->Reregister();
    settler->RemoveFlag(ObjectFlags::Selected | ObjectFlags::Selectable | ObjectFlags::Bit16 | ObjectFlags::Bit17);
    settler->AddFlag(ObjectFlags::SelectableAux);
    firstTargetId = 0;
    secondTargetId = 0;
    taskState = 0;
}

/* 0x449110 (thiscall, two arguments: the position, the flags; ret 8). Does nothing when the position or donkeyId is zero. The
   target is the object of donkeyId when it is of kind 1, else none. The walk goes to the position (MovingEntity::WalkTo with
   the flags), then the role's state (byte +4) becomes 6, the target's action (byte +0x46) becomes Walk (5), and the role's
   slot 4 (BaseStep) runs with the target. As in SetTargetPos, the target is not tested again: a none target gets the walk
   and the action write at a null address (a crash, kept). */
void CDonkeyRole::StartWalk(int pos, int flags)
{
    if (pos == 0 || donkeyId == 0) {
        return;
    }
    game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[donkeyId];
    if (target != nullptr && target->kind != game::simulation::ObjectKind::Settler) {
        target = nullptr;
    }
    reinterpret_cast<game::simulation::MovingEntity *>(target)->WalkTo(pos, flags);
    state = 6;
    reinterpret_cast<game::simulation::MovingEntity *>(target)->action = game::EntityAction::Walk;
    BaseStep(target);
}

/* 0x4490A0 (thiscall, two arguments: the position, the id; ret 8). See CDonkeyRole.hpp. The goal is sent by GoalTable::Send (the
   original's lookup with the race and the word 0xED, then the settler's virtual slot 28 with the result and the word), the logic
   step is LogicStep (virtual slot 10), then StartWalk with flags 0. Bug of the original fixed: it read the race of a missing
   target; here nothing happens then. */
void CDonkeyRole::AssignWalk(uint32_t pos, uint32_t id)
{
    game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[donkeyId];
    if (target != nullptr && target->kind != game::simulation::ObjectKind::Settler) {
        target = nullptr;
    }
    if (target == nullptr)
        return;
    game::roles::GoalTable::Send(target, target->Race(), static_cast<uint16_t>(0xED));
    LogicStep(target);
    StartWalk(static_cast<int>(pos), 0);
    taskState = 5;
    releaseObjectId = static_cast<int>(id);
}

/* 0x449050 (thiscall, one argument: a position; ret 4). Does nothing while the word at +0x4C is zero. The target is the
   object of donkeyId when it is of kind 1, else none; the position is stored at +0x18; while the byte at +0x2F is set the
   target walks to the position (MovingEntity::WalkTo, flags 0) and runs BaseStep on it. Bug of the original fixed: it walked
   a target of none. */
void CDonkeyRole::SetTargetPos(uint32_t pos)
{
    if (word4C == 0) {
        return;
    }
    game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[donkeyId];
    if (target != nullptr && target->kind != game::simulation::ObjectKind::Settler) {
        target = nullptr;
    }
    targetPos = game::map::MapPosition(static_cast<int>(pos));
    if (byte2F != 0 && target != nullptr) {
        reinterpret_cast<game::simulation::MovingEntity *>(target)->WalkTo(static_cast<int>(pos), 0);
        BaseStep(target);
    }
}

/* 0x448D00 (thiscall, no arguments; ret 0; returns a bool): true when the first dword of one of the two 12-byte entries of
   the table at +0x54 is not zero. */
bool CDonkeyRole::HasTableEntry()
{
    for (int i = 0; i < 2; ++i) {
        if (entries[i].first != 0) {
            return true;
        }
    }
    return false;
}

/* 0x448DD0 (thiscall, no arguments; ret 0): returns the dword at +0x34 (firstTargetId) */
int CDonkeyRole::ReturnField34()
{
    return firstTargetId;
}

/* 0x448EB0 (thiscall, no arguments; ret 0): returns the dword at +0x38 (secondTargetId) */
int CDonkeyRole::ReturnField38()
{
    return secondTargetId;
}

namespace {

/* the object of an id (the shared table at 0x738A4C) when it is a building (kind 8, the original's test of byte +0xA), else null */
game::simulation::ObjectBase *BuildingOf(uint32_t id)
{
    game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    if (object == nullptr || object->kind != game::simulation::ObjectKind::Building)
        return nullptr;
    return object;
}

/* the dword at +0x58 of a building: the object that 0x43D230 and 0x43CFC0 run on. A null building reads address 0x58 (the original's fault) */
void *Owner58(game::simulation::ObjectBase *building)
{
    return reinterpret_cast<game::simulation::CBuilding *>(building)->role;
}

/* the dword at +0x4C of a building (a walk position). A null building reads address 0x4C (the original's fault) */
uint32_t Position4C(game::simulation::ObjectBase *building)
{
    return static_cast<uint32_t>(static_cast<game::simulation::CBuilding *>(building)->point4C);
}

/* the settler of an id: the object of the id when it is a settler (kind 1, the original's test of byte +0xA), else null */
game::simulation::ObjectBase *TargetSettler(uint32_t id)
{
    game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    if (object != nullptr && object->kind != game::simulation::ObjectKind::Settler)
        return nullptr;
    return object;
}

/* the dword at +0 of the 20-byte record that the tile word of a cell selects (the tile words at 0x681DFC, the records at 0x9040FC);
   its high word is the object index of the cell */
uint32_t CellRecordDword(uint32_t cell)
{
    const uint32_t tile = game::map::Landscape::Get().TileIds()[cell];
    return game::map::TileRecord::At(tile).SectorDword();
}

/* 0x43D230 (thiscall, two stack arguments: the target id, the value; ret 8), called on the building's +0x58 object with the value 2 */
void CallTask43D230(void *owner, uint32_t id)
{
    game::tasks::KeyPairRemove(owner, id, 2u);
}

}

/* 0x448DE0 (thiscall, no arguments; ret 0). See CDonkeyRole.hpp. The order of the calls and of the field writes is the original's. */
void CDonkeyRole::ReleaseTarget34()
{
    if (byte2F != 0 && firstTargetId != 0)
        CallTask43D230(Owner58(BuildingOf(static_cast<uint32_t>(firstTargetId))), donkeyId);
    firstTargetId = 0;

    const uint32_t oldSecondTargetId = static_cast<uint32_t>(secondTargetId);   /* read after the call above, as the original does */
    if (oldSecondTargetId != 0) {
        game::simulation::ObjectBase *building = BuildingOf(oldSecondTargetId);
        if (building != nullptr) {
            secondTargetId = 0;
            firstTargetId = static_cast<int>(oldSecondTargetId);
            /* 0x43CFC0 is KeyPairAdd; it loads the flag as a byte, so the zero-extended byte +0x68 (entries[1].byte08) is enough */
            game::tasks::KeyPairAdd(Owner58(building), donkeyId, 2u, static_cast<uint32_t>(entries[1].byte08));
            StartWalk(static_cast<int>(Position4C(BuildingOf(static_cast<uint32_t>(firstTargetId)))), 0);
            return;
        }
    }
    TaskEndCheck();
    ReturnTargetToPrev();
    game::tasks::SetOwnerValue(this, 0);
}

/* 0x448EC0 (thiscall, no arguments; ret 0). See CDonkeyRole.hpp. */
void CDonkeyRole::ReleaseTarget38()
{
    const uint32_t oldSecondTargetId = static_cast<uint32_t>(secondTargetId);
    secondTargetId = 0;
    if (byte2E != 0)
        CallTask43D230(Owner58(BuildingOf(oldSecondTargetId)), donkeyId);
    if (ReturnField34() == 0) {
        game::tasks::SetOwnerValue(this, 0);
        ReturnTargetToPrev();
    }
}

/* 0x449240 (thiscall, no arguments; ret 0). See CDonkeyRole.hpp. */
void CDonkeyRole::SwapTargets()
{
    game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[donkeyId];
    if (target == nullptr || target->kind != game::simulation::ObjectKind::Settler)
        return;

    uint32_t position = static_cast<uint32_t>(prevPos);
    if (swapPositionSource == 1) {
        if (secondTargetId != 0)
            position = Position4C(BuildingOf(static_cast<uint32_t>(secondTargetId)));
    } else if (swapPositionSource == 2) {
        if (firstTargetId != 0)
            position = Position4C(BuildingOf(static_cast<uint32_t>(firstTargetId)));
    }
    reinterpret_cast<game::simulation::MovingEntity *>(target)->WalkTo(static_cast<int>(position), 0);

    const int previousFirstTargetId = firstTargetId;
    firstTargetId = secondTargetId;
    secondTargetId = previousFirstTargetId;
    ResetSwapState();
    taskEndPending = 1;
}

/* 0x449190 (thiscall, no arguments; ret 0). The original leaves in eax the value of its last call (BaseStep on the walk path,
   the words of the table compare otherwise); this port does not reproduce it. The direct callers checked: 0x448A27, 0x448E88,
   0x448F0B, 0x44951E and 0x44872D overwrite eax or return void; 0x440763 and 0x44082C (in 0x440620) pass it on, and the only caller
   of 0x440620 (0x43ED4E) overwrites al and returns void. Higher callers of the other pass-through chains were not all checked. */
void CDonkeyRole::ReturnTargetToPrev()
{
    if (donkeyId == 0)
        return;
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint32_t prevRecord = CellRecordDword(game::map::PositionIndex(game::map::MapPosition(prevPos), width).value);
    game::simulation::ObjectBase *target = TargetSettler(donkeyId);
    const uint32_t targetRecord = CellRecordDword(target->CellIndex());
    if (((prevRecord ^ targetRecord) & 0xFFFF0000u) != 0)
        return;
    TaskEndCheck();
    MovingOf(target).frame = 1;
    MovingOf(target).WalkTo(prevPos, 0);
    state = 6;
    MovingOf(target).action = game::EntityAction::Walk;
    BaseStep(target);
    taskEndPending = 1;
}

/* 0x448640 (thiscall, no arguments; ret 0). The original leaves in eax the eax of RegisterForLogicUpdate (0x470C70, which ends
   with the scheduler's result in eax), or 0 without a target; not reproduced (see the report). */
void CDonkeyRole::WakeTarget()
{
    if (donkeyId == 0)
        return;
    TargetSettler(donkeyId)->RegisterForLogicUpdate(1);
}

/* 0x448EA0 (thiscall, one argument: the id; ret 4). The original leaves the argument in eax; not reproduced. */
void CDonkeyRole::SetField38(uint32_t value)
{
    secondTargetId = static_cast<int>(value);
}

/* 0x449800 (thiscall, no arguments; ret 0; eax is zero at the ret, not reproduced). */
void CDonkeyRole::ResetSwapState()
{
    entries[1].byte08 = 0;
    swapPositionSource = 0;
}

/* 0x449790 (thiscall, one stack argument: the flag byte; ret 4). See the header. eax is not reproduced. */
void CDonkeyRole::SetTaskFlag(uint8_t flag)
{
    game::simulation::ObjectBase *target = TargetSettler(donkeyId);
    if (target == nullptr)
        return;
    if (flag == 0) {
        swapPositionSource = 0;
    } else {
        target->RemoveFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
        if (swapPositionSource == 0 || swapPositionSource == 2)
            swapPositionSource = 1;
        else if (swapPositionSource == 1)
            swapPositionSource = 2;
    }
    entries[1].byte08 = flag;
}

namespace {

/* the key of carry record k: +0x50 for record 0 (firstCarryKind), +0x5C for record 1 (the same dword as entries[0].field08); the count
   of record k is entries[k].first (+0x54 and +0x60) */
uint32_t &CarryKey(game::roles::settlers::CDonkeyRole &role, int k)
{
    return (k == 0) ? role.firstCarryKind : role.entries[0].field08;
}

}

/* 0x448AC0 (thiscall, one argument: the kind; ret 4; returns the count). See CDonkeyRole.hpp. */
int CDonkeyRole::CarriedCount(int kind)
{
    uint32_t sum = 0;
    for (int k = 0; k < 2; ++k) {
        if (CarryKey(*this, k) == static_cast<uint32_t>(kind))
            sum += entries[k].first;
    }
    return static_cast<int>(sum);
}

/* 0x448C10 (thiscall, one argument: the kind; ret 4; returns bool). See CDonkeyRole.hpp. The name is a guess. The record key is
   CarryKey (+0x50, +0x5C) and the count is entries[k].first (+0x54, +0x60). */
bool CDonkeyRole::CanAcceptKind(int32_t kind)
{
    for (int k = 0; k < 2; ++k) {
        if (CarryKey(*this, k) == 0)
            return true;
        if (CarryKey(*this, k) == static_cast<uint32_t>(kind) && static_cast<int32_t>(8u - entries[k].first) > 0)
            return true;
    }
    return false;
}

/* 0x448C50 (thiscall, one argument: the kind; ret 4; returns int). See CDonkeyRole.hpp. The name is a guess. */
int CDonkeyRole::KindFreeCapacity(int32_t kind)
{
    int32_t total = 0;
    for (int k = 0; k < 2; ++k) {
        if (CarryKey(*this, k) == static_cast<uint32_t>(kind)) {
            const int32_t room = static_cast<int32_t>(8u - entries[k].first);
            if (room > 0)
                total += room;
        }
    }
    return total;
}

/* 0x448C90 (thiscall, no arguments; ret 0; returns int). See CDonkeyRole.hpp. The name is a guess. */
int CDonkeyRole::EmptyRecordCapacity()
{
    int total = 0;
    for (int k = 0; k < 2; ++k) {
        if (CarryKey(*this, k) == 0)
            total += 8;
    }
    return total;
}

/* 0x448CB0 (thiscall, no arguments; ret 0; returns bool). See CDonkeyRole.hpp. The name is a guess. The byte +0x68 (entries[1].byte08)
   picks the test: set, the counts are summed in order; clear, every record needs a key and 8 - count not positive. */
bool CDonkeyRole::IsLoadFull()
{
    if (entries[1].byte08 != 0) {
        int32_t total = 0;
        for (int k = 0; k < 2; ++k) {
            total += static_cast<int32_t>(entries[k].first);
            if (total >= 0x10)
                return true;
        }
        return false;
    }
    for (int k = 0; k < 2; ++k) {
        if (CarryKey(*this, k) == 0)
            return false;
        if (static_cast<int32_t>(8u - entries[k].first) > 0)
            return false;
    }
    return true;
}

/* 0x448B90 (thiscall, two arguments: the kind, the amount; ret 8; returns the amount left, in eax). See CDonkeyRole.hpp. The
   original reads the target's flags with no test (bug of the original fixed: a missing target is skipped). */
int CDonkeyRole::TakeCarried(int kind, int amount)
{
    if (amount < 0)
        return 0;
    int left = amount;
    for (int k = 0; k < 2; ++k) {
        if (CarryKey(*this, k) != static_cast<uint32_t>(kind))
            continue;
        const int count = static_cast<int>(entries[k].first);
        const int taken = (count < left) ? count : left;
        const int rest = count - taken;
        entries[k].first = static_cast<uint32_t>(rest);
        if (rest == 0)
            CarryKey(*this, k) = 0;
        carryTakenTotal += static_cast<uint32_t>(taken);
        left -= taken;
    }

    game::simulation::ObjectBase *target = TargetSettler(donkeyId);
    if (target != nullptr && target->HasFlag(ObjectFlags::Selected | ObjectFlags::SelectedAux))
        Slot33(1);
    return left;
}

/* 0x448AE0 (thiscall, two arguments: the kind, the amount; ret 8; returns the amount left). See CDonkeyRole.hpp. The original reads the
   target's flags with no test (bug of the original fixed: a missing target is skipped). */
int32_t CDonkeyRole::AddCarried(int32_t kind, int32_t amount)
{
    int32_t left = amount;
    for (int k = 0; k < 2; ++k) {
        if (CarryKey(*this, k) != static_cast<uint32_t>(kind))
            continue;
        const int32_t count = static_cast<int32_t>(entries[k].first);
        const int32_t room = 8 - count;
        if (room == 0)
            continue;
        const int32_t take = (room < left) ? room : left;
        entries[k].first = static_cast<uint32_t>(count + take);
        left -= take;
    }
    for (int k = 0; k < 2 && left != 0; ++k) {
        if (CarryKey(*this, k) != 0)
            continue;
        const int32_t take = (left > 8) ? 8 : left;
        entries[k].first = static_cast<uint32_t>(static_cast<int32_t>(entries[k].first) + take);
        CarryKey(*this, k) = static_cast<uint32_t>(kind);
        carryAddedTotal = static_cast<uint32_t>(static_cast<int32_t>(carryAddedTotal) + take);
        left -= take;
    }

    game::simulation::ObjectBase *target = TargetSettler(donkeyId);
    if (target != nullptr && target->HasFlag(ObjectFlags::Selected | ObjectFlags::SelectedAux))
        Slot33(1);
    return left;
}

/* 0x448D20 (thiscall, one argument: the kind; ret 4; returns bool). See CDonkeyRole.hpp. */
bool CDonkeyRole::HasCarried(int32_t kind)
{
    for (int k = 0; k < 2; ++k) {
        if (static_cast<int32_t>(entries[k].first) > 0 && CarryKey(*this, k) == static_cast<uint32_t>(kind))
            return true;
    }
    return false;
}

/* 0x449160 (thiscall, no arguments; ret 0; returns the player of the target). See CDonkeyRole.hpp. The whole eax is compared by the
   trading building, so the player is returned as a full dword. */
uint32_t CDonkeyRole::TargetPlayer()
{
    game::simulation::ObjectBase *target = TargetSettler(donkeyId);
    if (target == nullptr)
        return 0u;
    return static_cast<uint32_t>(target->Player());
}

/* 0x448D50 (thiscall, one argument: the settler; ret 4). See CDonkeyRole.hpp. The kinds are counted with a signed loop; a batch is
   the count itself when it is not above eight (signed), else eight. The settler's position is read again for every batch, as the
   original does. The original leaves the settler in eax; not reproduced. */
void CDonkeyRole::DropCargo(game::simulation::ObjectBase *settler)
{
    for (int kind = 0; kind < 0x2B; ++kind) {
        int remaining = CarriedCount(kind);
        while (remaining != 0) {
            const int batch = (remaining <= game::simulation::CPile::kCapacity) ? remaining : game::simulation::CPile::kCapacity;
            const game::map::MapPosition pos = settler->pos;
            game::simulation::CPileManager::Instance()->DepositNear(pos.X(), pos.Y(), kind, batch);
            TakeCarried(kind, batch);
            remaining -= batch;
        }
    }
    settler->RemoveFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
}

/* 0x448F20 (thiscall, no arguments; ret 0). See CDonkeyRole.hpp. The eax left at the ret is not reproduced (the callers
   0x4487C0, 0x4488CE and 0x4488DF overwrite it or return void). */
void CDonkeyRole::CleanupJob()
{
    carryTakenTotal = 0;
    if (byte2E != 0) {
        if (secondTargetId != 0) {
            game::simulation::ObjectBase *building = BuildingOf(static_cast<uint32_t>(secondTargetId));
            if (building != nullptr)
                game::tasks::DispatchTaskKindA(Owner58(building), donkeyId, 2u);
        }
        if (byte2D != 0 && byte48 == 0) {
            game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[word4A];
            byte48 = static_cast<uint8_t>(pile->EntitySlot15());
            /* the pile of word +0x4A is read again after the slot 15 call, as the original does */
            pile = game::simulation::CObjectList::Instance()[word4A];
            static_cast<game::simulation::CPile *>(pile)->QueueStep(static_cast<int>(donkeyId));
            word4A = 0;
            ReleaseStep(TargetSettler(donkeyId));
        }
    }
    if (byte2F != 0) {
        if (firstTargetId != 0) {
            game::simulation::ObjectBase *building = BuildingOf(static_cast<uint32_t>(firstTargetId));
            if (building != nullptr)
                game::tasks::DispatchTaskKindA(Owner58(building), donkeyId, 2u);
        }
        if (secondTargetId != 0) {
            game::simulation::ObjectBase *building = BuildingOf(static_cast<uint32_t>(secondTargetId));
            if (building != nullptr)
                game::tasks::DispatchTaskKindB(Owner58(building), donkeyId, 2u);
        }
    }
    if (releaseObjectId > 0) {
        game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[static_cast<uint32_t>(releaseObjectId)];
        if (object == nullptr) {
            releaseObjectId = 0;
            return;
        }
        const uint8_t kind = static_cast<uint8_t>(object->kind);
        if (kind != 4 && kind != 2) {
            releaseObjectId = 0;
            return;
        }
        /* CBuilding::ReleaseSettler (0x462AE0) runs on the object for kinds 2 and 4 too: the original does not test the type */
        reinterpret_cast<game::simulation::CBuilding *>(object)->ReleaseSettler(donkeyId);
        releaseObjectId = 0;
    }
    if (taskEndPending != 0) {
        taskEndPending = 0;
        TaskEndCheck();
    }
}

/* 0x449370 (thiscall, no arguments; ret 0; returns false: the original's al is zero on every path): the task-end check (see
   CDonkeyRole.hpp). The target is taken when it is a settler (kind 1), else none. Bug of the original kept: the target is read
   for Race and word without a null test, so a missing target faults in the original as it does here. */
bool CDonkeyRole::TaskEndCheck()
{
    if (donkeyId == 0)
        return false;
    game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[donkeyId];
    if (target != nullptr && target->kind != game::simulation::ObjectKind::Settler)
        target = nullptr;
    if (HasTableEntry())
        DropCargo(target);
    game::roles::GoalTable::Send(target, target->Race(), target->type);
    return false;
}

/* 0x448A90 (thiscall, one argument: the settler; ret 4; virtual slot 9). Same walk of the task list as the carrier's QueueStep. */
void CDonkeyRole::QueueStep(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    mover.task = mover.task->next;
    if (mover.task != mover.taskList->sentinel) {
        LogicStep(settler);
    } else {
        TaskEndCheck();
    }
}

/* 0x4485E0 (thiscall, one argument, not read; ret 4; virtual slot 17). Every exit returns 0. The original reads the target's kind
   nibble and calls the target's slot 28 through GoalTable::Send; when the target is not a settler the original still reads its byte
   +0x20 at address 0x20 (a crash), and this port does the same. */
int32_t CDonkeyRole::CheckTarget(int32_t)
{
    if (!HasTableEntry()) {
        return 0;
    }
    if (donkeyId == 0) {
        return 0;
    }
    if (state == DONKEY_STATE_WALK) {
        return 0;
    }
    game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[donkeyId];
    if (target != nullptr && target->kind != game::simulation::ObjectKind::Settler) {
        target = nullptr;
    }
    if (target == nullptr) /* bug of the original fixed: a null target was read at +0x20 */
        return 0;
    game::roles::GoalTable::Send(target, target->Race(), DONKEY_GOAL_WORD);
    return 0;
}

/* 0x4486A0 (thiscall, one argument: the settler; ret 4; virtual slot 7): the job step. The settler's selection bits (0x600)
   run the role's slot 33 with 1 first. The state switch: 6 is the base step (the settler's step byte +0x45 cleared), 21 and 22
   the release step, 23 hands the object of word +0x4C the byte +0x48 and the dword +0x44 (its slot 33) and the settler's id (its
   slot 16), clears word +0x4C and the dword +0x44, then TaskEndCheck and ReturnTargetToPrev run and SetOwnerValue(0); 32 registers the
   half of the duration (or runs DropCargo and then the release step when the half is not reached). Then the byte +0x2C follows the state. */
void CDonkeyRole::JobStep(game::simulation::ObjectBase *settler)
{
    if (settler->HasFlag(game::simulation::ObjectFlags::Selected) || settler->HasFlag(game::simulation::ObjectFlags::SelectedAux))
        Slot33(1);

    int st = (int)(int8_t)state;
    if ((unsigned)(st - 6) > 0x1A) {                               /* 0x44878B: the default of the job step */
        S4R_Trace("LogicUpdateJob Donkey - unknown task %u", st);
    } else {
        switch (st) {
        case 6:                                                    /* 0x4486DA */
            MovingOf(settler).stepRemaining = 0;
            BaseStep(settler);
            break;

        case 21:                                                   /* 0x448781 */
        case 22:                                                   /* 0x44873D */
            ReleaseStep(settler);
            break;

        case 23: {                                                 /* 0x4486EB */
            game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[word4C];
            static_cast<game::simulation::CVehicle *>(obj)->VirtualSlot33(byte48, field44);
            obj->CallNotifyObjectReleased((int)settler->id);
            word4C = 0;
            field44 = 0;
            TaskEndCheck();
            ReturnTargetToPrev();
            game::tasks::SetOwnerValue(this, 0);
            break;
        }

        case 32: {                                                 /* 0x448747 */
            int half = (uint8_t)frames >> 1;
            duration = (int8_t)(duration - half);
            if ((int)duration >= half) {
                DropCargo(settler);
                settler->RegisterForLogicUpdate(half - 1);
            } else {                                               /* 0x448770 */
                if (secondTargetId != 0) {
                    firstTargetId = secondTargetId;
                    secondTargetId = 0;
                }
                ReleaseStep(settler);
            }
            break;
        }

        default:                                               /* 0x44878B: the other states of the table */
            S4R_Trace("LogicUpdateJob Donkey - unknown task %u", st);
break;
        }
    }

    /* 0x448799: the byte +0x2C follows the state; a job that ends with the state 6 is cleaned up by CleanupJob first */
    uint8_t old = byte2C;
    if ((int)(int8_t)state != (int)old && (releaseObjectId != 0 || taskEndPending != 0) && old == 6)
        CleanupJob();
    byte2C = (uint8_t)state;
}

/* 0x448850 (thiscall, one argument: the settler; ret 4; virtual slot 10): the logic step. The settler's cursor is set from its
   task record (0x459020). The state byte +4 (10, 14, 17, 18, 19, 21, 22, 23 and 32 run; the others log "Donkey TakeJob unknown
   job"). The kind 8 (a building) of the object of field +0x38 or +0x34 is the target of states 18 and 19. */
void CDonkeyRole::LogicUpdate(game::simulation::ObjectBase *settler)
{
    ISettlerRole::SetCursor(settler, MovingOf(settler).task->record);

    switch ((int)(int8_t)state) {
    case 10: {                                                     /* 0x4489EC: the walk to the target, the step of the target by stepX and stepY */
        MovingOf(settler).frame = 1;
        uint32_t delta = (static_cast<uint32_t>(static_cast<int32_t>(stepY)) << 16)
                       + static_cast<uint32_t>(static_cast<int32_t>(stepX));
        targetPos = targetPos.Plus(delta);
        StartWalk((int)targetPos, 0);
        byte2F = 1;
        return;
    }

    case 14:                                                       /* 0x448A25 */
        ReturnTargetToPrev();
        return;

    case 17:                                                       /* 0x448889: a random delay of 1 to 16 */
        MovingOf(settler).action = game::EntityAction::None;
        settler->RegisterForLogicUpdate((int)(game::CGameType::Running().random.Next() & 0xF) + 1);
        return;

    case 18: {                                                     /* 0x448918 */
        uint32_t secondTargetSnapshot = secondTargetId;
        prevPos = static_cast<int>(settler->pos);
        byte2E = 1;
        byte2F = 0;
        if (secondTargetSnapshot != 0) {
            game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[secondTargetSnapshot];
            if (obj == NULL || obj->kind != game::simulation::ObjectKind::Building)
                obj = NULL;
            if (obj == NULL) /* bug of the original fixed: it read the word at +0x4C of a missing object */
                return;
            int pos = static_cast<game::simulation::CBuilding *>(obj)->point4C;
            StartWalk(pos, 0);
            return;
        }
        if (word4A == 0)
            return;
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[word4A];
        StartWalk(static_cast<int>(obj->pos), 0x1000);
        return;
    }

    case 19: {                                                     /* 0x448981 */
        byte2E = 0;
        byte2F = 1;
        if (firstTargetId == 0)
            return;
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[firstTargetId];
        if (obj != NULL && obj->kind != game::simulation::ObjectKind::Building)
            obj = NULL;
        if (obj == NULL) /* bug of the original fixed: a missing object was read */
            return;
        uint8_t b68 = entries[1].byte08;
        void *mgr = static_cast<game::simulation::CBuilding *>(obj)->role;
        S4R_KeyPairList_Add(mgr, donkeyId, 2, b68); /* 0x43CFC0 */
        int pos = static_cast<game::simulation::CBuilding *>(obj)->point4C;
        StartWalk(pos, 0);
        if (!HasTableEntry())
            return;
        if (entries[1].byte08 != 0)
            return;
        settler->flags |= ObjectFlags::Bit16 | ObjectFlags::Bit17;
        return;
    }

    case 21:                                                       /* 0x4488BD */
        settler->RemoveFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
        MovingOf(settler).action = game::EntityAction::InPlace;
        CleanupJob();
        return;

    case 22:                                                       /* 0x4488D9 */
        MovingOf(settler).action = game::EntityAction::InPlace;
        CleanupJob();
        return;

    case 23:                                                       /* 0x4488EA */
        MovingOf(settler).action = game::EntityAction::InPlace;
        settler->RegisterForLogicUpdate((int)duration);
        return;

    case 32:                                                       /* 0x448900 */
        settler->RegisterForLogicUpdate((int)duration / 2 - 1);
        return;

    default:                                                       /* 0x448A32 */
        S4R_Trace("Donkey TakeJob - unknown job");
        settler->RegisterForLogicUpdate(3);
        return;
    }
}

/* 0x4480E0 (thiscall, one argument: the flags; ret 4; returns this): the deleting destructor. The base destructor body
   (0x448100 in the original) stores the ISettlerRole vtable; then bit 0 of the flags frees the block. */
CDonkeyRole *CDonkeyRole::DeletingDestructor(uint32_t flags)
{
    if ((flags & 1u) != 0) {
        OPERATOR_DELETE(this);
    }
    return this;
}

/* 0x4493D0 (thiscall, one argument: the flag, its low byte; ret 4; returns bool; virtual slot 33). The original's EH frame
   (FuncInfo 0x60F828, no try blocks) is not reproduced: it only destroys the local CEvn_Event while unwinding, and the normal
   path calls no destructor (the event has none). The record is the CVehicleLoadInfo at 0x794290: its bytes +0x08, +0x0C, +0x14
   and +0x18 are not decoded yet, so they are written as raw addresses. */
bool CDonkeyRole::Slot33(bool flag)
{
    game::info::CVehicleLoadInfo &info = game::info::CVehicleLoadInfo::Instance();
    info.Reset();                                                  /* 0x4A95A0, CInfoExchange::Reset: the size (slot 1), then the zeroing */
    game::roles::settlers::CDonkeyRole::SnapshotField50() = firstCarryKind;                      /* +0x08 <- this +0x50 */
    game::roles::settlers::CDonkeyRole::SnapshotFirst54() = entries[0].first;             /* +0x0C <- this +0x54 */
    game::roles::settlers::CDonkeyRole::SnapshotField5C() = entries[0].field08;           /* +0x14 <- this +0x5C */
    game::roles::settlers::CDonkeyRole::SnapshotSecond60() = entries[1].first;             /* +0x18 <- this +0x60 */
    game::roles::settlers::CDonkeyRole::SnapshotSize() = 0x18;                         /* +0x04 */
    const unsigned type = flag ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    engine::CEvn_Event ev(type, 0u, reinterpret_cast<uintptr_t>(&info));
    return engine::IEventEngine::Current()->SendAMessage(ev);
}

/* 0x449490 (thiscall, two arguments: the settler, the event; ret 8; virtual slot 14). The event type minus 7 selects the
   case through the table at 0x449770: types 7 and 9 (idx 0 and 2) release the targets, type 10 (idx 3) sets the goal of the
   two targets, type 11 (idx 4) takes the job of the event's object; type 8 and the others (the default) are reported with
   the trace 0x4F69B0 unless the settler's flag 0x20000000 is set, and then the settler is registered for logic. The original
   has no try block; the EH frame is not reproduced. */
void CDonkeyRole::HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    const uint32_t idx = ev->type - 7u;
    const uint32_t ownId = settler->id;

    if (idx == 0 || idx == 2) {
        /* 0x4494B1: types 7 and 9 */
        if (byte2D != 0) {
            if (ev->objectId == word4A) {
                game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[word4A];
                obj->CallNotifyObjectReleased(static_cast<int>(ownId));
                word4A = 0;
            }
            if (ev->objectId == word4C) {
                game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[word4C];
                const int kind = static_cast<int>(obj->kind);
                if (kind == 2 || kind == 4 || kind == 0x10)
                    obj->CallNotifyObjectReleased(static_cast<int>(ownId));
                word4C = 0;
                ReturnTargetToPrev();
            }
            byte2D = 0;
            return;
        }
        /* 0x44952E: the byte +0x2D is 0 */
        if (static_cast<int>(ev->objectId) == firstTargetId) {
            ReleaseTarget34();
            return;
        }
        if (static_cast<int>(ev->objectId) == secondTargetId) {
            ReleaseTarget38();
            settler->RegisterForLogicUpdate(1);
        }
        return;
    }

    if (idx == 3) {
        /* 0x44956A: type 10, the goal of the two targets */
        byte2D = 0;
        taskEndPending = 0;
        if (secondTargetId == 0 || firstTargetId == 0)
            return;
        game::simulation::ObjectBase *secondTargetObject = game::simulation::CObjectList::Instance()[static_cast<unsigned>(secondTargetId)];
        game::simulation::ObjectBase *firstTargetObject = game::simulation::CObjectList::Instance()[static_cast<unsigned>(firstTargetId)];
        const bool a = secondTargetObject->HasFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25);
        const bool b = firstTargetObject->HasFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25);
        if (a && b) {
            game::roles::GoalTable::Send(settler, settler->Race(), 0xA3);
            return;
        }
        if (!a)
            ReleaseTarget38();
        if (!b)
            ReleaseTarget34();
        return;
    }

    if (idx == 4) {
        /* 0x4495FA: type 11 */
        byte2F = 0;
        const uint32_t state = game::tasks::GetDwordAt40(this);
        if (state != 0 && state != 5) {
            game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[ev->flags];
            static_cast<game::simulation::CVehicle *>(obj)->VirtualSlot31(settlerId);
            return;
        }
        /* 0x449634: the two targets take the event's entity and flags words; the target is the event's objectId, cut to the
           smaller value of the slot 10 result of the first object */
        word4A = static_cast<uint16_t>(ev->entity);
        word4C = static_cast<uint16_t>(ev->flags);
        byte48 = 0;
        int target = static_cast<int>(ev->objectId);
        game::simulation::ObjectBase *pileObject = game::simulation::CObjectList::Instance()[word4A];
        game::simulation::ObjectBase *obj4C = game::simulation::CObjectList::Instance()[word4C];
        const int r10 = static_cast<int>(pileObject->HitPoints());
        if (r10 < target)
            target = r10;
        if (target == 0)
            return;
        const int id = static_cast<int>(ownId);
        const int kind = static_cast<int>(settler->kind);
        const int r35 = static_cast<int>(static_cast<game::simulation::CVehicle *>(obj4C)->VirtualSlot35(kind, id));
        if (obj4C->HasNoFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25) || r35 == 0) {
            TaskEndCheck();
            return;
        }
        SetTarget(settler, r35);
        game::roles::GoalTable::Send(settler, settler->Race(), 0xA4);
        static_cast<game::simulation::CPile *>(pileObject)->AddEntry(id, static_cast<int>(target), 2);
        field44 = static_cast<uint32_t>(target);
        static_cast<game::simulation::CVehicle *>(obj4C)->VirtualAppendOwnIdNode(id);
        /* slot 15 of the pile takes no argument (the material); the push of the amount before it is slot 30's second */
        const int material = static_cast<int>(pileObject->EntitySlot15());
        static_cast<game::simulation::CVehicle *>(obj4C)->VirtualSlot30(material, target);
        byte2D = 1;
        game::tasks::SetOwnerValue(this, 1);
        return;
    }

    /* 0x449744: the other types */
    if (settler->HasNoFlag(ObjectFlags::EventHandled)) {
        S4R_Trace("ConvertEventIntoGoal DonkeyRole - unknown event %u", ev->type);
        settler->RegisterForLogicUpdate(1);
    }
}

}
}
}

CC_THISCALL game::roles::settlers::CDonkeyRole *S4R_CDonkeyRole_Construct(game::roles::settlers::CDonkeyRole *self)
{
    return (::new (self) game::roles::settlers::CDonkeyRole(game::roles::ISettlerRole::Created{}));
}

CC_THISCALL int S4R_CDonkeyRole_GlobalValue(game::roles::settlers::CDonkeyRole *self)
{
    return self->GlobalValue();
}

CC_THISCALL int S4R_CDonkeyRole_RoleId(game::roles::settlers::CDonkeyRole *self)
{
    return self->RoleId();
}

CC_THISCALL int S4R_CDonkeyRole_IsIdle(game::roles::settlers::CDonkeyRole *self)
{
    return self->IsIdle();
}

CC_THISCALL void S4R_CDonkeyRole_Unlink(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler)
{
    self->Unlink(settler);
}

CC_THISCALL void *S4R_CDonkeyRole_MakeWalker(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler)
{
    return self->MakeWalker(settler);
}

CC_THISCALL void S4R_CDonkeyRole_WalkAdvance(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler)
{
    self->WalkAdvance(settler);
}

CC_THISCALL void S4R_CDonkeyRole_Assign(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler)
{
    self->Assign(settler);
}

CC_THISCALL void S4R_CDonkeyRole_SetTargetPos(game::roles::settlers::CDonkeyRole *self, uint32_t pos)
{
    self->SetTargetPos(pos);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

CC_THISCALL void S4R_CDonkeyRole_StartWalk(game::roles::settlers::CDonkeyRole *self, int pos, int flags)
{
    self->StartWalk(pos, flags);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
}

/* the hook entry of CDonkeyRole::AssignWalk (0x4490A0, thiscall, two arguments; ret 8) */
CC_THISCALL void S4R_CDonkeyRole_AssignWalk(game::roles::settlers::CDonkeyRole *self, uint32_t pos, uint32_t id)
{
    self->AssignWalk(pos, id);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
}

game::roles::settlers::CDonkeyRole *CC_THISCALL S4R_CDonkeyRole_DeletingDestructor(game::roles::settlers::CDonkeyRole *self, uint32_t flags)
{
    game::roles::settlers::CDonkeyRole *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

bool CC_THISCALL S4R_CDonkeyRole_HasTableEntry(game::roles::settlers::CDonkeyRole *self)
{
    return self->HasTableEntry();
}

int CC_THISCALL S4R_CDonkeyRole_ReturnField34(game::roles::settlers::CDonkeyRole *self)
{
    const int result = self->ReturnField34();
    S4R_NO_TAIL_JUMP();
    return result;
}

int CC_THISCALL S4R_CDonkeyRole_ReturnField38(game::roles::settlers::CDonkeyRole *self)
{
    const int result = self->ReturnField38();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CDonkeyRole_TaskEndCheck(game::roles::settlers::CDonkeyRole *self)
{
    const bool result = self->TaskEndCheck();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CDonkeyRole_JobStep(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler)
{
    self->JobStep(settler);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CDonkeyRole_LogicUpdate(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicUpdate(settler);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CDonkeyRole_QueueStep(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

int32_t CC_THISCALL S4R_CDonkeyRole_CheckTarget(game::roles::settlers::CDonkeyRole *self, int32_t unused)
{
    const int32_t result = self->CheckTarget(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CDonkeyRole_Slot33(game::roles::settlers::CDonkeyRole *self, bool flag)
{
    const bool result = self->Slot33(flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4482F0 (thiscall, one argument: the stream; ret 4; virtual slot 1). The base dump runs first; then the fields in the original's
   order. The bytes are written as bools: OutBoolByte pushes the value as it is, its low byte is the bool (the original pushes the
   register; the upper bytes are not read). The table loop runs twice: each entry's first dword, its dword +0x04 and the dword 8 bytes
   before that (+0x50 for the first entry, the first entry's +0x08 for the second). */
void game::roles::settlers::CDonkeyRole::Dump(io::stream::TextWriter &stream)
{
    game::roles::ISettlerRole::DumpBase(this, stream);
    stream << ' ' << 5u << ' ';
    stream << ' ' << static_cast<int>(byte2C) << ' ';
    stream << ' '; stream.PutBoolByte(byte2D); stream << ' ';
    stream << ' '; stream.PutBoolByte(byte2E); stream << ' ';
    stream << ' '; stream.PutBoolByte(byte2F); stream << ' ';
    stream << ' ' << static_cast<int>(donkeyId) << ' ';
    stream << ' ' << firstTargetId << ' ';
    stream << ' ' << secondTargetId << ' ';
    stream << ' ' << releaseObjectId << ' ';
    stream << ' ' << taskState << ' ';
    stream << ' ' << static_cast<int>(field44) << ' ';
    stream << ' ' << static_cast<int>(byte48) << ' ';
    stream << ' ' << word4A << ' ';
    stream << ' ' << word4C << ' ';
    for (int k = 0; k < 2; ++k) {
        const uint32_t carryKind = (k == 0) ? firstCarryKind : entries[0].field08;
        stream << ' ' << static_cast<int>(entries[k].first) << ' ';
        stream << ' ' << static_cast<int>(entries[k].field04) << ' ';
        stream << ' ' << static_cast<int>(carryKind) << ' ';
    }
    stream << ' '; stream.PutBoolByte(entries[1].byte08); stream << ' ';
    stream << ' ' << static_cast<int>(carryTakenTotal) << ' ';
    stream << ' ' << static_cast<int>(swapPositionSource) << ' ';
    stream << ' '; stream.PutBoolByte(taskEndPending); stream << ' ';
}

void CC_THISCALL S4R_CDonkeyRole_Dump(game::roles::settlers::CDonkeyRole *self, void *stream)
{
    self->Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CDonkeyRole_HandleEvent(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
}

void CC_THISCALL S4R_CDonkeyRole_ReleaseTarget34(game::roles::settlers::CDonkeyRole *self)
{
    self->ReleaseTarget34();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CDonkeyRole_ReleaseTarget38(game::roles::settlers::CDonkeyRole *self)
{
    self->ReleaseTarget38();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CDonkeyRole_SwapTargets(game::roles::settlers::CDonkeyRole *self)
{
    self->SwapTargets();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CDonkeyRole_ReturnTargetToPrev(game::roles::settlers::CDonkeyRole *self)
{
    self->ReturnTargetToPrev();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CDonkeyRole_WakeTarget(game::roles::settlers::CDonkeyRole *self)
{
    self->WakeTarget();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CDonkeyRole_SetField38(game::roles::settlers::CDonkeyRole *self, uint32_t value)
{
    self->SetField38(value);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

void CC_THISCALL S4R_CDonkeyRole_SetTaskFlag(game::roles::settlers::CDonkeyRole *self, uint32_t flag)
{
    self->SetTaskFlag(static_cast<uint8_t>(flag));
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

void CC_THISCALL S4R_CDonkeyRole_ResetSwapState(game::roles::settlers::CDonkeyRole *self)
{
    self->ResetSwapState();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CDonkeyRole_DropCargo(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler)
{
    self->DropCargo(settler);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

void CC_THISCALL S4R_CDonkeyRole_CleanupJob(game::roles::settlers::CDonkeyRole *self)
{
    self->CleanupJob();
    S4R_NO_TAIL_JUMP();
}

int CC_THISCALL S4R_CDonkeyRole_CarriedCount(game::roles::settlers::CDonkeyRole *self, int kind)
{
    const int result = self->CarriedCount(kind);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

bool CC_THISCALL S4R_CDonkeyRole_CanAcceptKind(game::roles::settlers::CDonkeyRole *self, int32_t kind)
{
    const bool result = self->CanAcceptKind(kind);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

bool CC_THISCALL S4R_CDonkeyRole_IsLoadFull(game::roles::settlers::CDonkeyRole *self)
{
    const bool result = self->IsLoadFull();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the hook entry of CDonkeyRole::KindFreeCapacity (0x448C50, thiscall, one argument; ret 4) */
int CC_THISCALL S4R_CDonkeyRole_KindFreeCapacity(game::roles::settlers::CDonkeyRole *self, int32_t kind)
{
    const int result = self->KindFreeCapacity(kind);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

/* the hook entry of CDonkeyRole::EmptyRecordCapacity (0x448C90, thiscall, no arguments; ret 0) */
int CC_THISCALL S4R_CDonkeyRole_EmptyRecordCapacity(game::roles::settlers::CDonkeyRole *self)
{
    const int result = self->EmptyRecordCapacity();
    S4R_NO_TAIL_JUMP();
    return result;
}

int CC_THISCALL S4R_CDonkeyRole_TakeCarried(game::roles::settlers::CDonkeyRole *self, int kind, int amount)
{
    const int result = self->TakeCarried(kind, amount);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
    return result;
}

int32_t CC_THISCALL S4R_CDonkeyRole_AddCarried(game::roles::settlers::CDonkeyRole *self, int32_t kind, int32_t amount)
{
    const int32_t result = self->AddCarried(kind, amount);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
    return result;
}

bool CC_THISCALL S4R_CDonkeyRole_HasCarried(game::roles::settlers::CDonkeyRole *self, int32_t kind)
{
    const bool result = self->HasCarried(kind);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

uint32_t CC_THISCALL S4R_CDonkeyRole_TargetPlayer(game::roles::settlers::CDonkeyRole *self)
{
    const uint32_t result = self->TargetPlayer();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
    return result;
}

/* the hook entry of ConstructForLoad (0x448110: thiscall, one stack argument, the stream; ret 4; returns this) */
game::roles::settlers::CDonkeyRole *CC_THISCALL S4R_CDonkeyRole_ConstructForLoad(game::roles::settlers::CDonkeyRole *self, void *stream)
{
    game::roles::settlers::CDonkeyRole *const result = (::new (self) game::roles::settlers::CDonkeyRole)->ConstructForLoad(*static_cast<io::stream::TextReader *>(stream));
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}
