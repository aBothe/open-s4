/**
 * @file CMessageStacks.cpp
 * @brief CMessageStacks
 * @details
 *   CMessageStacks (CMessageStacks.hpp)
 */

/* CMessageStacks.cpp - CMessageStacks (CMessageStacks.hpp) */
#include "s4.h"
#include "util/Ftol.hpp"
#include "game/net/CMessageStacks.hpp"
using game::net::CMessageStack;
using game::net::CMessageStacks;

/* the x87 helpers of the original: _CIpow (0x5B060A, no C++ equivalent is used: the chain is repeated instruction by
 * instruction) and _ftol (util/Ftol.hpp). The global 0x66480C is the int that g_syncPlayerMask names in CStateGame_Run.cpp. */
static void *const kCIpow = (void *)0x005B060A;
#define X87_FADDP_ST1 ".byte 0xDE, 0xC1\n\t" /* faddp st(1), st: st(1) = st(1) + st(0), pop */
#define X87_CLOBBERS  "eax", "ecx", "edx", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)", "memory"

/* the rows of Construct: (int)(_CIpow(the int at 0x66480C, 2.0) + (2 * reserved + 1)), truncated by _ftol; 1 becomes 2.
 * The x87 order is the original's: fild, fld, call _CIpow, fild of the integer, faddp, call _ftol (it pops). */
static int ChannelCount(int reserved)
{
    const int32_t scratch = static_cast<int32_t>(static_cast<uint32_t>(reserved) * 2u + 1u);
    int32_t       rows;
    __asm__ volatile("fildl  %[g]\n\t"
                     "fldl   %[two]\n\t"
                     "calll  *%[pow]\n\t"
                     "fildl  %[t]\n\t" X87_FADDP_ST1
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[rows]\n\t"
                     : [rows] "=m"(rows)
                     : [g] "m"(GAME_VAR(int32_t, 0x0066480C)), [two] "m"(GAME_VAR(double, 0x006042F0)),
                       [t] "m"(scratch), [pow] "m"(kCIpow), [ftol] "m"(kFtol)
                     : X87_CLOBBERS);
    return rows == 1 ? 2 : rows;
}

/* 0x57DCF0 (thiscall, three stack arguments; ret 0xC; returns this): the constructor body. The vtable first, then the second
 * argument, the rows (ChannelCount), the players, the result of 0x57DDE0 as a byte (the stacks are made there), the counters. */
CMessageStacks *CMessageStacks::Construct(int players_, int reserved, int tick)
{
    vtable      = VTBL_CMessageStacks;
    reserved08  = reserved;
    channels    = ChannelCount(reserved);
    players     = players_;
    ready04     = ((uint8_t(CC_THISCALL *)(void *))0x0057DDE0)(this);
    tick658     = tick;
    tick654     = tick + 1;
    return this;
}

/* 0x57E480 (thiscall, two stack arguments; ret 8). The original's eax is kept: the count when it is not positive (the loop is
 * skipped), else 0 after the loop. */
int CMessageStacks::SetTimers(int players_, uint32_t delay)
{
    if (players_ <= 0)
        return players_;
    for (int pl = 0; pl < players_; pl++) {
        const uint32_t stamp = static_cast<uint32_t>(((uint32_t(CC_STDCALL *)(void))IAT_PTR(0x005C194C))()) + delay;
        for (int ch = 1; ch < channels; ch++)
            (*At(ch, pl))->stamp18 = stamp;
    }
    return 0;
}

CMessageStacks *CC_THISCALL S4R_CMessageStacks_Construct(CMessageStacks *self, int players, int reserved, int tick)
{
    CMessageStacks *r = self->Construct(players, reserved, tick);
    /* not a tail call: a jump at the end would hide this slot's ret 0xC from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

int CC_THISCALL S4R_CMessageStacks_SetTimers(CMessageStacks *self, int players, uint32_t delay)
{
    const int r = self->SetTimers(players, delay);
    S4R_NO_TAIL_JUMP();
    return r;
}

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
