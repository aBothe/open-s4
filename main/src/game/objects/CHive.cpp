/*
 * game/objects/CHive.cpp - the class word (0x410C50), the scalar deleting destructor (0x410C60) and the destructor helper (0x410CE0)
 * of CHive (CHive.hpp).
 */
#include "s4.h"
#include "game/objects/CHive.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/objects/CDecoObject.hpp"

namespace game::simulation {

#define HIVE_VTBL        ((void *)0x005C27C4)                  /* CHive */
#define HIVE_CLASS_WORD  GAME_VAR(int, 0x00626C48)             /* the dword returned by slot 0 */

/* 0x410C50 (thiscall, no arguments; ret 0): virtual slot 0 */
int CHive::ClassWord()
{
    return HIVE_CLASS_WORD;
}

/* 0x410CE0 (thiscall, no arguments; ret 0): the vtable store, then the decorative interface's destructor (0x40D800, a jump) */
void CHive::Destruct()
{
    vtbl = HIVE_VTBL;
    reinterpret_cast<CDecoObject *>(this)->DestructInterface();
}

/* 0x410C60 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CHive *CHive::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        CDecoObjects::FreeBlock(this);
    return this;
}

}

int CC_THISCALL S4R_CHive_ClassWord(game::simulation::CHive *self) { return self->ClassWord(); }
game::simulation::CHive *CC_THISCALL S4R_CHive_ScalarDeleting(game::simulation::CHive *self, unsigned flags) { return self->ScalarDeleting(flags); }
void CC_THISCALL S4R_CHive_Destruct(game::simulation::CHive *self) { self->Destruct(); }

/* 0x411260 (thiscall, one argument; ret 4; virtual slot 6): the constant 1 */
int32_t game::simulation::CHive::ReturnOne(int32_t unused)
{
    (void)unused;
    return 1;
}

int32_t CC_THISCALL S4R_CHive_ReturnOne(game::simulation::CHive *self, int32_t unused)
{
    const int32_t result = self->ReturnOne(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}
