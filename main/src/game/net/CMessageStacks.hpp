/* game/net/CMessageStacks.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CMESSAGESTACKS_HPP
#define S4R_CMESSAGESTACKS_HPP

#include "msvc6.h"
#include "game/net/CMessageStack.hpp"

/* CMessageStacks.cpp */

/* The message stacks of all players of the session (host + 0x14; the name is a guess): per channel (+0xC
   channels) one stack per player; also the tick counters of the session. */
#define VTBL_CMessageStacks ((const void *)0x006042FC)

namespace game::net {
struct CMessageStacks {
    const void     *vtable;         /* +0x00: VTBL_CMessageStacks (RTTI CMsgStacks) */
    char           pad04[8];
    int            channels;       /* +0x0C: the rows (the outer count of the destructor body) */
    int            players;        /* +0x10: the entries of a row (the inner count of the destructor body) */
    /* +0x14: the stacks, [channel][player], 0x20 bytes per channel (up to the counters at +0x654) */
    CMessageStack **At(int channel, int player) { return (CMessageStack **)((char *)this + 0x14 + 0x20 * channel + 4 * player); }

    CMessageStacks *ScalarDeleting(uint32_t flags); /* 0x57dd60 (ret 4): slot 0; bit 0 of flags deletes the object */
    void DestructBody();                         /* 0x57dd80 (ret 0): the vtable, then every stack is destroyed and its pointer cleared */
    void ResetPlayer(int player);                /* 0x57e440 (ret 4): empty the player's stacks */
    void SetPlayerFlag(int player, uint8_t flag); /* 0x57e410 (ret 8): CMessageStack::flag in all channels */
    int  Tick() const { return *(const int *)((const char *)this + 0x654); }  /* used by CGameHost::Tick */
    int  Tick2() const { return *(const int *)((const char *)this + 0x658); }
};
}

void CC_THISCALL S4R_CMessageStacks_ResetPlayer(game::net::CMessageStacks *self, int player);
void CC_THISCALL S4R_CMessageStacks_SetPlayerFlag(game::net::CMessageStacks *self, int player, uint8_t flag);
game::net::CMessageStacks *CC_THISCALL S4R_CMessageStacks_ScalarDeleting(game::net::CMessageStacks *self, uint32_t flags); /* 0x57dd60 */
void CC_THISCALL S4R_CMessageStacks_DestructBody(game::net::CMessageStacks *self);                                        /* 0x57dd80 */

#endif
