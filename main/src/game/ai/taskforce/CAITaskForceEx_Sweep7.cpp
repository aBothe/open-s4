/* game/ai/taskforce/CAITaskForceEx_Sweep7.cpp - part of CAITaskForceEx (sweep slice 7): the destructor body at 0x50CB60 (and the same
 * code at 0x50CB90), which stores the vtable and continues in CAITaskForce::DtorBody. Namespace game::ai::taskforce. */
#include "engine/ExeImage.hpp"
#include "game/ai/taskforce/CAITaskForceEx.hpp"
#include "StoreVtable.hpp"

namespace game::ai::taskforce {

/* 0x50CB60 and 0x50CB90 (thiscall, no arguments; ret 0): mov [ecx], 0x5F6988; jmp 0x514720 (CAITaskForce::DtorBody). */
void CAITaskForceEx::SetVtableAndDtorBody()
{
    StoreVtable(this, reinterpret_cast<const void *>(EXE_ADDRESS(0x005F6988u)));
    DtorBody();
    S4R_NO_TAIL_JUMP();
}

} /* namespace game::ai::taskforce */

/* hook entry point of 0x50CB60 and 0x50CB90 (thiscall, no arguments; ret 0). */
void CC_THISCALL S4R_CAITaskForceEx_SetVtableAndDtorBody(game::ai::taskforce::CAITaskForceEx *self)
{
    self->SetVtableAndDtorBody();
    S4R_NO_TAIL_JUMP();
}
