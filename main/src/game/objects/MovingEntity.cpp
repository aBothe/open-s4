/**
 * @file MovingEntity.cpp
 * @brief MovingEntity (RTTI IMovingEntity, vtable 0x5CC494)
 * @details
 *   the constructor 0x479C50 (`Construct`): the base first, then the moving fields (+0x24..+0x54, -1 at +0x30, the id's low byte at +0x34).
 */

/*
 * MovingEntity.cpp - MovingEntity (MovingEntity.hpp): the constructor 0x479C50.
 */
#include "game/movement/CWalking.hpp"
#include "game/objects/IAnimatedEntity.hpp"
#include "s4.h"
#include "game/objects/MovingEntity.hpp"
#include "game/EntityConstants.hpp"
#include "engine/bbsupport/CBBException.hpp"
#include "util/PointAcceptedForKind.hpp"
#include "game/EntityAction.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CCart.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/map/Landscape.hpp"
#include "game/movement/CWalking.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/objects/CShip.hpp"
#include "game/objects/CFerryShip.hpp"
#include "game/CFerrySearch.hpp"

using game::simulation::ObjectFlags;
using game::tasks::CEntityEvent;

namespace game::simulation {

#define MOVING_ENTITY_VTBL ((void *)0x005CC494u)

/* 0x479C50 (thiscall, one argument): the base constructor first, then the fields of the moving entity */
MovingEntity *MovingEntity::Construct(int id)
{
    ObjectBase::Construct(id);
    frame = 0;
    byte25 = 0;
    gfxJob = 0;
    previousListId = 0;
    nextListId = 0;
    lastStepTick = 0;
    logicUpdateSlot = -1;
    events.alloc = (uint8_t)id;
    events.first = nullptr;
    events.last = nullptr;
    events.end = nullptr;
    walkerOwned = 0;
    walker = 0;
    heading = game::map::Heading::East;
    stepRemaining = 0;
    action = game::EntityAction::None;
    StoreExeVtable(MOVING_ENTITY_VTBL);
    return this;
}

}

/* the hook entry */
game::simulation::MovingEntity *CC_THISCALL S4R_MovingEntity_Construct(game::simulation::MovingEntity *self, int id) { return self->Construct(id); }

namespace game::simulation {

/* 0x470B10 (thiscall, one argument: the stream; ret 4): the base part of the moving record. The object's Save
   (ObjectBase::Save, 0x472720) first, then ' ' 1 ' ', then ' ' value ' ' for the byte +0x24 (frame), the byte +0x25, the
   words +0x26 (gfxJob), +0x28 and +0x2A (uint16), the dword +0x2C (unsigned), the int +0x30 (the update slot). Then the count of
   the events (the count of 0x18-byte records, zero without a begin), and each event through its virtual slot 1, from the
   first to the last. */
void MovingEntity::WriteBase(msvc6::OStream &stream)
{
    ObjectBase::Save(stream);
    stream << ' ' << 1u << ' ';
    stream << ' ' << static_cast<int>(frame) << ' ';
    stream << ' ' << static_cast<int>(byte25) << ' ';
    stream << ' ' << static_cast<uint16_t>(gfxJob) << ' ';
    stream << ' ' << static_cast<uint16_t>(previousListId) << ' ';
    stream << ' ' << static_cast<uint16_t>(nextListId) << ' ';
    stream << ' ' << lastStepTick << ' ';
    stream << ' ' << logicUpdateSlot << ' ';
    stream << ' ' << events.Size() << ' ';
    for (CEntityEvent *p = events.first; p != events.last; ++p) {
        void **vtbl = *reinterpret_cast<void ***>(p);
        ((void (CC_THISCALL *)(void *, msvc6::OStream *))vtbl[1])(p, &stream);
    }
}

/* 0x479EC0 (thiscall, one argument: the stream; ret 4): the base record, then ' ' 1 ' ', then ' ' value ' ' for the heading (the
   signed byte +0x44), the byte +0x45, the action (byte +0x46), the dword +0x4C, and whether the walker +0x54 is set. When it is set,
   the walker writes itself through its virtual slot 0 (CWalking::Dump, the vtable's first entry). */
void MovingEntity::Write(msvc6::OStream &stream)
{
    WriteBase(stream);
    stream << ' ' << 1u << ' ';
    stream << ' ' << static_cast<int>(static_cast<int8_t>(heading)) << ' ';
    stream << ' ' << static_cast<int>(stepRemaining) << ' ';
    stream << ' ' << static_cast<int>(static_cast<uint8_t>(action)) << ' ';
    stream << ' ' << dword4C << ' ';
    stream << ' ' << (walker != nullptr) << ' ';
    if (walker != nullptr) {
        void **vtbl = *reinterpret_cast<void ***>(walker);
        ((void (CC_THISCALL *)(void *, msvc6::OStream *))vtbl[0])(walker, &stream);
    }
}

}

/* the hook entry (thiscall, one argument; ret 4) */
void CC_THISCALL S4R_MovingEntity_Write(game::simulation::MovingEntity *self, msvc6::OStream *stream) { self->Write(*stream); S4R_NO_TAIL_JUMP(); }

/* the hook entry of MovingEntity::WriteBase (0x470B10, thiscall, one argument; ret 4) */
void CC_THISCALL S4R_MovingEntity_WriteBase(game::simulation::MovingEntity *self, msvc6::OStream *stream) { self->WriteBase(*stream); S4R_NO_TAIL_JUMP(); }

namespace game::simulation {

namespace {
/* 0x525890 (cdecl, one argument: the stream; the caller pops it): the walker object read from the stream. The name is a guess
   (CWalking's loader); the original is called through its address and is not rebuilt. */
}

/* 0x479D70 (thiscall, one argument: the stream; ret 4; returns this): the moving record, the reverse of Write (0x479EC0).
   The base record first: IAnimatedEntity::LoadBase (0x4709C0, hooked) stores its own vptr 0x5C2530, which the vptr 0x5CC494 below
   overwrites. Then taskList (+0x58) is NULL, the owned flag (byte +0x50) and the walker (+0x54) are cleared. The version (an
   unsigned, must be 1, else the invalid map exception is thrown). Three shorts give the low bytes of the heading (+0x44), the
   stepRemaining (+0x45) and the action (+0x46); the int dword4C; then a bool. When the bool is set, 0x525890 reads the walker and
   it is assigned to walker as MSVC6's auto_ptr operator= does: when it is the same pointer, the owned flag is set if the new one
   is owned; otherwise the old walker is released through its slot 14 (scalar deleting) when it was owned, the flag takes the
   new one's ownership and the pointer is replaced. The temporary's own destructor (which would release a still-owned pointer)
   is never reached: the ownership moves into the member first. When the bool is clear, the walker stays NULL.
   The original's SEH frame (state -1, handler 0x5B491B) is not reproduced: nothing between the walker read and its store can throw. */
game::simulation::MovingEntity *MovingEntity::Read(msvc6::IStream *stream)
{
    /* the base record: IAnimatedEntity::LoadBase, through its original address (its hook runs the rebuilt code) */
    S4R_IAnimatedEntity_LoadBase(reinterpret_cast<game::simulation::IAnimatedEntity *>(this), stream);

    *reinterpret_cast<void **>(this) = MOVING_ENTITY_VTBL;
    taskList = nullptr;
    walkerOwned = 0;
    walker = nullptr;

    msvc6::IStream &in = *stream;
    uint32_t version = 0;
    in >> &version;
    if (version != 1u) {
        /* the exception object (its vtable only) and its throw info, as the original builds them */
        struct {
            void *vtbl;
        } exception = {INVALID_MAP_EXCEPTION_VTBL};
        CXX_THROW_CALL(&exception, engine::bbsupport::CBBException::ThrowInfo());
    }

    int16_t value = 0;
    in >> &value;
    heading = static_cast<game::map::Heading>(static_cast<uint8_t>(value));
    in >> &value;
    stepRemaining = static_cast<uint8_t>(value);
    in >> &value;
    action = static_cast<game::EntityAction>(static_cast<uint8_t>(value));
    in >> &dword4C;

    bool hasWalker = false;
    in >> &hasWalker;
    if (hasWalker) {
        game::movement::CWalking *const read = S4R_CWalking_ReadFromStream(stream);
        /* auto_ptr operator= of (owns = read != 0, read) into walkerOwned and walker */
        const uint8_t owns = read != nullptr ? 1 : 0;
        if (walker == read) {
            if (owns)
                walkerOwned = 1;
        } else {
            if (walkerOwned != 0 && walker != nullptr)
                ((void (CC_THISCALL *)(void *, int))VFUNC(walker, 14))(walker, 1);
            walkerOwned = owns;
            walker = read;
        }
    }
    return this;
}

}

/* the hook entry of MovingEntity::Read (0x479D70, thiscall, one argument; ret 4) */
game::simulation::MovingEntity *CC_THISCALL S4R_MovingEntity_Read(game::simulation::MovingEntity *self, msvc6::IStream *stream)
{
    game::simulation::MovingEntity *const result = self->Read(stream);
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace game::simulation {

/* 0x454550 (thiscall, no arguments; ret 0): the goal check. The flag OutOfAction (0x04000000) gives 0xFFFFFFFF; no walker gives
   0x48. Otherwise the walker's virtual slot 3 (CWalking::Walk, the position +0x18) gives the value, and GoalValue (0x454590, thiscall on this,
   one argument; ret 4; not rebuilt) gives the answer, which is returned whole. */
uint32_t MovingEntity::GoalCheck()
{
    if (HasFlag(ObjectFlags::OutOfAction))
        return 0xFFFFFFFFu;
    game::movement::CWalking *const w = walker;
    if (w == nullptr)
        return 0x48u;
    const int walkResult = w->CallWalk(static_cast<int>(pos));
    return GoalValue(static_cast<uint32_t>(walkResult));
}

}

/* the hook entry of MovingEntity::GoalCheck (0x454550, thiscall, no arguments; ret 0) */
uint32_t CC_THISCALL S4R_MovingEntity_GoalCheck(game::simulation::MovingEntity *self)
{
    const uint32_t result = self->GoalCheck();
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace game::simulation {

namespace {

/* the tables of GoalValue: six encoded deltas (dy << 16 | dx) of the states 0..5 (the same table as the animals' move), and the
   cell offsets: 0x681E1C is read at 1..6 and 0x681E20 at 0..5 (the entry before 0x681E20 is 0x681E1C) */


/* the walker's virtual slot 5 (CellFlagClear: non-zero when the cell is free) and slot 6 (the cell's step); the original reads
   the low byte of eax, as these helpers do */
bool WalkerCellFree(game::movement::CWalking *w, int32_t cell)
{
    return static_cast<uint8_t>(w->CallCellFlagClear(cell)) != 0;
}

bool WalkerCellStep(game::movement::CWalking *w, int32_t cell)
{
    return static_cast<uint8_t>(w->CallCellClosed(cell)) != 0;
}

} /* namespace */

/* 0x454590 (thiscall, one argument: the goal value; ret 4). No EH frame. */
uint32_t MovingEntity::GoalValue(uint32_t value)
{
    if (HasFlag(ObjectFlags::OutOfAction))
        return 0xFFFFFFFFu;
    const uint32_t state = value & 0x0Fu;
    if (state >= 6u)
        return value;

    const int32_t width = game::map::Landscape::Get().Size();
    const int32_t packed = static_cast<int32_t>(static_cast<int>(pos));
    const int32_t cell = (packed >> 16) * width + (packed & 0xFFFF);
    const int32_t stepped = game::movement::WalkTables::GoalSteps()[state] + packed;
    const int32_t steppedCell = (stepped >> 16) * width + (stepped & 0xFFFF);

    game::movement::CWalking *const w = walker;
    if (WalkerCellFree(w, steppedCell) && WalkerCellStep(w, steppedCell)) {
        /* the move: the cell words of the old and the new cell, the heading, the position, the registry */
        game::map::Landscape::Get().CellWords()[cell] = 0;
        const int32_t targetCell = game::movement::WalkTables::NearOffsets()[state] + cell;
        game::map::Landscape::Get().CellWords()[targetCell] = id;
        heading = static_cast<game::map::Heading>(static_cast<uint8_t>(state));
        pos = game::map::MapPosition(stepped);
        S4R_CWalking_UpdateRegistration(reinterpret_cast<game::movement::CWalking *>(this), static_cast<int>(packed)); /* 0x526060 */
        stepRemaining = 0xFFu;
        /* type is read after the registry call (the callee may change it): only the object of type 1 gets the helper */
        if (type == 1 && (value & 0x10u) == 0)
            game::map::Landscape::UpdateCellGround(targetCell);
        return (value & ~0xFFu) | (value & 0xF0u) | state;
    }

    /* no move: the walker's cells of the state (index 6 for state 0) and the next state's cell (index after 5 is 0) */
    const uint32_t firstIndex = state != 0 ? state : 6u;
    const int32_t firstCell = cell + game::movement::WalkTables::NearOffsetsBefore()[firstIndex];
    if (WalkerCellFree(walker, firstCell) && WalkerCellStep(walker, firstCell))
        return value | 0x88u;

    const uint32_t secondIndex = state == 5u ? 0u : state + 1u;
    const int32_t secondCell = cell + game::movement::WalkTables::NearOffsets()[secondIndex];
    if (WalkerCellFree(walker, secondCell))
        WalkerCellStep(walker, secondCell);
    return value | 0x88u;
}

} /* namespace game::simulation */

namespace {

/* the branch of each event from 7 on; 4: the default (0x46E3E0, a table inside the code of the original) */
constexpr uint8_t kEventCase46E230[19] = {
    0, 4, 4, 4, 4, 4, 4, 4, 4, 4, 1, 4, 4, 4, 4, 4,
    4, 2, 3,
};

} /* namespace */

/* the hook entry of MovingEntity::GoalValue (0x454590, thiscall, one argument; ret 4) */
uint32_t CC_THISCALL S4R_MovingEntity_GoalValue(game::simulation::MovingEntity *self, uint32_t value)
{
    const uint32_t result = self->GoalValue(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace {


void CallVirtualSlotWithOne(void *object, uint32_t slotOffset, uint32_t argument)
{
    const uintptr_t fn = reinterpret_cast<uintptr_t>(reinterpret_cast<void *const *>(*reinterpret_cast<void *const *>(object))[slotOffset / 4u]);
    ((void(CC_THISCALL *)(void *, uint32_t))fn)(object, argument);
}

} /* namespace */

void CC_THISCALL S4R_MovingEntity_HandleEvent46E230(void *self, void *event)
{
    uint8_t *const entity = static_cast<uint8_t *>(self);
    if (event == nullptr) {
        S4R_NO_TAIL_JUMP();
        return;
    }
    const game::tasks::CEntityEvent *const ev = static_cast<const game::tasks::CEntityEvent *>(event);
    game::simulation::MovingEntity *const moving = static_cast<game::simulation::MovingEntity *>(self);
    const uint32_t type = static_cast<uint32_t>(ev->event);
    const uint32_t t = type - 0x07u;
    uint32_t caseIndex = 4; /* the default */
    if (t <= 0x12u) {
        caseIndex = kEventCase46E230[t];
    }
    switch (caseIndex) {
    case 0: {
        moving->RemoveFlag(ObjectFlags::Held);
        moving->AddFlag(ObjectFlags::Selectable);
        const uint32_t position = static_cast<uint32_t>(static_cast<int>(moving->pos));
        const uint32_t low = position & 0xFFFFu;
        const uint32_t high = static_cast<uint32_t>(static_cast<int32_t>(position) >> 16);
        const uint8_t result = reinterpret_cast<game::simulation::CVehicle *>(entity)->QueueWalkTasks(low, high, 0u);
        game::simulation::CShip::EventFlag() |= result;
        reinterpret_cast<game::simulation::CCart *>(entity)->objectIdA8 = 0u;
        reinterpret_cast<game::simulation::CCart *>(entity)->packedA4 = 0u;
        break;
    }
    case 1: {
        if (static_cast<uint32_t>(ev->type) == 0x0Du &&
            static_cast<int32_t>(reinterpret_cast<const game::simulation::CCart *>(entity)->objectIdA8) <= 0) {
            const uint32_t argument = static_cast<uint32_t>(ev->data2);
            const uint32_t low = argument & 0xFFFFu;
            const uint32_t high = static_cast<uint32_t>(static_cast<int32_t>(argument) >> 16);
            const uint32_t object = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(
                game::CFerrySearch::Find(static_cast<int>(low), static_cast<int>(high)))); /* 0x46C610 */
            if (object != 0) {
                reinterpret_cast<game::simulation::CFerryShip *>(uintptr_t(object))->TryTakeObject(moving->id);
                break;
            }
        }
        /* not returned above: the base handler runs (the A8 > 0 branch of the original is unreachable here) */
        S4R_CShip_HandleEvent(reinterpret_cast<game::simulation::CShip *>(entity), ev); /* 0x46A8F0 */
        break;
    }
    case 2: {
        CallVirtualSlotWithOne(entity, 0xE0u, static_cast<uint32_t>(ev->data0));
        break;
    }
    case 3: {
        const uint32_t idValue = static_cast<uint32_t>(ev->data0);
        const uint32_t low = static_cast<uint32_t>(ev->data1);
        const uint32_t high = static_cast<uint32_t>(ev->data2);
        const uint32_t kind = static_cast<uint32_t>(moving->kind);
        const uint8_t accepted = util::PointAcceptedForKind(low, high, kind);
        if (accepted != 0) {
            const uint32_t position = (high << 16) + low;
            CallVirtualSlotWithOne(entity, 0xC4u, position);
            moving->pos = static_cast<int>(position);
            reinterpret_cast<game::simulation::CCart *>(entity)->packedA4 = 0u;
            moving->RemoveFlag(ObjectFlags::Held);
            moving->AddFlag(ObjectFlags::Visible | ObjectFlags::Selectable);
            break;
        }
        game::simulation::ObjectBase *const object = game::simulation::CObjectList::Instance()[idValue];
        game::simulation::ObjectBase *target = nullptr;
        if (object != nullptr) {
            if (object->kind == game::simulation::ObjectKind::VehicleAlt || object->kind == game::simulation::ObjectKind::Vehicle) {
                target = object;
            }
        }
        reinterpret_cast<game::simulation::CCart *>(entity)->packedA4 = 0u;
        /* 0x466E30 (CFerryShip::AddFlaggedEntry; the result is not used, as in the original) */
        reinterpret_cast<game::simulation::CFerryShip *>(target)->AddFlaggedEntry(moving->id);
        break;
    }
    default:
        S4R_CShip_HandleEvent(reinterpret_cast<game::simulation::CShip *>(entity), ev); /* 0x46A8F0 */
        break;
    }
    S4R_NO_TAIL_JUMP();
}
