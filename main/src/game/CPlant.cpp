/*
 * game/CPlant.cpp - the class word (0x411AF0), the scalar deleting destructor (0x411B00) and the destructor helper (0x411BC0)
 * of CPlant (CPlant.hpp).
 */
#include "s4.h"
#include "game/CPlant.hpp"
#include "game/CDecoObject.hpp"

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
        DecoPoolFree(this);
    return this;
}

}

int CC_THISCALL S4R_CPlant_ClassWord(game::simulation::CPlant *self) { return self->ClassWord(); }
game::simulation::CPlant *CC_THISCALL S4R_CPlant_ScalarDeleting(game::simulation::CPlant *self, unsigned flags) { return self->ScalarDeleting(flags); }
void CC_THISCALL S4R_CPlant_Destruct(game::simulation::CPlant *self) { self->Destruct(); }
