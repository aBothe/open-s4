/**
 * @file CLandAnimal.cpp
 * @brief CLandAnimal (RTTI CLandAnimal, vtable 0x5C3558)
 * @details
 *   the constructor 0x417F30 (`Construct`): the animal's constructor, then the land fields (+0x58, +0x88..+0x9C, -1 at +0xA4), and the ring list emptied (none for a new animal). Checked: 8 land animals created in a Romans 1 start (temporary counter, removed); the animal count (8) matches the initialiser's count; the seed trace is identical with and without the hooks.
 *
 *   Not rebuilt (animal behaviour): the per-tick state machine of the land animals and its helpers stay the original's: the lifecycle 0x418570 (state 4 calls the rebuilt SetState5; a counter at +0x94).
 */

/*
 * CLandAnimal.cpp - CLandAnimal (CLandAnimal.hpp): the constructor 0x417F30.
 */
#include "s4.h"
#include "game/map/Landscape.hpp"
#include "game/animals/CLandAnimal.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "game/animals/AnimalKind.hpp"
#include "game/animals/CAnimal.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/animals/RingNode.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/CPlayerManager.hpp"
#include "game/map/CellKind.hpp"

using game::simulation::ObjectFlags;

namespace game {
namespace animals {

#define LAND_ANIMAL_VTBL ((void *)0x005C3558)
#define LAND_ANIMAL_VTBL_ANIMAL ((void *)0x005C2F90)     /* the CAnimal vtable: the object's type while its base is destroyed */
#define LAND_CLASS_WORD GAME_VAR(int, 0x006276A0)         /* the dword returned by slot 0 (its meaning is not known) */
#define LAND_BASE_DTOR(p) S4R_MovingEntity_Destruct(reinterpret_cast<game::simulation::MovingEntity *>(p)) /* MovingEntity's destructor, 0x479CD0 */
#define LAND_POOL_FREE(p) (((void (CC_CDECL *)(void *))0x00418530)((p)))      /* the pool's free (not rebuilt) */

/* 0x417F30 (thiscall, four arguments) */
CLandAnimal *CLandAnimal::Construct(int x, int y, int kind, int id)
{
    CAnimal::Construct(x, y, kind, id);
    fieldA8 = 0;
    vtbl = LAND_ANIMAL_VTBL;
    /* the ring list: every listed node is unlinked and freed (none for a new animal) */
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
    field8C = 0;
    field90 = 0;
    field88 = 0;
    field94 = 0;
    field98 = 0;
    field9C = 0;
    taskList = reinterpret_cast<game::tasks::EntityTaskList *>((uint8_t *)this + 0x64);
    fieldA4 = -1;
    return this;
}

/* 0x419240 (thiscall, one argument, unused): virtual slot 9, removes the animal from the manager at 0x68CDB8 by its id
   (the word at +8) */
void CLandAnimal::RemoveFromManager(int unused)
{
    (void)unused;
    CAnimalManager::Instance().Remove(id);
}


/* 0x418F90 (thiscall, no arguments; ret 0) */
bool CLandAnimal::ScanPlayers()
{
    AnimalKind *kind = (AnimalKind *)kindEntry;
    int race = kind->race;
    unsigned mask = 0;
    if (race < 0) {
        mask = 0xFF;
    } else {
        int count = game::CPlayerManager::NumPlayers();
        for (int k = count; k >= 1; --k) {
            int playerRace = game::CPlayerManager::Info(k).race;
            mask = (mask << 1) | (playerRace != race ? 1u : 0u);
        }
    }
    int x = pos.X();
    int y = pos.Y();
    int result = S4R_AIMapCell_Search_51CAE0(x, y, kind->searchRad, 0xFF, (int)mask);
    field9C = result;
    return result != -1;
}

/* 0x419110 (thiscall, one argument: the cell index; ret 4) */
bool CLandAnimal::StateLookup(unsigned cell)
{
    AnimalKind *kind = (AnimalKind *)kindEntry;
    unsigned type = (unsigned)kind->landType - 1;
    const bool onGrass = game::map::IsInGroup(game::map::Landscape::Get().KindAt(cell), game::map::CellKind::Grass);
    if (type > 8)
        return onGrass;
    switch (type) {
    case 0: case 1: case 2: case 3:      /* 0x41912A: the type nibble and the cell flag 4 clear */
        return onGrass && ((game::map::Landscape::Get().CellFlags()[cell] & 4) == 0);
    case 4: case 5: case 6:              /* 0x419186: the type nibble only */
        return onGrass;
    case 7:                              /* 0x419159: the cell flag bit 2 */
        return ((game::map::Landscape::Get().CellFlags()[cell] >> 2) & 1) != 0;
    case 8:                              /* 0x41916F: the inverted cell flag bit 2 */
        return (((~game::map::Landscape::Get().CellFlags()[cell]) >> 2) & 1) != 0;
    default:
        return onGrass;
    }
}

/* 0x418000 (thiscall, no arguments; ret 0): the destructor body. The object is an animal while the base is destroyed (the
   vtable of CAnimal, 0x5C2F90); every node of the ring list is unlinked and freed (ringCount drops per node), the sentinel
   is freed, the base destructor (0x479CD0, MovingEntity, not rebuilt) runs last. */
void CLandAnimal::Destruct()
{
    vtbl = LAND_ANIMAL_VTBL_ANIMAL;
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
    LAND_BASE_DTOR(this);
    S4R_NO_TAIL_JUMP();   /* keeps the base destructor's ret 0 in this function (no tail jump) */
}

/* 0x417FE0 (thiscall, one argument: the flags; ret 4): the scalar deleting destructor. Destruct; with bit 0 of the flags the
   object is freed by the pool (0x418530, cdecl, not rebuilt). Returns the object. */
CLandAnimal *CLandAnimal::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        LAND_POOL_FREE(this);
    return this;
}

/* 0x417FD0 (thiscall, no arguments; ret 0): virtual slot 0; the global dword at 0x6276A0 */
int CLandAnimal::GetClassWord()
{
    return LAND_CLASS_WORD;
}

/* 0x419260 (thiscall, no arguments; ret 0): virtual slot 15; the size of the record (0x18) */
unsigned CLandAnimal::GetRecordSize()
{
    return 0x18;
}

/* 0x419220 (thiscall, one argument, unused; ret 4): virtual slot 8. Unless the state is 5, the flag bits 0x03000000 of +0x14
   are cleared and the state becomes 4 (SetState4). */
void CLandAnimal::ResetFlagsToState4(int unused)
{
    (void)unused;
    if (field60 != 5) {
        this->RemoveFlag(ObjectFlags::Bit24 | ObjectFlags::Bit25);
        SetState4();
    }
}

}
}

/* the hook entries */
game::animals::CLandAnimal *CC_THISCALL S4R_CLandAnimal_Construct(game::animals::CLandAnimal *self, int x, int y, int kind, int id)
{
    return self->Construct(x, y, kind, id);
}

void CC_THISCALL S4R_CLandAnimal_RemoveFromManager(game::animals::CLandAnimal *self, int unused)
{
    self->RemoveFromManager(unused);
}

uint8_t CC_THISCALL S4R_CLandAnimal_ScanPlayers(game::animals::CLandAnimal *self)
{
    return self->ScanPlayers() ? 1 : 0;
}

uint8_t CC_THISCALL S4R_CLandAnimal_StateLookup(game::animals::CLandAnimal *self, unsigned cell)
{
    return self->StateLookup(cell) ? 1 : 0;
}

void CC_THISCALL S4R_CLandAnimal_Destruct(game::animals::CLandAnimal *self) { self->Destruct(); }

game::animals::CLandAnimal *CC_THISCALL S4R_CLandAnimal_ScalarDeleting(game::animals::CLandAnimal *self, unsigned flags)
{
    return self->ScalarDeleting(flags);
}

int CC_THISCALL S4R_CLandAnimal_GetClassWord(game::animals::CLandAnimal *self) { return self->GetClassWord(); }

unsigned CC_THISCALL S4R_CLandAnimal_GetRecordSize(game::animals::CLandAnimal *self) { return self->GetRecordSize(); }

void CC_THISCALL S4R_CLandAnimal_ResetFlagsToState4(game::animals::CLandAnimal *self, int unused)
{
    self->ResetFlagsToState4(unused);
}

/* 0x418230 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump (CLandAnimal.hpp). The count is the number of
   nodes the original walks from the sentinel's first node: it stops at the task's node (not counted) or at the sentinel, and
   counts one per node it steps over; the count is a byte (cl). */
void game::animals::CLandAnimal::Dump(msvc6::OStream &os)
{
    CAnimal::Dump(os);
    os.OutSpace(); os << 3u; os.OutSpace();
    os.OutSpace(); os << field88; os.OutSpace();
    os.OutSpace(); os << field8C; os.OutSpace();
    os.OutSpace(); os << field90; os.OutSpace();
    os.OutSpace(); os << field9C; os.OutSpace();
    os.OutSpace(); os << posCopy; os.OutSpace();
    os.OutSpace(); os << fieldA4; os.OutSpace();
    os.OutSpace(); os << fieldA8; os.OutSpace();

    uint8_t count = 0;
    const RingNode *const sentinel = ring;
    const RingNode *node = sentinel->next;
    if (node != sentinel) {
        const void *const taskNode = task;
        for (;;) {
            if (static_cast<const void *>(node) == taskNode)
                break;
            node = node->next;
            ++count;
            if (node == sentinel)
                break;
        }
    }
    os.OutSpace(); os << static_cast<int>(count); os.OutSpace();

    os.OutSpace(); os << field98; os.OutSpace();
    os.OutSpace(); os << field94; os.OutSpace();
}

void CC_THISCALL S4R_CLandAnimal_Dump(game::animals::CLandAnimal *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
