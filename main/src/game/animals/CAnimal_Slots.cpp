/*
 * game/animals/CAnimal_Slots.cpp - small virtual slots of the animal classes (their vtables 0x5C2F90 / 0x5C3558):
 * slot 4 (0x413D90: calls 0x526040, a cdecl of the object system, not rebuilt, then returns the flags +0x14), slot 27
 * (0x413BB0: sets bit 31 of the flags) and slot 29 (0x4133C0: returns false).
 */
#include "s4.h"
#include "game/animals/CAnimal.hpp"

namespace game {
namespace animals {

/* the object system's cdecl (one argument: the animal; not rebuilt) */
#define SLOT_OBJECT_UPDATE(self) (((void (CC_CDECL *)(void *))0x00526040)((self)))

/* 0x413D90 (thiscall, no arguments; ret 0): virtual slot 4. The object system's update of the animal, then the flags (+0x14) */
uint32_t CAnimal::CallObjectUpdateAndGetFlags()
{
    SLOT_OBJECT_UPDATE(this);
    return (uint32_t)field14;
}

/* 0x413BB0 (thiscall, one argument, unused; ret 4): virtual slot 27. Bit 31 of the flags (+0x14) is set */
void CAnimal::SetFlagBit31(int unused)
{
    (void)unused;
    field14 = (int)((uint32_t)field14 | 0x80000000u);
}

/* 0x4133C0 (thiscall, no arguments; ret 0): virtual slot 29. Always false */
bool CAnimal::ReturnFalse()
{
    return false;
}

}
}

/* the hook entries (thiscall) */
uint32_t CC_THISCALL S4R_CAnimal_CallObjectUpdateAndGetFlags(game::animals::CAnimal *self)
{
    return self->CallObjectUpdateAndGetFlags();
}

void CC_THISCALL S4R_CAnimal_SetFlagBit31(game::animals::CAnimal *self, int unused)
{
    self->SetFlagBit31(unused);
}

uint8_t CC_THISCALL S4R_CAnimal_ReturnFalse(game::animals::CAnimal *self)
{
    return self->ReturnFalse() ? 1 : 0;
}
