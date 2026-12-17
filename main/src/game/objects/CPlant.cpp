/**
 * @file CPlant.cpp
 * @brief CPlant (vtable 0x5C2A5C), CMushroom (0x5C2910), CShadowHerb (0x5C2BA8), CStone (0x5C2CF4), CHive (0x5C27C4) (namespace game::simulation)
 * @details
 *   `src/game/objects/CPlant.cpp`, `CMushroom.cpp`, `CShadowHerb.cpp`, `CStone.cpp`, `CHive.cpp`
 *   the same shape as CTree, partly rebuilt: each class word (0x411AF0, 0x4114A0, 0x4121B0, 0x412730, 0x410C50), the scalar deleting destructor (0x411B00, 0x4114B0, 0x4121C0, 0x412740, 0x410C60) and the destructor helper (0x411BC0, 0x411560, 0x4121E0, 0x4127E0, 0x410CE0). The stone's helper clears the terrain byte of its cell when the stone cannot be built over, then runs the shared destructor 0x40D800; its EH frame (handler 0x5B1BB8) is not reproduced: nothing in the body throws. The pool free is CDecoObjects::FreeBlock (0x40DD40): the copies at 0x411DE0, 0x411750, 0x4123D0, 0x412960 and 0x410F00 are the same instructions. Checked: 2012 of 2012 installed, `checkrets` 0 mismatches, romans1 seed trace identical with the 15 hooks skipped (7 of 7 lines). Not verified in game: no run destroyed one of these objects, so the hooks were not exercised. The saves (slot 1), the loads and the other slots stay original.
 */

/*
 * game/objects/CPlant.cpp - the class word (0x411AF0), the scalar deleting destructor (0x411B00) and the destructor helper (0x411BC0)
 * of CPlant (CPlant.hpp).
 */
#include "s4.h"
#include "game/objects/CPlant.hpp"
#include "game/CDecoObjects.hpp"
#include "game/objects/CDecoObject.hpp"

namespace game::simulation {

#define PLANT_VTBL        ((void *)0x005C2A5C)                 /* CPlant */
#define PLANT_CLASS_WORD  GAME_VAR(int, 0x00626C80)            /* the dword returned by slot 0 */

/* 0x411AF0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CPlant::ClassWord()
{
    return PLANT_CLASS_WORD;
}

/* 0x411BC0 (thiscall, no arguments; ret 0): the vtable store, then the decorative interface's destructor (0x40D800, a jump) */
void CPlant::Destruct()
{
    vtbl = PLANT_VTBL;
    reinterpret_cast<CDecoObject *>(this)->DestructInterface();
}

/* 0x411B00 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CPlant *CPlant::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        CDecoObjects::FreeBlock(this);
    return this;
}

}

int CC_THISCALL S4R_CPlant_ClassWord(game::simulation::CPlant *self) { return self->ClassWord(); }
game::simulation::CPlant *CC_THISCALL S4R_CPlant_ScalarDeleting(game::simulation::CPlant *self, unsigned flags) { return self->ScalarDeleting(flags); }
void CC_THISCALL S4R_CPlant_Destruct(game::simulation::CPlant *self) { self->Destruct(); }

/* 0x412070 (thiscall, one argument; ret 4; virtual slot 6): the constant 1 */
int32_t game::simulation::CPlant::ReturnOne(int32_t unused)
{
    (void)unused;
    return 1;
}

int32_t CC_THISCALL S4R_CPlant_ReturnOne(game::simulation::CPlant *self, int32_t unused)
{
    const int32_t result = self->ReturnOne(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x411AE0 (thiscall, no arguments; ret 0; virtual slot 15): the byte at +0x4B of the decorative object */
uint8_t game::simulation::CPlant::ReturnByte4B()
{
    return *reinterpret_cast<const uint8_t *>(reinterpret_cast<const uint8_t *>(this) + 0x4B);
}

int32_t CC_THISCALL S4R_CPlant_ReturnByte4B(game::simulation::CPlant *self)
{
    const int32_t result = self->ReturnByte4B();
    S4R_NO_TAIL_JUMP();
    return result;
}

void game::simulation::CPlant::NoOpSlot8(int32_t unused)
{
    (void)unused;
}

void CC_THISCALL S4R_CPlant_NoOpSlot8(game::simulation::CPlant *self, int32_t unused)
{
    self->NoOpSlot8(unused);
    S4R_NO_TAIL_JUMP();
}
