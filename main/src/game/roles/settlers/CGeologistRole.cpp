/**
 * @file CGeologistRole.cpp
 * @brief CGeologistRole (RTTI, vtable 0x5C7424, role id 0xC; the geologist), derived from ISelectableSettlerRole
 * @details
 *   `src/game/roles/settlers/CGeologistRole.cpp` (with `CGeologistRole.hpp`)
 *   Construct (0x44C8D0: ISelectableSettlerRole::Construct, the byte +0x30 (undefined in the original, stored as 0; BUGS.md row 138), the list sentinel at +0x34, the dword +0x38 = 0; hooked). Its stream constructor Load (0x44CA90: ISelectableSettlerRole::Load first, the byte +0x30 from the stale stream slot (BUGS.md row 140), the list sentinel, the vtable, the version 1 check, the entries via `ReadEntityObject` and `EntityTaskList::PushBack`, byteC and the ints +0x3C to +0x4C; hooked). Not rebuilt: the EH cleanup frame of 0x44CA90 (0x5B3493). Original: the destructor body 0x44C980 (called by address by the rebuilt scalar deleting destructor 0x44C960), the save, the state machines (see the .cpp header). Checked: checkrets 2157 hooks, 0 mismatches; seed trace dark-test (`1-dark-test.map`) 6/6 IDENTICAL with the hook skipped and on. The loader is not run in any test.
 */

/* CGeologistRole.cpp - CGeologistRole (CGeologistRole.hpp): 0x44C8D0 (Construct), 0x44C950 (TypeId), 0x44C940 (Kind), 0x44CDC0 (BeginWalk),
   0x44CE10 (CreateWalk), 0x452D90, 0x452DA0, 0x452DB0, 0x452DD0 (the flag word), 0x44CA90 (Load, the stream constructor).
   Rebuilt also: slot 3 ResetQueue (0x44CD50) and slot 9 ReleaseStep (0x44D1B0).
   Not rebuilt yet (original code, see the header): the destructor body 0x44C980 (called by address from the
   scalar deleting destructor 0x44C960, which is rebuilt), the save 0x44CBD0, slot 7 (0x44CE40, a jump table of states),
   slot 10 (0x44CF40, a jump table of states), slot 14 (0x44D200), slot 17 (0x452DF0). */
#include "s4.h"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CGeologistRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/roles/ISettlerRole.hpp"

using game::simulation::ObjectFlags;

/* original functions still called (their stack cleanup as in the disassembly) */
#define GEOLOGIST_TYPE_ID  GAME_VAR(int, 0x00629B9C)   /* the role's type id (slot 0) */

#define GEOLOGIST_FIELD50_WALK 0xC1      /* +0x50 after BeginWalk; its meaning is not known */

namespace game {
namespace roles {
namespace settlers {

/* 0x44C8D0 (thiscall, no arguments; ret 0; returns this) */
CGeologistRole *CGeologistRole::Construct()
{
    ISelectableSettlerRole::Construct();
    char *s = reinterpret_cast<char *>(this);
    /* the original copies the byte [esp+0x07] of its own frame into +0x30; no instruction writes that slot, so the value is
       undefined (BUGS.md row 138). The rebuild stores 0. */
    queue.allocator = 0;
    void *sentinel = InitListSentinel(game_new(0x20));
    queue.sentinel = static_cast<game::tasks::EntityTaskNode *>(sentinel);
    queue.size = 0;
    *(void **)s = (void *)0x005C7424;
    return this;
}

/* 0x44CA90 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor (the save load). The same shape
   as CGardenerRole::Load (0x44B730). The byte +0x30 is copied from the stale stream slot (BUGS.md row 140). The EH cleanup
   frame of the original (0x5B3493) is not rebuilt: it frees a partly read list when a read throws. */
CGeologistRole &CGeologistRole::Load(msvc6::IStream &stream)
{
    ISelectableSettlerRole::Load(stream);
    queue.allocator = (uint8_t)(uintptr_t)&stream; /* bug of the original kept (BUGS.md row 140) */

    queue.sentinel = static_cast<game::tasks::EntityTaskNode *>(InitListSentinel(game_new(0x20)));
    queue.size = 0;
    *reinterpret_cast<void **>(this) = (void *)0x005C7424;

    unsigned version = 0;
    stream >> &version;
    if (version != 1)
        game::roles::ThrowSettlerLoadError();

    unsigned count = 0;
    stream >> &count;
    for (unsigned i = 0; i < count; ++i) {
        game::tasks::CEntityTask *entity = game::roles::ReadEntityObject(stream);
        queue.PushBack(entity);
    }

    byteC = game::roles::ReadByteField(stream);
    stream >> &field3C;
    stream >> &field40;
    stream >> &field44;
    stream >> &field48;
    stream >> &field4C;
    return *this;
}

/* 0x44C950 (thiscall, no arguments; ret 0) */
int CGeologistRole::TypeId()
{
    return GEOLOGIST_TYPE_ID;
}

/* 0x44C940 (thiscall, no arguments; ret 0) */
game::roles::SettlerRoleId CGeologistRole::Kind()
{
    return game::roles::SettlerRoleId::GEOLOGIST;
}

/* 0x44CDC0 (thiscall, one argument: the settler; ret 4) */
void CGeologistRole::BeginWalk(game::simulation::ObjectBase *settler)
{
    word12 = settler->id;
    targetPos = 0;
    settler->AddFlag(ObjectFlags::SettlerGoal | ObjectFlags::Bit16 | ObjectFlags::Bit17);
    /* the walk's cleanup on the settler (0x526010, the walker's Reregister; the original passes the settler here too) */
    reinterpret_cast<game::movement::CWalking *>(settler)->Reregister();
    field3C = 0;
    field40 = 0;
    targetPos = 0;
    field44 = 0;
    field48 = 0;
    field4C = 0;
    field50 = GEOLOGIST_FIELD50_WALK;
}

/* 0x44CE10 (thiscall, one argument: the settler; ret 4; returns the walk) */
game::movement::CWalking *CGeologistRole::CreateWalk(game::simulation::ObjectBase *settler)
{
    int kind = (uint8_t)settler->byte20 >> 4;
    game::movement::CWalking *walk = game::movement::CWalking::Create(0, kind);
    walk->SetPosition(-1, 0); /* slot 2 (0x523A20), the same function in all five walker vtables: a direct call */
    return walk;
}

/* 0x44CD50 (virtual slot 3; thiscall, one argument: the settler; ret 4): the queue reset (see the header) */
void CGeologistRole::ResetQueue(game::simulation::ObjectBase *settler)
{
    ((void (CC_CDECL *)(void *))(uintptr_t)0x00526010)(settler);
    game::simulation::MovingEntity &mover = MovingOf(settler);
    if (queue.size != 0) {
        mover.word48 = 0xFFFF;
        mover.taskList = &queue;
    }
    mover.task = (mover.taskList != nullptr) ? mover.taskList->sentinel->next : nullptr;
    if (byteC != 0) {
        do {
            mover.task = mover.task->next;
            byteC--;
        } while (byteC != 0);
    }
    field50 = GEOLOGIST_FIELD50_WALK;
}

/* 0x44D1B0 (virtual slot 9; thiscall, one argument: the settler; ret 4): the step after a release (see the header) */
void CGeologistRole::ReleaseStep(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    mover.task = mover.task->next;
    game::tasks::EntityTaskList *record = mover.taskList;
    /* bug of the original kept: the sentinel is read before the queue ref is tested, so a 0 ref crashes here */
    game::tasks::EntityTaskNode *sentinel = record->sentinel;
    if (mover.task == sentinel)
        mover.task = (record != nullptr) ? sentinel->next : nullptr;
    LogicStep(settler);
}

/* 0x452D90 (thiscall, no arguments; ret 0) */
uint32_t CGeologistRole::Flags()
{
    return Word2C();
}

/* 0x452DA0 (thiscall, one argument: the value; ret 4) */
uint32_t CGeologistRole::SetFlags(uint32_t value)
{
    Word2C() = (uint16_t)value;
    return value & 0xFFFF;
}

/* 0x452DB0 (thiscall, one argument: the bits; ret 4) */
uint32_t CGeologistRole::AddFlags(uint32_t bits)
{
    Word2C() |= (uint16_t)bits;
    return Word2C();
}

/* 0x452DD0 (thiscall, one argument: the bits; ret 4) */
uint32_t CGeologistRole::ClearFlags(uint32_t bits)
{
    Word2C() &= (uint16_t)~bits;
    return Word2C();
}

/* the word at +0x2C (see the header) */
uint16_t &CGeologistRole::Word2C()
{
    return word2C;
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL game::roles::settlers::CGeologistRole *S4R_CGeologistRole_Construct(game::roles::settlers::CGeologistRole *self)
{
    return self->Construct();
}

void *CC_THISCALL S4R_CGeologistRole_Load(game::roles::settlers::CGeologistRole *self, void *stream)
{
    self->Load(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

CC_THISCALL int S4R_CGeologistRole_TypeId(game::roles::settlers::CGeologistRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CGeologistRole_Kind(game::roles::settlers::CGeologistRole *self)
{
    auto result = static_cast<int>(self->Kind());
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CGeologistRole_BeginWalk(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler)
{
    self->BeginWalk(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::movement::CWalking *S4R_CGeologistRole_CreateWalk(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler)
{
    auto result = self->CreateWalk(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CGeologistRole_Flags(game::roles::settlers::CGeologistRole *self)
{
    auto result = self->Flags();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CGeologistRole_SetFlags(game::roles::settlers::CGeologistRole *self, uint32_t value)
{
    auto result = self->SetFlags(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CGeologistRole_AddFlags(game::roles::settlers::CGeologistRole *self, uint32_t bits)
{
    auto result = self->AddFlags(bits);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CGeologistRole_ClearFlags(game::roles::settlers::CGeologistRole *self, uint32_t bits)
{
    auto result = self->ClearFlags(bits);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CGeologistRole_ResetQueue(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler)
{
    self->ResetQueue(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CGeologistRole_ReleaseStep(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler)
{
    self->ReleaseStep(settler);
    S4R_NO_TAIL_JUMP();
}

/* 0x44C960 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. The body
   0x44C980 (the original destructor, with its EH frame) is called by its address; the object is freed only with bit 0. */
game::roles::settlers::CGeologistRole *game::roles::settlers::CGeologistRole::ScalarDeleting(unsigned flags)
{
    ((void (CC_THISCALL *)(void *))0x0044C980)(this);
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return this;
}

CC_THISCALL game::roles::settlers::CGeologistRole *S4R_CGeologistRole_ScalarDeleting(game::roles::settlers::CGeologistRole *self, unsigned flags)
{
    game::roles::settlers::CGeologistRole *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}
