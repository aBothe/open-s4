/**
 * @file CAnimal.cpp
 * @brief CAnimal (RTTI CAnimal, vtable 0x5C2F90, 0xAC bytes)
 * @details
 *   the constructor 0x413310 (`Construct`): the moving base, the sentinel of the ring list at +0x68, the position, the flag 0x80, the kind word at +0xC, the count of the kind's table at +0x26 (`KindTableCount`, 0x586050, read from the object at 0xA32A1C). The write of the byte at +0x19 is overwritten by the position, as in the original.
 *
 *   `src/game/animals/CAnimal.cpp` (update)
 *   also 0x416D10 (`AddKindTasks`, cdecl, animal and kind): the kind's tasks (types 0x11, 0x10, 6, 6 and 0x1B, with job counts from 0x586120, the graphics system, kept original as a boundary) appended to the animal's ring (the task list at +0x64/+0x68, the count at +0x6C). The default case (kinds without a case) uses the animal's pointer as the job id, as the original does (possible bug, not confirmed). Checked: the registration runs 8 times in a Romans 1 start (kinds 1, 5, 7, 9, 16; the 8 land animals), identical seed trace with and without the hook. Not verified: the content of the task lists (the teardown dump found no objects: the object table is cleared before the animal manager's teardown).
 */

/*
 * CAnimal.cpp - CAnimal (CAnimal.hpp): the constructor 0x413310, and the kind table count 0x586050.
 */
#include "engine/ExeImage.hpp"
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "util/GameHeap.hpp"
#include "UnwindGuard.hpp"
#include "msvc6_stream.h"
#include "game/persistence/EntityLoad.hpp"
#include "game/animals/CAnimal.hpp"
#include "game/animals/AnimalKind.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/MovingEntity.hpp"
#include "resources/CGfxManager.hpp"
#include "game/tasks/CEntityTask.hpp"
#include "game/animals/RingNode.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/CGameType.hpp"
#include "game/EntityAction.hpp"
#include "game/tasks/EntityTaskList.hpp"

using game::simulation::ObjectFlags;

namespace game {
namespace animals {

#define ANIMAL_VTBL   ((void *)EXE_ADDRESS(0x005C2F90))

/* 0x586050 (thiscall, one argument): (the entry at index of the table at +0x77C, minus 0x14) / 4 */
uint32_t KindTableCount(void *obj, int index)
{
    int table = *(int *)((char *)obj + 0x77C);
    uint32_t entry = *(uint32_t *)(table + 0x14 + index * 4);
    return (entry - 0x14U) >> 2;
}

/* 0x413310 (thiscall, four arguments) */
CAnimal *CAnimal::Construct(int x, int y, int kind, int id)
{
    game::simulation::MovingEntity::Construct(id);
    ((uint8_t *)this)[0x19] = (uint8_t)id;
    RingNode *node = util::NewBytes<RingNode>(0x20);
    if (node != 0) {
        node->next = node;
        node->prev = node;
    }
    ring = node;
    ringCount = 0;
    vtbl = ANIMAL_VTBL;
    pos = y * 0x10000 + x; /* overwrites the byte stored above (kept as in the original) */
    this->game::simulation::ObjectBase::kind = game::simulation::ObjectKind::Animal;   /* the parameter `kind` is the animal's kind index, not this byte */
    this->type = (uint16_t)kind;
    state = 0;
    stepRemaining = 0;
    byte75 = 10;
    stateTicks = 0;
    soundHandle = -1;
    gfxJob = (uint16_t)KindTableCount(resources::CGfxManager::Current(), kind);
    return this;
}

/* 0x418910 (thiscall, one argument) */
void CAnimal::SetKind(AnimalKind *kind)
{
    kindEntry = kind;
    AddFlag(kind->huntable == 0 ? ObjectFlags::Visible | ObjectFlags::Bit25
                                : ObjectFlags::Visible | ObjectFlags::Bit17 | ObjectFlags::Bit25);
    action = game::EntityAction::None;

    /* the walker: a new CWalkingNormal (kind 0); the one held before is deleted when it is not the same */
    game::movement::CWalking *walker = game::movement::CWalking::Create(0, 0);
    bool created = walker != 0;
    game::movement::CWalking *old = this->walker;
    if ((void *)old == (void *)walker) {
        if (created)
            walkerOwned = 1;
    } else {
        if (walkerOwned != 0 && old != 0)
            ((void (CC_THISCALL *)(void *, int))VFUNC(old, 14))(old, 1); /* the deleting destructor */
        walkerOwned = created ? 1 : 0;
    }
    this->walker = walker;
    /* the walker's own method of slot 2 (-1, 0), then the registry of the walker (the same layout as CWalking) */
    walker->CallSetPosition(-1, 0);

    /* the cell entry: the animal's id at the position's cell (the id table at 0x681E08, MAP_WIDTH cells per row) */
    int W = game::map::Landscape::Get().Size();
    int cell = W * pos.Y() + pos.X();
    ::game::map::Landscape::Get().CellWords()[cell] = (uint16_t)id;

    ((game::movement::CWalking *)this)->Reregister();
    posCopy = pos;
    task = taskList->sentinel->next;
    state = 0;

    /* a random direction 0..5 from the running game's generator */
    heading = static_cast<game::map::Heading>(game::CGameType::Running().random.Next() % 6);

    SetRecord(1); /* virtual slot 32 (0x413950) */
}

/* the job count of an id (the graphics system, 0x586120: S4R_GfxAnimalFrames of the game-data object) */
static uint8_t JobCount(int index)
{
    return (uint8_t)S4R_GfxAnimalFrames(resources::CGfxManager::Current(), index);
}

/* 0x413D40 (thiscall, one stack argument: the task; ret 4): a new node is linked at the tail of the ring (the list object at
   taskList: the sentinel at +4, the count at +8). The links follow the original's order: the node's next is the sentinel (the
   node itself when there is no sentinel), its prev is the old tail (the node itself when there is none), the sentinel's prev is
   the node, and the old tail's next is the node. The payload (+8) is copied by CEntityTask::Copy (0x413E30), which also sets the
   vtable; the count is then incremented. There is no null check on the new node, as in the original. */
static void AppendTask(CAnimal *animal, const game::tasks::CEntityTask *task)
{
    uint8_t *list = (uint8_t *)animal->taskList;
    RingNode *sentinel = *(RingNode **)(list + 4);
    RingNode *tail = sentinel->prev;
    RingNode *node = util::NewBytes<RingNode>(0x20);
    node->next = (sentinel != 0) ? sentinel : node;
    node->prev = (tail != 0) ? tail : node;
    sentinel->prev = node;
    node->prev->next = node;
    S4R_CEntityTask_Copy(reinterpret_cast<uint8_t *>(node) + 8, task); /* 0x413E30 */
    *(int *)(list + 8) = *(int *)(list + 8) + 1;
}


/* the task of a kind: every field at its default, then the given type, value and id */
static game::tasks::CEntityTask MakeTask(uint8_t type, uint8_t value, uint16_t id)
{
    game::tasks::CEntityTask t;
    t.vtbl = (void *)EXE_ADDRESS(0x005C3018);
    t.type = type;
    t.entity = 0;
    t.dir = 0xFF;
    t.duration = 0xFF;
    t.frames = value;
    t.trigger = 0;
    t.x = 0;
    t.y = 0;
    t.gfxJob = id;
    t.word10 = 0;
    t.word12 = 0;
    t.visible = 1;
    t.forward = 1;
    return t;
}

/* 0x416D10 (cdecl, two arguments) */
void AddKindTasks(CAnimal *animal, int kind)
{
    uint16_t mainJob;
    uint16_t p1;
    uint16_t p2;
    int extraJob = -1;
    switch (kind) {
    case 1:  mainJob = 2;    p1 = 1;    p2 = 2;    extraJob = 3;    break;
    case 2:  mainJob = 5;    p1 = 4;    p2 = 5;    break;
    case 3:  mainJob = 7;    p1 = 6;    p2 = 7;    break;
    case 4:  mainJob = 9;    p1 = 8;    p2 = 9;    extraJob = 0xB;  break;
    case 5:  mainJob = 0xD;  p1 = 0xC;  p2 = 0xD;  extraJob = 0xF;  break;
    case 6:  mainJob = 0x11; p1 = 0x10; p2 = 0x11; break;
    case 7:  mainJob = 0x13; p1 = 0x12; p2 = 0x13; break;
    case 8:  mainJob = 0x15; p1 = 0x14; p2 = 0x15; break;
    case 9:  mainJob = 0x17; p1 = 0x16; p2 = 0x17; extraJob = 0x18; break;
    case 0xD: mainJob = 0x1D; p1 = 0x1E; p2 = 0x1D; break;
    case 0xE: mainJob = 0x22; p1 = 0x23; p2 = 0x22; break;
    case 0x10: mainJob = 0x26; p1 = 0x25; p2 = 0x26; extraJob = 0x27; break;
    case 0x11: mainJob = 0x28; p1 = 0x29; p2 = 0x28; break;
    default:
        /* bug of the original kept: the animal's pointer is used as the job id of the first two tasks */
        mainJob = (uint16_t)(uintptr_t)animal;
        p1 = (uint16_t)(uintptr_t)animal;
        p2 = (uint16_t)kind;
        break;
    }

    game::tasks::CEntityTask t = MakeTask(0x11, 1, mainJob);
    AppendTask(animal, &t);

    uint8_t v = JobCount(p1);
    t = MakeTask(0x10, v, p1);
    AppendTask(animal, &t);

    v = JobCount(mainJob);
    t = MakeTask(6, v, mainJob);
    AppendTask(animal, &t);

    v = JobCount(p2);
    t = MakeTask(6, v, p2);
    AppendTask(animal, &t);

    if (extraJob != -1) {
        v = JobCount(extraJob);
        t = MakeTask(0x1B, v, (uint16_t)extraJob);
        AppendTask(animal, &t);
    }
}

/* 0x413470 (thiscall, one stack argument: the stream; ret 4; returns this): the load constructor (see the header). The original's frame has
   two unwind actions: after the base load the state is 0 (MovingEntity::Destruct, 0x479CD0); after the ring list is made the state is 1
   (the ring free, 0x413DE0 on the list at +0x64, not rebuilt, called by its address). The allocator byte of the list is the stream slot's
   low byte in the original: stored as 0 here (uninitialized). */
CAnimal *CAnimal::ConstructForLoad(msvc6::IStream &stream)
{
    using RingFreeFn = void(CC_THISCALL *)(void *);
    const auto freeRing = reinterpret_cast<RingFreeFn>(static_cast<uintptr_t>(EXE_ADDRESS(0x00413DE0u)));

    game::simulation::MovingEntity::Read(&stream); /* 0x479D70 */
    msvc6::UnwindGuard onBaseThrow([this] { game::simulation::MovingEntity::Destruct(); }); /* 0x479CD0 */

    /* the ring list at +0x64: the allocator byte (pad64[0]), then a self-linked sentinel of 0x20 bytes at +0x68, the count 0 */
    pad64[0] = 0;
    RingNode *const sentinel = util::NewBytes<RingNode>(0x20);
    sentinel->next = sentinel;
    sentinel->prev = sentinel;
    ring = sentinel;
    ringCount = 0;
    msvc6::UnwindGuard onRingThrow([this, freeRing] { freeRing(&pad64); }); /* 0x413DE0 on the list at +0x64 */

    vtbl = ANIMAL_VTBL;

    unsigned version = 0;
    stream >> (&version);
    if (version >= 1) {
        short byteWord = 0;
        stream >> (&byteWord);
        moveFlags = static_cast<uint8_t>(byteWord);
        stream >> (&byteWord);
        byte75 = static_cast<uint8_t>(byteWord);
        stream >> (&byteWord);
        taskType = static_cast<uint8_t>(byteWord);
        stream >> (&byteWord);
        duration = static_cast<uint8_t>(byteWord);
        stream >> (&byteWord);
        frames = static_cast<uint8_t>(byteWord);
        stream >> (&byteWord);
        elapsedTicks = static_cast<uint8_t>(byteWord);
        int value = 0;
        stream >> (&value);
        field84 = value;
        stream >> (&value);
        stateTicks = value;
    }
    if (version < 2)
        game::persistence::ThrowInvalidEntityVersion();

    short stateWord = 0;
    stream >> (&stateWord);
    state = stateWord;

    onRingThrow.Dismiss();
    onBaseThrow.Dismiss();
    return this;
}

/* 0x413410 (thiscall, no arguments; ret 0): the destructor body. The vtable of CAnimal (0x5C2F90) is stored; every node
   of the ring list is unlinked and freed (ringCount drops per node), the sentinel is freed, the ring is cleared, then the
   base destructor (MovingEntity::Destruct, 0x479CD0) runs last. Same shape as CLandAnimal::Destruct. */
void CAnimal::DtorBody()
{
    vtbl = ANIMAL_VTBL;
    RingNode *sentinel = ring;
    RingNode *node = sentinel->next;
    while (node != sentinel) {
        RingNode *following = node->next;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        game_delete(node);
        ringCount--;
        node = following;
    }
    game_delete(sentinel);
    ring = nullptr;
    ringCount = 0;
    game::simulation::MovingEntity::Destruct();
}

/* 0x4133F0 (thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor. DtorBody; with bit 0
   of the flags the object is freed with operator delete (game_delete, 0x5AFEF6). */
CAnimal *CAnimal::ScalarDeleting(unsigned flags)
{
    DtorBody();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

}
}

/* the hook entries */
game::animals::CAnimal *CC_THISCALL S4R_CAnimal_Construct(game::animals::CAnimal *self, int x, int y, int kind, int id)
{
    return self->Construct(x, y, kind, id);
}

/* 0x413410 */
CC_THISCALL void S4R_CAnimal_AppendTask(game::animals::CAnimal *self, const game::tasks::CEntityTask *task)
{
    game::animals::AppendTask(self, task);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CAnimal_DtorBody(game::animals::CAnimal *self)
{
    self->DtorBody();
    S4R_NO_TAIL_JUMP();
}

/* the hook entry of ConstructForLoad (0x413470: thiscall, one stack argument, the stream; ret 4; returns this) */
game::animals::CAnimal *CC_THISCALL S4R_CAnimal_ConstructForLoad(game::animals::CAnimal *self, void *stream)
{
    game::animals::CAnimal *const result = self->ConstructForLoad(*static_cast<msvc6::IStream *>(stream));
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

/* 0x4133F0 */
game::animals::CAnimal *CC_THISCALL S4R_CAnimal_ScalarDeleting(game::animals::CAnimal *self, unsigned flags)
{
    game::animals::CAnimal *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_KindTableCount(void *obj, int index)
{
    return game::animals::KindTableCount(obj, index);
}

void CC_CDECL S4R_AddKindTasks(game::animals::CAnimal *animal, int kind) { game::animals::AddKindTasks(animal, kind); }

void CC_THISCALL S4R_CAnimal_SetKind(game::animals::CAnimal *self, game::animals::AnimalKind *kind) { self->SetKind(kind); }
