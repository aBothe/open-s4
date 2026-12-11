/* CAnimalRanchRole.cpp - CAnimalRanchRole (CAnimalRanchRole.hpp): 0x41CFE0 (TypeId), 0x41CFD0 (Kind), 0x41CFF0 (ScalarDeleting),
   0x41D010 (Destruct, the body of the scalar deleting destructor).
   Not rebuilt (original code): 0x41D050 (slot 1, the dump), 0x41D140 (slot 3, the state machine), 0x41D0C0 (slot 6, init),
   0x41D0B0 (slot 7, forwards to 0x444030), and the slots shared with CWorkUpBuildingRole (0x444500 slot 5, 0x41CF20 slot 10,
   0x4449D0 slot 11, 0x444730 slot 13, 0x4446A0 slot 14, 0x444340 slot 17, 0x444970 slot 18, 0x4441F0 slot 19, 0x444790 slot 22,
   0x41CF30 slot 23). The constructor is the factory 0x424C25 (original). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CAnimalRanchRole.hpp"

/* game globals and original functions */
#define ANIMAL_TYPE_ID    GAME_VAR(int, 0x00627ADC)      /* the role's type id (slot 0) */
#define ANIMAL_KIND       3                              /* the kind number (slot 28), a guess */
#define ANIMAL_ORIG_FREE  ((void (CC_CDECL *)(void *))0x005AFEF6)   /* the block free (cdecl, one argument) */
#define ANIMAL_IBUILDING_VTABLE  ((void *)0x005C4244)    /* the vptr of IBuildingRole, stored by the destructor body */

namespace game {
namespace roles {
namespace buildings {

/* 0x41CFE0 (thiscall, no arguments; ret 0) */
int CAnimalRanchRole::TypeId()
{
    return ANIMAL_TYPE_ID;
}

/* 0x41CFD0 (thiscall, no arguments; ret 0) */
int CAnimalRanchRole::Kind()
{
    return ANIMAL_KIND;
}

/* 0x41D010 (thiscall, no arguments; ret 0): the destructor body */
void CAnimalRanchRole::Destruct()
{
    ANIMAL_ORIG_FREE(buffer);
    buffer = nullptr;
    field188 = 0;
    field18C = 0;
    vtable = ANIMAL_IBUILDING_VTABLE;
}

/* 0x41CFF0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CAnimalRanchRole *CAnimalRanchRole::ScalarDeleting(unsigned flags)
{
    CAnimalRanchRole *self = this;
    self->Destruct();
    if ((flags & 1) != 0)
        ANIMAL_ORIG_FREE(self);
    return self;
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

CC_THISCALL int S4R_CAnimalRanchRole_TypeId(game::roles::buildings::CAnimalRanchRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CAnimalRanchRole_Kind(game::roles::buildings::CAnimalRanchRole *self)
{
    auto result = self->Kind();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CAnimalRanchRole *S4R_CAnimalRanchRole_ScalarDeleting(game::roles::buildings::CAnimalRanchRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CAnimalRanchRole_Destruct(game::roles::buildings::CAnimalRanchRole *self)
{
    self->Destruct();
    ROLE_NO_TAIL_JUMP();
}
