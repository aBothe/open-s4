/* CMessageStacks_FrontViaStack.cpp - CMessageStacks::FrontOfFirstBusyStackViaStack (0x57E1C0): a second copy of the search of
   CMessageStacks::FrontOfFirstBusyStack (0x57DFD0). It reaches each player's channel-0 stack through CMessageStacks::Stack
   (0x57E0E0) instead of At(), and copies the popped event with CEvn_Logic::CopyTo (0x57C0B0). */
#include "msvc6.h"
#include "engine/IEventEngine.hpp"
#include "game/net/CMessageStacks.hpp"
using engine::CEvn_Logic;
using game::net::CMessageStack;
using game::net::CMessageStacks;

static_assert(sizeof(CEvn_Logic) == 0x20, "CEvn_Logic is 0x20 bytes: the popped event buffer of 0x57E1C0 is that size");

/* 0x57E1C0 (thiscall, one stack argument: out; ret 4; returns out in eax). The first player (in order) whose channel-0 stack has a
   count gives its front event: CMessageStack::PopFront (0x57D5E0) fills a local event, which CopyTo (0x57C0B0) copies to out.
   When no stack has a count, out becomes the empty event: the CEvn_Event vtable that EventEngine.dll exports, type, wParam, lParam, extra, handled, logic18,
   logic1c and player are 0. The padding bytes +0x15..+0x17 and +0x1D, +0x1F of out are left as they are, as in the listing.
   The original also reads the event engine's handle chain (0xA32A10) and then overwrites its result with zero; the reads
   are left out here. */
engine::CEvn_Logic *CMessageStacks::FrontOfFirstBusyStackViaStack(engine::CEvn_Logic *out)
{
    for (int player = 0; player < players; ++player) {
        CMessageStack *const stack = Stack(0, player);
        if (stack->count != 0) {
            alignas(4) uint8_t popped[sizeof(CEvn_Logic)];
            stack->PopFront(reinterpret_cast<CEvn_Logic *>(popped));
            CEvn_Logic::CopyTo(out, popped);
            return out;
        }
    }

    /* the original stores CEvn_Event's vtable in this empty event; only its fields are read, so it is a CEvn_Logic here */
    ::new (static_cast<void *>(out)) CEvn_Logic(CEvn_Logic::Unfilled{});
    out->type    = 0;
    out->wParam  = 0;
    out->lParam  = 0;
    out->extra   = 0;
    out->handled = 0;
    out->logic18 = 0;
    out->logic1c = 0;
    out->player  = 0;
    return out;
}

engine::CEvn_Logic *CC_THISCALL S4R_CMessageStacks_FrontOfFirstBusyStackViaStack(CMessageStacks *self, engine::CEvn_Logic *out)
{
    engine::CEvn_Logic *const result = self->FrontOfFirstBusyStackViaStack(out);
    S4R_NO_TAIL_JUMP();
    return result;
}
