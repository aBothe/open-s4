/* game/ai/taskforce/CAITaskForceEx_Sweep7.cpp - part of CAITaskForceEx (sweep slice 7): the destructor body at 0x50CB60 (and the same
 * code at 0x50CB90). The original stored the vtable and continued in CAITaskForce::DtorBody; the C++ vptr is set by the
 * construction now, so only the body runs. Namespace game::ai::taskforce. */
#include "game/ai/taskforce/CAITaskForceEx.hpp"

/* 0x50CB60 and 0x50CB90 (thiscall, no arguments; ret 0): the destructor body of the Ex class (CAITaskForce::DtorBody, 0x514720) */
void CC_THISCALL S4R_CAITaskForceEx_SetVtableAndDtorBody(game::ai::taskforce::CAITaskForceEx *self)
{
    self->CAITaskForce::DtorBody();
    S4R_NO_TAIL_JUMP();
}
