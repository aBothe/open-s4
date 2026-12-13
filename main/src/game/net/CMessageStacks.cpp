/**
 * @file CMessageStacks.cpp
 * @brief CMessageStacks
 * @details
 *   CMessageStacks (CMessageStacks.hpp)
 */

/* CMessageStacks.cpp - CMessageStacks (CMessageStacks.hpp) */
#include "s4.h"
#include "game/net/CMessageStacks.hpp"
using game::net::CMessageStack;
using game::net::CMessageStacks;

/* 0x57E440 (ret 4) */
void CMessageStacks::ResetPlayer(int player)
{
    for (int ch = 0; ch < channels; ch++) {
        CMessageStack *s = *At(ch, player);
        s->state         = 0;
        s->Clear();
    }
}

/* 0x57E410 (ret 8) */
void CMessageStacks::SetPlayerFlag(int player, uint8_t flag)
{
    for (int ch = 0; ch < channels; ch++)
        (*At(ch, player))->flag = flag;
}

/* 0x57DD80 (thiscall, ret 0): the destructor body. The vtable is stored first; then for each row (channels) and each
   entry of the row (players) the stack's scalar deleting destructor is called through its slot 0 with flag 1 and the
   entry is cleared (only for entries that are not null). */
void CMessageStacks::DestructBody()
{
    vtable = VTBL_CMessageStacks;
    for (int ch = 0; ch < channels; ch++) {
        for (int pl = 0; pl < players; pl++) {
            CMessageStack **slot = At(ch, pl);
            if (*slot) {
                ((void (CC_THISCALL *)(void *, uint32_t))VFUNC((void *)*slot, 0))((void *)*slot, 1);
                *slot = NULL;
            }
        }
    }
}

/* 0x57DD60 (thiscall, ret 4): the scalar deleting destructor; bit 0 of the flags deletes the object; returns this */
CMessageStacks *CMessageStacks::ScalarDeleting(uint32_t flags)
{
    DestructBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

CMessageStacks *CC_THISCALL S4R_CMessageStacks_ScalarDeleting(CMessageStacks *self, uint32_t flags) { return self->ScalarDeleting(flags); }
void CC_THISCALL S4R_CMessageStacks_DestructBody(CMessageStacks *self) { self->DestructBody(); }
void CC_THISCALL S4R_CMessageStacks_ResetPlayer(CMessageStacks *self, int player) { self->ResetPlayer(player); }
void CC_THISCALL S4R_CMessageStacks_SetPlayerFlag(CMessageStacks *self, int player, uint8_t flag) { self->SetPlayerFlag(player, flag); }
