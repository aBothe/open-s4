/*
 * game/CDecoObject.cpp - the simple virtual slots of CDecoObject (CDecoObject.hpp): 0x40DB30 (slot 0), 0x40DB00 (slot 6),
 * 0x40DB10 (slot 8), 0x40DB20 (slot 10) and 0x40DAF0 (slot 25).
 */
#include "s4.h"
#include "game/CDecoObject.hpp"

namespace game {

#define DECO_CLASS_WORD GAME_VAR(int, 0x00626AD0)   /* the dword returned by slot 0 (its meaning is not known) */

/* 0x40DB30 (thiscall, no arguments; ret 0): virtual slot 0 */
int CDecoObject::ClassWord()
{
    return DECO_CLASS_WORD;
}

/* 0x40DB00 (thiscall, one argument; ret 4): virtual slot 6 */
int CDecoObject::ReturnOneArg(int unused)
{
    (void)unused;
    return 1;
}

/* 0x40DB10 (thiscall, one argument; ret 4): virtual slot 8 */
void CDecoObject::NoOpArg(int unused)
{
    (void)unused;
}

/* 0x40DB20 (thiscall, no arguments; ret 0): virtual slot 10 */
int CDecoObject::ReturnOne()
{
    return 1;
}

/* 0x40DAF0 (thiscall, no arguments; ret 0): virtual slot 25 */
void CDecoObject::NoOpSlot25()
{
}

}

/* the hook entries (thiscall) */
uint32_t CC_THISCALL S4R_CDecoObject_ClassWord(game::CDecoObject *self) { return self->ClassWord(); }
int CC_THISCALL S4R_CDecoObject_ReturnOneArg(game::CDecoObject *self, int unused) { return self->ReturnOneArg(unused); }
void CC_THISCALL S4R_CDecoObject_NoOpArg(game::CDecoObject *self, int unused) { self->NoOpArg(unused); }
int CC_THISCALL S4R_CDecoObject_ReturnOne(game::CDecoObject *self) { return self->ReturnOne(); }
void CC_THISCALL S4R_CDecoObject_NoOpSlot25(game::CDecoObject *self) { self->NoOpSlot25(); }
