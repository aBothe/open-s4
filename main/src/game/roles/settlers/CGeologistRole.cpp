/* CGeologistRole.cpp - CGeologistRole (CGeologistRole.hpp): 0x44C8D0 (Construct), 0x44C950 (TypeId), 0x44C940 (Kind), 0x44CDC0 (BeginWalk),
   0x44CE10 (CreateWalk), 0x452D90, 0x452DA0, 0x452DB0, 0x452DD0 (the flag word).
   Not rebuilt yet (original code, see the header): the destructor 0x44C960 with its body 0x44C980,
   the save 0x44CBD0, the stream constructor 0x44CA90, slot 3 (0x44CD50), slot 7 (0x44CE40, a jump table of states),
   slot 9 (0x44D1B0), slot 10 (0x44CF40), slot 14 (0x44D200), slot 17 (0x452DF0). */
#include "s4.h"
#include "game/roles/settlers/CGeologistRole.hpp"
#include "game/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"

/* original functions still called (their stack cleanup as in the disassembly) */
#define GEOLOGIST_TYPE_ID  GAME_VAR(int, 0x00629B9C)   /* the role's type id (slot 0) */
#define GEOLOGIST_KIND     0xC                          /* the geologist's kind number (slot 18), the role id of GEOLOGIST */

#define GEOLOGIST_WALK_FLAGS   0x32000   /* set on the settler by the start of a walk (BeginWalk) */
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
    *(uint8_t *)(s + 0x30) = 0;
    void *sentinel = game_new(0x20);
    *(void **)sentinel = sentinel;
    *(void **)((char *)sentinel + 4) = sentinel;
    *(void **)(s + 0x34) = sentinel;
    *(int32_t *)(s + 0x38) = 0;
    *(void **)s = (void *)0x005C7424;
    return this;
}

/* 0x44C950 (thiscall, no arguments; ret 0) */
int CGeologistRole::TypeId()
{
    return GEOLOGIST_TYPE_ID;
}

/* 0x44C940 (thiscall, no arguments; ret 0) */
int CGeologistRole::Kind()
{
    return GEOLOGIST_KIND;
}

/* 0x44CDC0 (thiscall, one argument: the settler; ret 4) */
void CGeologistRole::BeginWalk(game::simulation::ObjectBase *settler)
{
    word12 = settler->id;
    pos = 0;
    settler->field14 |= GEOLOGIST_WALK_FLAGS;
    /* the walk's cleanup on the settler (0x526010, S4R_CWalking_Reregister; the original passes the settler here too) */
    reinterpret_cast<game::movement::CWalking *>(settler)->Reregister();
    field3C = 0;
    field40 = 0;
    pos = 0;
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
    ((void (CC_THISCALL *)(void *, int, int))VFUNC(walk, 2))(walk, -1, 0);
    return walk;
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
    return *reinterpret_cast<uint16_t *>(reinterpret_cast<char *>(this) + 0x2C);
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

CC_THISCALL game::roles::settlers::CGeologistRole *S4R_CGeologistRole_Construct(game::roles::settlers::CGeologistRole *self)
{
    return self->Construct();
}

CC_THISCALL int S4R_CGeologistRole_TypeId(game::roles::settlers::CGeologistRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CGeologistRole_Kind(game::roles::settlers::CGeologistRole *self)
{
    auto result = self->Kind();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CGeologistRole_BeginWalk(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler)
{
    self->BeginWalk(settler);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL game::movement::CWalking *S4R_CGeologistRole_CreateWalk(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler)
{
    auto result = self->CreateWalk(settler);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CGeologistRole_Flags(game::roles::settlers::CGeologistRole *self)
{
    auto result = self->Flags();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CGeologistRole_SetFlags(game::roles::settlers::CGeologistRole *self, uint32_t value)
{
    auto result = self->SetFlags(value);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CGeologistRole_AddFlags(game::roles::settlers::CGeologistRole *self, uint32_t bits)
{
    auto result = self->AddFlags(bits);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CGeologistRole_ClearFlags(game::roles::settlers::CGeologistRole *self, uint32_t bits)
{
    auto result = self->ClearFlags(bits);
    ROLE_NO_TAIL_JUMP();
    return result;
}
