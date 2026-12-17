/**
 * @file CGame_InitNetwork.cpp
 * @brief CGame_InitNetwork (global namespace): the destructor body and the scalar deleting destructor.
 */

/*
 * CGame_InitNetwork.cpp - the deleting destructor of CGame_InitNetwork (0x573940). Its body (0x573960) stores the base class
 * vtable (game::states::CGameState, 0x5D816C); the deleting destructor frees the object when bit 0 of the flags is set.
 */
#include "s4.h"
#include "CGame_InitNetwork.hpp"

/* the vtable of the base class game::states::CGameState (declared and hooked elsewhere) */
#define VTBL_CGameState ((const void *)0x005D816C)
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) ((void (CC_CDECL *)(void *))0x005AFEF6)((block))

void CGame_InitNetwork::DtorBody()
{
    *reinterpret_cast<const void **>(this) = VTBL_CGameState;
}

void *CGame_InitNetwork::DeletingDestructor(uint8_t flags)
{
    DtorBody();
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

void *CC_THISCALL S4R_CGame_InitNetwork_DeletingDestructor(CGame_InitNetwork *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
