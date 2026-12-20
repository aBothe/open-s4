/**
 * @file CInputProcessor_Slots.cpp
 * @brief game::CInputProcessor, the handler slots of the table at +4 (kBlockStores in CInputProcessor.cpp): small handlers
 * @details
 *   EmptySelectionReturnFalse (0x4AF330, slot 8): EmptySelection (0x4AF560), returns false.
 *   SetSelectionModeTen (0x4B0760, slot 332): the mode at +0x50 becomes 10, returns true.
 *   StoreArgumentDword (0x4ACB10, slot 168): this+0x14 = the dword at the argument's +8, returns true.
 *   All are thiscall with one stack argument (ret 4).
 */
#include "s4.h"
#include "CInputProcessor.hpp"

namespace game {

/* 0x4AF330 (slot 8; thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::EmptySelectionReturnFalse(int)
{
    EmptySelection();
    return false;
}

/* 0x4B0760 (slot 332; thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::SetSelectionModeTen(int)
{
    selectionMode = 10;
    return true;
}

/* 0x4ACB10 (slot 168; thiscall, one stack argument; ret 4) */
bool CInputProcessor::StoreArgumentDword(const uint8_t *source)
{
    *reinterpret_cast<int *>(reinterpret_cast<uint8_t *>(this) + 0x14) = *reinterpret_cast<const int *>(source + 8);
    return true;
}

/* 0x4AAA70 (slot 12; thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::ReturnTrue(int)
{
    return true;
}

/* 0x4AE1C0 (slot 140) and 0x4AE250 (slot 124) (thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::ReturnFalse(int)
{
    return false;
}

}

bool CC_THISCALL S4R_CInputProcessor_EmptySelectionReturnFalse(game::CInputProcessor *self, int unused)
{
    const bool r = self->EmptySelectionReturnFalse(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SetSelectionModeTen(game::CInputProcessor *self, int unused)
{
    const bool r = self->SetSelectionModeTen(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_StoreArgumentDword(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->StoreArgumentDword(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_ReturnTrue(game::CInputProcessor *self, int unused)
{
    const bool r = self->ReturnTrue(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_ReturnFalse140(game::CInputProcessor *self, int unused)
{
    const bool r = self->ReturnFalse(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_ReturnFalse124(game::CInputProcessor *self, int unused)
{
    const bool r = self->ReturnFalse(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}
