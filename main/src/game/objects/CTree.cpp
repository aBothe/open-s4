/**
 * @file CTree.cpp
 * @brief CTree (namespace game::simulation)
 * @details
 *   CTree, partly rebuilt: the class word 0x412C30, the scalar deleting destructor 0x412C40 and the destructor helper 0x412C60. The constructor 0x412C70, load 0x412D00 (EH frames) and save 0x412DC0 stay original.
 */

/*
 * game/objects/CTree.cpp - the class word (0x412C30), the scalar deleting destructor (0x412C40) and the destructor helper (0x412C60)
 * of CTree (CTree.hpp).
 */
#include "s4.h"
#include "game/objects/CTree.hpp"
#include "game/CDecoObjects.hpp"
#include "game/objects/CDecoObject.hpp"

namespace game::simulation {

#define TREE_VTBL        ((void *)0x005C2E44)                 /* CTree */
#define TREE_CLASS_WORD  GAME_VAR(int, 0x00626CE0)            /* the dword returned by slot 0 */

/* 0x412C30 (thiscall, no arguments; ret 0): virtual slot 0 */
int CTree::ClassWord()
{
    return TREE_CLASS_WORD;
}

/* 0x412C60 (thiscall, no arguments; ret 0): the vtable store, then the decorative interface's destructor (0x40D800, a jump) */
void CTree::Destruct()
{
    vtbl = TREE_VTBL;
    /* the decorative objects share one destructor body (CDecoObject::DestructInterface); the layout of CTree is the same */
    reinterpret_cast<CDecoObject *>(this)->DestructInterface();
}

/* 0x412C40 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CTree *CTree::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        CDecoObjects::FreeBlock(this);
    return this;
}

}

int CC_THISCALL S4R_CTree_ClassWord(game::simulation::CTree *self) { return self->ClassWord(); }
game::simulation::CTree *CC_THISCALL S4R_CTree_ScalarDeleting(game::simulation::CTree *self, unsigned flags) { return self->ScalarDeleting(flags); }
void CC_THISCALL S4R_CTree_Destruct(game::simulation::CTree *self) { self->Destruct(); }

/* 0x413280 (thiscall, no arguments; ret 0; virtual slot 15): the constant 22 */
int32_t game::simulation::CTree::ReturnTwentyTwo()
{
    return 22;
}

int32_t CC_THISCALL S4R_CTree_ReturnTwentyTwo(game::simulation::CTree *self)
{
    const int32_t result = self->ReturnTwentyTwo();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x413240 (thiscall, one argument: the flag; ret 4; virtual slot 28): see CTree.hpp. The decorative fields are read through
   CDecoObject (the same layout): buildOver at +0x44, flag49 at +0x49; the word at +0x0C is the one LookupWord0C falls back to. */
int32_t game::simulation::CTree::ResolveWord0C(int32_t flag)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    const int32_t word = *reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(this) + 0x0C);
    const int32_t found = deco->LookupWord0C((flag & 0xFF) != 0);
    if (found == word)
        return found;
    if (static_cast<uint8_t>(deco->buildOver) != 0)
        return found;
    if (deco->flag49 == 1)
        return word;
    return 0;
}

int32_t CC_THISCALL S4R_CTree_ResolveWord0C(game::simulation::CTree *self, int32_t flag)
{
    const int32_t result = self->ResolveWord0C(flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x413230 (thiscall, one argument; ret 4; virtual slot 6): the constant 1 */
int32_t game::simulation::CTree::ReturnOne(int32_t unused)
{
    (void)unused;
    return 1;
}

int32_t CC_THISCALL S4R_CTree_ReturnOne(game::simulation::CTree *self, int32_t unused)
{
    const int32_t result = self->ReturnOne(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}
