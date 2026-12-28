/* game/net/CMessageStacks.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CMESSAGESTACKS_HPP
#define S4R_CMESSAGESTACKS_HPP

#include "msvc6.h"
#include "game/net/CMessageStack.hpp"

namespace engine {
struct CEvn_Logic;
}

/* CMessageStacks.cpp */

/* The message stacks of all players of the session (host + 0x14; the name is a guess): per channel (+0xC
   channels) one stack per player; also the tick counters of the session. */
#define VTBL_CMessageStacks ((const void *)EXE_ADDRESS(0x006042FC))

namespace game::net {
struct CMessageStacks {
    /* 0x0066480C: the mask of the players that take part in the sync check (signed dword) */
    static int32_t &SyncPlayerMask() { return GAME_VAR(int32_t, EXE_ADDRESS(0x0066480C)); }
    const void     *vtable;         /* +0x00: VTBL_CMessageStacks (RTTI CMsgStacks) */
    uint8_t         ready04;        /* +0x04: the result of 0x57DDE0 (the stacks are made), stored by Construct */
    char            pad05[3];
    int             reserved08;     /* +0x08: the second argument of Construct (CGameHost passes timeDelayMs / 71; its use is not known) */
    int             channels;       /* +0x0C: the rows (the outer count of the destructor body) */
    int             players;        /* +0x10: the entries of a row (the inner count of the destructor body) */
    char            stacks14[0x654 - 0x14]; /* +0x14: the stacks, [channel][player], 0x20 bytes per channel; see At() */
    int             tick654;        /* +0x654: the counter Tick() returns (Construct sets it to the tick argument + 1) */
    int             tick658;        /* +0x658: the counter Tick2() returns (Construct sets it to the tick argument) */

    /* +0x14: the stacks, [channel][player], 0x20 bytes per channel (up to the counters at +0x654) */
    CMessageStack **At(int channel, int player) { return (CMessageStack **)((char *)this + 0x14 + 0x20 * channel + 4 * player); }

    /* 0x57DCF0 (thiscall, three stack arguments: the players, reserved, tick; ret 0xC; returns this): the rows are the x87
     * value of ChannelCount (1 becomes 2), the stacks are made by 0x57DDE0 (its result goes to ready04), the counters are set. */
    CMessageStacks *Construct(int playerCount, int reserved, int tick);
    /* 0x57DDE0 (thiscall, no stack argument; ret 0; returns al): every entry of the rows (channels x players) gets a new CMessageStack
     * (operator new 0x1C, then its constructor 0x57D4B0; a failed new leaves 0). The result is (this + 0x14) != 0, so true. */
    bool MakeStacks();
    /* 0x57DF40 (thiscall, one stack argument: the event, a CEvn_Logic; ret 4; returns eax): the event's tick (extra) before the
     * current tick (tick658) is discarded with a trace; otherwise it goes to the stack of channel (tick - current) and player
     * (event's player - 1) through CMessageStack::Append (0x57D580). */
    uint32_t AddEvent(engine::CEvn_Logic *ev);
    /* 0x57E480 (thiscall, two stack arguments: the player count, the delay; ret 8): for each player, the stacks of the channels
     * 1 .. channels-1 get the stamp timeGetTime() + delay. Returns the count when it is not positive, else 0 (eax of the original). */
    int  SetTimers(int playerCount, uint32_t delay);

    CMessageStacks *ScalarDeleting(uint32_t flags); /* 0x57dd60 (ret 4): slot 0; bit 0 of flags deletes the object */
    /* vtable slot 0 (thiscall, one argument: the flags; ret 4): ScalarDeleting */
    void CallScalarDeleting(uint32_t flags) { ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(this, 0))(this, flags); }
    void DestructBody();                         /* 0x57dd80 (ret 0): the vtable, then every stack is destroyed and its pointer cleared */
    void ResetPlayer(int player);                /* 0x57e440 (ret 4): empty the player's stacks */
    void SetPlayerFlag(int player, uint8_t flag); /* 0x57e410 (ret 8): CMessageStack::flag in all channels */
    /* 0x57e2d0 (thiscall, three stack arguments: tick, player, state; ret 0xC; returns eax): the row is tick - tick658. When it is below 1
       (signed) eax is the row and nothing happens. Else the stack At(row, player & 0xFF) gets SetState(state & 0xFF), and eax is its
       result (timeGetTime). */
    uint32_t SetStateAt(int32_t tick, uint32_t player, uint32_t state);
    /* 0x57e110 (thiscall, no argument; ret 0; returns true in al): for each player, the stack of channel 0 moves to the last channel,
       the others move down one channel; that stack gets state -1 and is cleared (0x57D720). */
    bool ShiftChannels();
    /* 0x57e0e0 (thiscall, two stack arguments: the channel, the player (its low byte); ret 8; returns the stack pointer in eax):
       the stack at At(channel, player & 0xFF). */
    CMessageStack *Stack(int channel, int player);
    /* 0x57dfd0 (thiscall, one stack argument: out; ret 4; returns out): the first player (in order) whose channel-0 stack has a count
       gets the front event of that stack (CMessageStack::PopFront, 0x57D5E0, fills a local copy) in out: the copy's +4 to +0x17, +0x18 and
       +0x1C and +0x1F come from the local, the player byte +0x1E is the player index + 1. When no stack has a count, out is set to
       an empty event (vtable 0x603F70, type, wParam, lParam, extra, handled, logic18, logic1c and player zero; +0x1D, +0x15..+0x17,
       +0x1F are not written). The chain through the event engine handle (0xA32A10) that the original reads is overwritten by zero. */
    engine::CEvn_Logic *FrontOfFirstBusyStack(engine::CEvn_Logic *out);
    /* 0x57e1c0 (thiscall, one stack argument: out; ret 4; returns out): a second copy of FrontOfFirstBusyStack that reaches each
       channel-0 stack through Stack (0x57E0E0) and copies the popped event with CopyTo. Same result as FrontOfFirstBusyStack.
       CMessageStacks_FrontViaStack.cpp */
    engine::CEvn_Logic *FrontOfFirstBusyStackViaStack(engine::CEvn_Logic *out);
    /* 0x57e180 (thiscall, one stack argument: the channel; ret 4; returns al): true when every player's stack of the channel is
       empty (count 0). */
    bool ChannelEmpty(int channel);
    /* 0x57e350 (thiscall, two stack arguments: the tick, the mask pointer; ret 8; returns al): the result starts true. For each player
       whose channel-0 stack has flag 0, the stack at channel (tick - tick658) is checked by CMessageStack::CountMatchesState (0x57D790); when that fails,
       the result is false and bit player is set in *mask. The mask is never cleared here. */
    bool CheckTick(int tick, uint32_t *mask);
    /* 0x57e310 (thiscall, two stack arguments: the tick, the player (its low byte); ret 8; returns al) (name is a guess): with
       diff = tick - tick658 below 1 the result is true; else it is the stack At(diff, player) whose state (+0x10) is not -1. */
    bool HasStateAt(int tick, uint8_t player);
    /* 0x57df90 (thiscall, one stack argument: the event; ret 4; returns al) (name is a guess): false when the event's tick (extra)
       minus tick658 is below 0 or above the channel count; else the stack At(diff, player - 1) is searched for the event's message
       number (handled) by the list scan at 0x57d7e0 (a thiscall with one byte argument, ret 4). */
    bool HasQueuedMessage(engine::CEvn_Logic *ev);
    int  Tick() const { return tick654; }        /* used by CGameHost::Tick */
    int  Tick2() const { return tick658; }
};
static_assert(sizeof(CMessageStacks) == 0x65C, "CMessageStacks: game_new(0x65C) in CNetGame");
static_assert(offsetof(CMessageStacks, channels) == 0x0C, "CMessageStacks::channels");
static_assert(offsetof(CMessageStacks, players) == 0x10, "CMessageStacks::players");
static_assert(offsetof(CMessageStacks, tick654) == 0x654, "CMessageStacks::tick654");
static_assert(offsetof(CMessageStacks, tick658) == 0x658, "CMessageStacks::tick658");
}

void CC_THISCALL S4R_CMessageStacks_ResetPlayer(game::net::CMessageStacks *self, int player);
void CC_THISCALL S4R_CMessageStacks_SetPlayerFlag(game::net::CMessageStacks *self, int player, uint8_t flag);
uint32_t CC_THISCALL S4R_CMessageStacks_SetStateAt(game::net::CMessageStacks *self, int32_t tick, uint32_t player, uint32_t state); /* 0x57e2d0 (ret 0xC) */
game::net::CMessageStacks *CC_THISCALL S4R_CMessageStacks_ScalarDeleting(game::net::CMessageStacks *self, uint32_t flags); /* 0x57dd60 */
void CC_THISCALL S4R_CMessageStacks_DestructBody(game::net::CMessageStacks *self);                                        /* 0x57dd80 */
game::net::CMessageStacks *CC_THISCALL S4R_CMessageStacks_Construct(game::net::CMessageStacks *self, int players, int reserved, int tick); /* 0x57dcf0 (ret 0xC) */
int CC_THISCALL S4R_CMessageStacks_SetTimers(game::net::CMessageStacks *self, int players, uint32_t delay);                /* 0x57e480 (ret 8) */
bool CC_THISCALL S4R_CMessageStacks_MakeStacks(game::net::CMessageStacks *self);                                          /* 0x57dde0 (ret 0) */
uint32_t CC_THISCALL S4R_CMessageStacks_AddEvent(game::net::CMessageStacks *self, engine::CEvn_Logic *ev);               /* 0x57df40 (ret 4) */
bool CC_THISCALL S4R_CMessageStacks_ShiftChannels(game::net::CMessageStacks *self);                                    /* 0x57e110 (ret 0) */
bool CC_THISCALL S4R_CMessageStacks_ChannelEmpty(game::net::CMessageStacks *self, int channel);                        /* 0x57e180 (ret 4) */
bool CC_THISCALL S4R_CMessageStacks_CheckTick(game::net::CMessageStacks *self, int tick, uint32_t *mask);             /* 0x57e350 (ret 8) */
game::net::CMessageStack *CC_THISCALL S4R_CMessageStacks_Stack(game::net::CMessageStacks *self, int channel, int player); /* 0x57e0e0 (ret 8) */
engine::CEvn_Logic *CC_THISCALL S4R_CMessageStacks_FrontOfFirstBusyStack(game::net::CMessageStacks *self, engine::CEvn_Logic *out); /* 0x57dfd0 (ret 4) */
engine::CEvn_Logic *CC_THISCALL S4R_CMessageStacks_FrontOfFirstBusyStackViaStack(game::net::CMessageStacks *self, engine::CEvn_Logic *out); /* 0x57e1c0 (ret 4) */
bool CC_THISCALL S4R_CMessageStacks_HasStateAt(game::net::CMessageStacks *self, int tick, uint32_t player); /* 0x57e310 (ret 8) */
bool CC_THISCALL S4R_CMessageStacks_HasQueuedMessage(game::net::CMessageStacks *self, engine::CEvn_Logic *ev); /* 0x57df90 (ret 4) */

#endif
