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
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/map/Landscape.hpp"
#include "game/animals/CLandAnimal.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "game/animals/AnimalKind.hpp"
#include "game/animals/CAnimal.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/animals/AnimalPool.hpp"
#include "game/animals/RingNode.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/CPlayerManager.hpp"
#include "engine/CellKind.hpp"
#include "UnwindGuard.hpp"
#include "msvc6_stream.h"

using game::simulation::ObjectFlags;

namespace game {
namespace animals {

#define LAND_ANIMAL_VTBL ((void *)EXE_ADDRESS(0x005C3558))
#define LAND_ANIMAL_VTBL_ANIMAL ((void *)EXE_ADDRESS(0x005C2F90))     /* the CAnimal vtable: the object's type while its base is destroyed */
#define LAND_BASE_DTOR(p) S4R_MovingEntity_Destruct(reinterpret_cast<game::simulation::MovingEntity *>(p)) /* MovingEntity's destructor, 0x479CD0 */

/* 0x417F30 (thiscall, four arguments) */
CLandAnimal *CLandAnimal::Construct(int x, int y, int kind, int id)
{
    CAnimal::Construct(x, y, kind, id);
    lastPosition = 0;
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
    searchCounter = 0;
    keptDirectionSteps = 0;
    scanCounter = 0;
    cellTimeCount = 0;
    samePositionCount = 0;
    scanTarget = 0;
    taskList = reinterpret_cast<game::tasks::EntityTaskList *>((uint8_t *)this + 0x64);
    keptDirection = -1;
    return this;
}

/* 0x418060 (thiscall, one stack argument: the stream; ret 4; returns this): the land animal's load constructor (see the header).
   The base load is 0x413470; its unwind action (state 0) is CAnimal::DtorBody. The flag of the kind entry is 0 when the version is below 2
   (the original leaves that stack byte unset there). The kind entry is &AnimalKind::Kinds()[type] (the word at +0xC). */
CLandAnimal *CLandAnimal::ConstructForLoad(msvc6::IStream &stream)
{

    CAnimal::ConstructForLoad(stream); /* 0x413470 */
    msvc6::UnwindGuard onBaseThrow([this] { CAnimal::DtorBody(); }); /* 0x413410 */

    vtbl = LAND_ANIMAL_VTBL;

    unsigned version = 0;
    stream >> (&version);
    if (version >= 1) {
        int value = 0;
        stream >> (&value);
        scanCounter = value;
        stream >> (&value);
        searchCounter = value;
        stream >> (&value);
        keptDirectionSteps = value;
        stream >> (&value);
        scanTarget = value;
        stream >> (&value);
        posCopy = value;
        stream >> (&value);
        keptDirection = value;
        lastPosition = -1;
        samePositionCount = 0;
        cellTimeCount = 0;
    }
    uint8_t flag = 0;
    if (version >= 2) {
        int value = 0;
        stream >> (&value);
        lastPosition = value;
        short flagWord = 0;
        stream >> (&flagWord);
        flag = static_cast<uint8_t>(flagWord);
    }
    if (version >= 3) {
        int value = 0;
        stream >> (&value);
        samePositionCount = value;
        stream >> (&value);
        cellTimeCount = value;
    }

    /* the ring list: every listed node is unlinked and freed (none for a loaded animal, the base has emptied it) */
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
    taskList = reinterpret_cast<game::tasks::EntityTaskList *>((uint8_t *)this + 0x64);

    const int kindIndex = static_cast<int>(type);
    AddKindTasks(this, kindIndex); /* 0x416D10 */
    SetKindEntry(AnimalKind::Kinds() + kindIndex, flag); /* 0x4183D0, CAnimal::SetKindEntry */

    onBaseThrow.Dismiss();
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
    scanTarget = result;
    return result != -1;
}

/* 0x419110 (thiscall, one argument: the cell index; ret 4) */
bool CLandAnimal::StateLookup(unsigned cell)
{
    AnimalKind *kind = (AnimalKind *)kindEntry;
    unsigned type = (unsigned)kind->landType - 1;
    const bool onGrass = engine::IsInGroup(game::map::Landscape::Get().KindAt(cell), engine::CellKind::Grass);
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
        S4R_FreeAnimalBlock(this); /* 0x418530: the pool's free */
    return this;
}

/* 0x417FD0 (thiscall, no arguments; ret 0): virtual slot 0; the global dword at 0x6276A0 */
int CLandAnimal::GetClassWord()
{
    return ClassWordValue();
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
    if (state != 5) {
        this->RemoveFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25);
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

/* the hook entry of ConstructForLoad (0x418060: thiscall, one stack argument, the stream; ret 4; returns this) */
game::animals::CLandAnimal *CC_THISCALL S4R_CLandAnimal_ConstructForLoad(game::animals::CLandAnimal *self, void *stream)
{
    game::animals::CLandAnimal *const result = self->ConstructForLoad(*static_cast<msvc6::IStream *>(stream));
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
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
    os << ' '; os << 3u; os << ' ';
    os << ' '; os << scanCounter; os << ' ';
    os << ' '; os << searchCounter; os << ' ';
    os << ' '; os << keptDirectionSteps; os << ' ';
    os << ' '; os << scanTarget; os << ' ';
    os << ' '; os << posCopy; os << ' ';
    os << ' '; os << keptDirection; os << ' ';
    os << ' '; os << lastPosition; os << ' ';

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
    os << ' '; os << static_cast<int>(count); os << ' ';

    os << ' '; os << samePositionCount; os << ' ';
    os << ' '; os << cellTimeCount; os << ' ';
}

void CC_THISCALL S4R_CLandAnimal_Dump(game::animals::CLandAnimal *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
