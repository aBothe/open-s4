/*
 * game/objects/CMushroom.cpp - the class word (0x4114A0), the scalar deleting destructor (0x4114B0) and the destructor helper (0x411560)
 * of CMushroom (CMushroom.hpp).
 */
#include "s4.h"
#include "game/objects/CMushroom.hpp"
#include "game/CDecoObjects.hpp"
#include "game/objects/CDecoObject.hpp"

namespace game::simulation {

#define MUSHROOM_VTBL        ((void *)0x005C2910)              /* CMushroom */
#define MUSHROOM_CLASS_WORD  GAME_VAR(int, 0x00626C64)         /* the dword returned by slot 0 */

/* 0x4114A0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CMushroom::ClassWord()
{
    return MUSHROOM_CLASS_WORD;
}

/* 0x411560 (thiscall, no arguments; ret 0): the vtable store, then the decorative interface's destructor (0x40D800, a jump) */
void CMushroom::Destruct()
{
    vtbl = MUSHROOM_VTBL;
    reinterpret_cast<CDecoObject *>(this)->DestructInterface();
}

/* 0x4114B0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CMushroom *CMushroom::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        CDecoObjects::FreeBlock(this);
    return this;
}

}

int CC_THISCALL S4R_CMushroom_ClassWord(game::simulation::CMushroom *self) { return self->ClassWord(); }
game::simulation::CMushroom *CC_THISCALL S4R_CMushroom_ScalarDeleting(game::simulation::CMushroom *self, unsigned flags) { return self->ScalarDeleting(flags); }
void CC_THISCALL S4R_CMushroom_Destruct(game::simulation::CMushroom *self) { self->Destruct(); }
