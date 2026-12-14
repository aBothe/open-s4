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
#include "game/Landscape.hpp"
#include "s4.h"
#include "util/GameHeap.hpp"
#include "game/animals/CAnimal.hpp"
#include "game/animals/AnimalKind.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/MovingEntity.hpp"
#include "resources/CGfxManager.hpp"
#include "game/animals/EntityTask.hpp"
#include "game/animals/RingNode.hpp"
#include "game/objects/ObjectKind.hpp"

namespace game {
namespace animals {

#define ANIMAL_VTBL   ((void *)0x005C2F90)
#define GAME_OBJECT   (*(void **)0x00A32A1C)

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
    word0C = (uint16_t)kind;
    field60 = 0;
    byte45 = 0;
    byte75 = 10;
    field7C = 0;
    field80 = -1;
    word26 = (uint16_t)KindTableCount(GAME_OBJECT, kind);
    return this;
}

/* 0x418910 (thiscall, one argument) */
void CAnimal::SetKind(AnimalKind *kind)
{
    kindEntry = kind;
    uint32_t f = (uint32_t)field14;
    f |= kind->huntable == 0 ? 0x2000100u : 0x2020100u;
    field14 = (int)f;
    byte46 = 0;

    /* the walker: a new CWalkingNormal (kind 0); the one held before is deleted when it is not the same */
    game::movement::CWalking *walker = game::movement::CWalking::Create(0, 0);
    bool created = walker != 0;
    game::movement::CWalking *old = this->walker;
    if ((void *)old == (void *)walker) {
        if (created)
            byte50 = 1;
    } else {
        if (byte50 != 0 && old != 0)
            ((void (CC_THISCALL *)(void *, int))VFUNC(old, 14))(old, 1); /* the deleting destructor */
        byte50 = created ? 1 : 0;
    }
    this->walker = walker;
    /* the walker's own method of slot 2 (-1, 0), then the registry of the walker (the same layout as CWalking) */
    ((void (CC_THISCALL *)(void *, int, int))VFUNC(walker, 2))(walker, -1, 0);

    /* the cell entry: the animal's id at the position's cell (the id table at 0x681E08, MAP_WIDTH cells per row) */
    int W = game::Landscape::Get().Size();
    int cell = W * pos.FineY() + pos.FineX();
    GAME_VAR(int16_t *, 0x00681E08)[cell] = (int16_t)id;  /* a pointer variable: the table is at the address it holds */

    ((game::movement::CWalking *)this)->Reregister();
    posCopy = pos;
    uint8_t *ringList = (uint8_t *)field58;
    RingNode *sentinel = *(RingNode **)(ringList + 4);
    field5C = (int)(intptr_t)sentinel->next;
    field60 = 0;

    /* a random direction 0..5 from the game's generator (state at +0x4C, draws at +0x50 of the object at 0xA32A04) */
    uint8_t *gen = *(uint8_t **)0x00A32A04;
    *(int *)(gen + 0x50) = *(int *)(gen + 0x50) + 1;
    uint32_t state = *(uint32_t *)(gen + 0x4C) * 0x6C078965u + 1;
    *(uint32_t *)(gen + 0x4C) = state;
    heading = (uint8_t)((state >> 16) % 6);

    SetRecord(1); /* virtual slot 32 (0x413950) */
}

/* the job count of an id (the graphics system, 0x586120: S4R_GfxAnimalFrames of the game-data object) */
static uint8_t JobCount(int index)
{
    return (uint8_t)S4R_GfxAnimalFrames(static_cast<resources::CGfxManager *>(GAME_OBJECT), index);
}

/* 0x413D40 (thiscall, with the record): the new node at the tail of the ring (the list object at field58: the
   sentinel at +4, the count at +8); the payload is the task */
static void AppendTask(CAnimal *animal, const EntityTask *task)
{
    uint8_t *list = (uint8_t *)animal->field58;
    RingNode *sentinel = *(RingNode **)(list + 4);
    RingNode *tail = sentinel->prev;
    RingNode *node = util::NewBytes<RingNode>(0x20);
    if (node == 0)
        return;
    node->next = sentinel;
    node->prev = tail;
    sentinel->prev = node;
    node->prev->next = node;
    EntityTask *payload = (EntityTask *)((uint8_t *)node + 8);
    *payload = *task;
    payload->vtbl = (void *)0x005C3018;
    *(int *)(list + 8) = *(int *)(list + 8) + 1;
}

/* the task of a kind: every field at its default, then the given type, value and id */
static EntityTask MakeTask(uint8_t type, uint8_t value, uint16_t id)
{
    EntityTask t;
    t.vtbl = (void *)0x005C3018;
    t.type = type;
    t.a5 = 0;
    t.a6 = 0xFF;
    t.a7 = 0xFF;
    t.value = value;
    t.a9 = 0;
    t.w0A = 0;
    t.w0C = 0;
    t.id = id;
    t.w10 = 0;
    t.w12 = 0;
    t.b14 = 1;
    t.b15 = 1;
    return t;
}

/* 0x416D10 (cdecl, two arguments) */
void AddKindTasks(CAnimal *animal, int kind)
{
    uint16_t uVar1;
    uint16_t p1;
    uint16_t p2;
    int iVar2 = -1;
    switch (kind) {
    case 1:  uVar1 = 2;    p1 = 1;    p2 = 2;    iVar2 = 3;    break;
    case 2:  uVar1 = 5;    p1 = 4;    p2 = 5;    break;
    case 3:  uVar1 = 7;    p1 = 6;    p2 = 7;    break;
    case 4:  uVar1 = 9;    p1 = 8;    p2 = 9;    iVar2 = 0xB;  break;
    case 5:  uVar1 = 0xD;  p1 = 0xC;  p2 = 0xD;  iVar2 = 0xF;  break;
    case 6:  uVar1 = 0x11; p1 = 0x10; p2 = 0x11; break;
    case 7:  uVar1 = 0x13; p1 = 0x12; p2 = 0x13; break;
    case 8:  uVar1 = 0x15; p1 = 0x14; p2 = 0x15; break;
    case 9:  uVar1 = 0x17; p1 = 0x16; p2 = 0x17; iVar2 = 0x18; break;
    case 0xD: uVar1 = 0x1D; p1 = 0x1E; p2 = 0x1D; break;
    case 0xE: uVar1 = 0x22; p1 = 0x23; p2 = 0x22; break;
    case 0x10: uVar1 = 0x26; p1 = 0x25; p2 = 0x26; iVar2 = 0x27; break;
    case 0x11: uVar1 = 0x28; p1 = 0x29; p2 = 0x28; break;
    default:
        /* bug of the original kept: the animal's pointer is used as the job id of the first two tasks */
        uVar1 = (uint16_t)(uintptr_t)animal;
        p1 = (uint16_t)(uintptr_t)animal;
        p2 = (uint16_t)kind;
        break;
    }

    EntityTask t = MakeTask(0x11, 1, uVar1);
    AppendTask(animal, &t);

    uint8_t v = JobCount(p1);
    t = MakeTask(0x10, v, p1);
    AppendTask(animal, &t);

    v = JobCount(uVar1);
    t = MakeTask(6, v, uVar1);
    AppendTask(animal, &t);

    v = JobCount(p2);
    t = MakeTask(6, v, p2);
    AppendTask(animal, &t);

    if (iVar2 != -1) {
        v = JobCount(iVar2);
        t = MakeTask(0x1B, v, (uint16_t)iVar2);
        AppendTask(animal, &t);
    }
}

}
}

/* the hook entries */
game::animals::CAnimal *CC_THISCALL S4R_CAnimal_Construct(game::animals::CAnimal *self, int x, int y, int kind, int id)
{
    return self->Construct(x, y, kind, id);
}

uint32_t CC_THISCALL S4R_KindTableCount(void *obj, int index)
{
    return game::animals::KindTableCount(obj, index);
}

void CC_CDECL S4R_AddKindTasks(game::animals::CAnimal *animal, int kind) { game::animals::AddKindTasks(animal, kind); }

void CC_THISCALL S4R_CAnimal_SetKind(game::animals::CAnimal *self, game::animals::AnimalKind *kind) { self->SetKind(kind); }
