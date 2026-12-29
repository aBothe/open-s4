/**
 * @file CMessageStacks.cpp
 * @brief CMessageStacks
 * @details
 *   CMessageStacks (CMessageStacks.hpp)
 */

/* CMessageStacks.cpp - CMessageStacks (CMessageStacks.hpp) */
#include "s4.h"
#include "util/Ftol.hpp"
#include "engine/IEventEngine.hpp"
#include "game/net/CMessageStacks.hpp"
#include "game/net/CNet_Event.hpp"
#include "Win32Imports.h"
using engine::CEvn_Logic;
using game::net::CMessageStack;
using game::net::CMessageStacks;

/* the x87 helpers of the original: _CIpow (0x5B060A, no C++ equivalent is used: the chain is repeated instruction by
 * instruction) and _ftol (util/Ftol.hpp). The global 0x66480C is the int that static_cast<unsigned>(::game::net::CMessageStacks::SyncPlayerMask()) names (CStateGame.hpp). */
static void *&kCIpow = s4r_slot_crt_cipow;
/* 0x6042F0: the double that the channel count is raised with (the name is a guess from the use) */
static const double &ChannelPowBase() { static const double value = 0x1p+1; /* 2 */ return value; }
#define X87_FADDP_ST1 ".byte 0xDE, 0xC1\n\t" /* faddp st(1), st: st(1) = st(1) + st(0), pop */
#define X87_CLOBBERS  "eax", "ecx", "edx", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)", "memory"

// Origin (inferred): compiler-generated from ordinary C++: CRT _CIpow call, fild/faddp, _ftol in Construct (0x57DCF0)
// Float to int: _ftol truncation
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
                     : [g] "m"(::game::net::CMessageStacks::SyncPlayerMask()), [two] "m"(ChannelPowBase()),
                       [t] "m"(scratch), [pow] "m"(kCIpow), [ftol] "m"(kFtol)
                     : X87_CLOBBERS);
    return rows == 1 ? 2 : rows;
}

/* 0x57DCF0 (thiscall, three stack arguments; ret 0xC; returns this): the constructor body (the compiler stores the vtable
 * first). Then the second argument, the rows (ChannelCount), the players, the result of 0x57DDE0 as a byte (the stacks are made
 * there), the counters. */
CMessageStacks::CMessageStacks(int players_, int reserved, int tick)
{
    reserved08  = reserved;
    channels    = ChannelCount(reserved);
    players     = players_;
    ready04     = MakeStacks();
    tick658     = tick;
    tick654     = tick + 1;
}

/* 0x57DDE0 (thiscall, no argument; ret 0; returns al). Rows are the channels (+0xC), each row has the players (+0x10) entries of
 * 4 bytes at this + 0x14 + 0x20 * channel. Each entry gets a new 0x1C-byte CMessageStack (operator new; the constructor returns it),
 * or 0 when the allocation gives 0. The loops read the counts again each time, as the original does. The original's SEH frame
 * (cleanup of the made objects while unwinding) is not reproduced. The result is (this + 0x14) != 0, which is always true. */
bool CMessageStacks::MakeStacks()
{
    for (int channel = 0; channel < channels; ++channel) {
        for (int player = 0; player < players; ++player) {
            void          *block = game_new(0x1C);
            CMessageStack *made  = NULL;
            if (block)
                made = reinterpret_cast<CMessageStack *>(block)->Construct();
            *At(channel, player) = made;
        }
    }
    return reinterpret_cast<uintptr_t>(this) + 0x14 != 0;
}

/* 0x57DF40 (thiscall, one stack argument: the event; ret 4). The event's tick is its extra word (+0x10) and its message number is the
 * handled byte (+0x14); the sender's index is its player byte minus one. The difference of the tick and tick658 (signed) decides:
 * negative means the message is old: the trace (0x664AB4: index, tick, number) is written and the result is 1 in the low byte. The
 * upper 24 bits of the original's eax are the trace's return there; the trace is the rebuilt S4R_Trace, so they are not kept (no caller
 * reads eax). Otherwise the event goes to the stack At(difference, index) through CMessageStack::Append (0x57D580, ret 4), and the
 * result is its eax (the stamp) with the low byte set to 1. */
uint32_t CMessageStacks::AddEvent(CEvn_Logic *ev)
{
    const uint32_t tick    = static_cast<uint32_t>(tick658);
    const int      index   = static_cast<int>(ev->player) - 1;
    const uint32_t msgTick = ev->extra;
    const int32_t  diff    = static_cast<int32_t>(msgTick - tick);
    if (diff < 0) {
        S4R_Trace("MsgStacks.cpp: Old msg discarded: index#%d, Tick %d, Msg# %d!", index, static_cast<int>(msgTick),
                  static_cast<int>(ev->handled));
        return 1u;
    }
    const uint32_t stamp = (*At(diff, index))->Append(ev);
    return (stamp & 0xFFFFFF00u) | 1u;
}

uint32_t CC_THISCALL S4R_CMessageStacks_AddEvent(CMessageStacks *self, CEvn_Logic *ev)
{
    const uint32_t result = self->AddEvent(ev);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CMessageStacks_MakeStacks(CMessageStacks *self)
{
    const bool result = self->MakeStacks();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x57E480 (thiscall, two stack arguments; ret 8). The original's eax is kept: the count when it is not positive (the loop is
 * skipped), else 0 after the loop. */
int CMessageStacks::SetTimers(int players_, uint32_t delay)
{
    if (players_ <= 0)
        return players_;
    for (int pl = 0; pl < players_; pl++) {
        const uint32_t stamp = static_cast<uint32_t>(winapi::winmm::timeGetTime()) + delay;
        for (int ch = 1; ch < channels; ch++)
            (*At(ch, pl))->stamp18 = stamp;
    }
    return 0;
}

CMessageStacks *CC_THISCALL S4R_CMessageStacks_Construct(CMessageStacks *self, int players, int reserved, int tick)
{
    new (self) CMessageStacks(players, reserved, tick);
    /* not a tail call: a jump at the end would hide this slot's ret 0xC from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return self; /* the original leaves this in eax */
}

int CC_THISCALL S4R_CMessageStacks_SetTimers(CMessageStacks *self, int players, uint32_t delay)
{
    const int r = self->SetTimers(players, delay);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x57E110 (thiscall, no argument; ret 0; returns true). For each player: the first channel's stack is saved, the channels 0 .. n-2
 * take the next channel's stack, the saved one goes to channel n-1 (state -1, then CMessageStack::Clear, 0x57D720). The original reads
 * the channel count again at each step; with a channel count below 2 there is no copy. */
bool CMessageStacks::ShiftChannels()
{
    for (int pl = 0; pl < players; ++pl) {
        CMessageStack *const first = *At(0, pl);
        for (int ch = 0; ch < channels - 1; ++ch)
            *At(ch, pl) = *At(ch + 1, pl);
        *At(channels - 1, pl) = first;
        CMessageStack *const last = *At(channels - 1, pl);
        last->state               = -1;
        last->Clear();
    }
    return true;
}

/* 0x57E0E0 (thiscall, two stack arguments: the channel, the player; ret 8; returns eax): the stack at (channel, player & 0xFF). The
 * row of a channel is 0x20 bytes (8 pointers, the player in the low byte). */
CMessageStack *CMessageStacks::Stack(int channel, int player)
{
    return *At(channel, player & 0xFF);
}

/* 0x57DFD0 (thiscall, one stack argument: out; ret 4; returns out). The first player whose channel-0 stack has a count (in order, the
 * loop stops there) gives its front event through CMessageStack::PopFront (0x57D5E0) into a local buffer of
 * 0x20 bytes. The copy: +4 to +0x17 (four dwords and the four bytes at +0x14), +0x18 (dword), +0x1C (word), +0x1F (byte) come
 * from the local; the player byte +0x1E is the player index + 1; +0x1D is not written. When no stack has a count, the event is the
 * empty one: vtable 0x603F70, type, wParam, lParam, extra, handled, logic18, logic1c and player are 0. The original also reads the
 * event engine's handle chain (0xA32A10) and writes it into +0x10, and the zero store that follows replaces it: the read is not
 * made here. */
engine::CEvn_Logic *CMessageStacks::FrontOfFirstBusyStack(engine::CEvn_Logic *out)
{
    CMessageStack *found = nullptr;
    int32_t        index = 0;
    for (int32_t i = 0; i < players; ++i) {
        CMessageStack *const s = *At(0, i);
        if (s->count != 0) {
            found = s;
            index = i;
            break;
        }
    }
    if (found == nullptr) {
        out->vtable  = reinterpret_cast<const void *>(static_cast<uintptr_t>(game::net::CNet_Event::kVtable));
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
    alignas(4) uint8_t local[0x20];
    found->PopFront(reinterpret_cast<CEvn_Logic *>(local));
    uint8_t *const d = reinterpret_cast<uint8_t *>(out);
    __builtin_memcpy(d + 0x04, local + 0x04, 0x14);
    __builtin_memcpy(d + 0x18, local + 0x18, 4);
    __builtin_memcpy(d + 0x1C, local + 0x1C, 2);
    d[0x1E] = static_cast<uint8_t>(index + 1);
    d[0x1F] = local[0x1F];
    out->vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(game::net::CNet_Event::kVtable));
    return out;
}

/* 0x57E180 (thiscall, one stack argument: the channel; ret 4; returns al). False at the first player whose stack has a count. */
bool CMessageStacks::ChannelEmpty(int channel)
{
    for (int pl = 0; pl < players; ++pl) {
        CMessageStack *const s = Stack(channel, pl);
        if (s->count != 0)
            return false;
    }
    return true;
}

/* 0x57E350 (thiscall, two stack arguments: the tick, the mask pointer; ret 8; returns al). The original keeps its result byte in the
 * first argument's slot, starting at 1. diff = tick - tick658 and now = timeGetTime() are taken first. For each player with a flag-0
 * channel-0 stack, the stack at (diff, player) is checked by CMessageStack::CountMatchesState (0x57D790); when the check fails, the result is 0
 * and the player's bit is set in *mask (the mask is not cleared). The original then reads the row-1 stack's stamp and compares
 * 71 * reserved08 + stamp with now (unsigned, jae skips): on the taken branch it sets the same bit again, so nothing changes. That
 * comparison is kept here as the reads it makes; the result is not used. */
bool CMessageStacks::CheckTick(int tick, uint32_t *mask)
{
    const int      diff = tick - tick658;
    const uint32_t now  = winapi::winmm::timeGetTime();
    bool           ok   = true;
    for (int pl = 0; pl < players; ++pl) {
        CMessageStack *const row0 = *At(0, pl);
        if (row0->flag != 0)
            continue;
        CMessageStack *const s = *At(diff, pl);
        if (s->CountMatchesState())
            continue;
        ok = false;
        *mask |= 1u << pl;
        const uint32_t timeout = static_cast<uint32_t>(reserved08) * 71u + (*At(1, pl))->stamp18;
        (void)(timeout < now); /* the original sets the same bit again here: no change */
    }
    return ok;
}

CMessageStack *CC_THISCALL S4R_CMessageStacks_Stack(CMessageStacks *self, int channel, int player)
{
    CMessageStack *const r = self->Stack(channel, player);
    S4R_NO_TAIL_JUMP();
    return r;
}

engine::CEvn_Logic *CC_THISCALL S4R_CMessageStacks_FrontOfFirstBusyStack(CMessageStacks *self, engine::CEvn_Logic *out)
{
    engine::CEvn_Logic *const r = self->FrontOfFirstBusyStack(out);
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CMessageStacks_ShiftChannels(CMessageStacks *self)
{
    const bool r = self->ShiftChannels();
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CMessageStacks_ChannelEmpty(CMessageStacks *self, int channel)
{
    const bool r = self->ChannelEmpty(channel);
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CMessageStacks_CheckTick(CMessageStacks *self, int tick, uint32_t *mask)
{
    const bool r = self->CheckTick(tick, mask);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x57E310 (thiscall, two stack arguments: the tick, the player; ret 8; returns al) (name is a guess; see the header). */
bool CMessageStacks::HasStateAt(int tick, uint8_t player)
{
    const int32_t diff = tick - tick658;
    if (diff < 1)
        return true;
    return (*At(diff, player))->state != -1;
}

/* 0x57DF90 (thiscall, one stack argument: the event; ret 4; returns al) (name is a guess; see the header). The original's scan
 * is the thiscall 0x57D7E0 with the message number as a byte argument. The index is player - 1 as a signed value, as in the original. */
bool CMessageStacks::HasQueuedMessage(CEvn_Logic *ev)
{
    const int32_t index = static_cast<int32_t>(ev->player) - 1;
    const int32_t diff  = static_cast<int32_t>(ev->extra - static_cast<uint32_t>(tick658));
    if (diff < 0 || diff > channels)
        return false;
    CMessageStack *const s = *At(diff, index);
    return S4R_CMessageStack_HasHandled(s, static_cast<uint32_t>(ev->handled)); /* 0x57D7E0 */
}

bool CC_THISCALL S4R_CMessageStacks_HasStateAt(CMessageStacks *self, int tick, uint32_t player)
{
    const bool r = self->HasStateAt(tick, static_cast<uint8_t>(player));
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CMessageStacks_HasQueuedMessage(CMessageStacks *self, CEvn_Logic *ev)
{
    const bool r = self->HasQueuedMessage(ev);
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

/* 0x57DD80 (thiscall, ret 0): the destructor body. Then for each row (channels) and each entry of the row (players) the stack's
   scalar deleting destructor is called through its slot 0 with flag 1 and the entry is cleared (only for entries that are not null). */
CMessageStacks::~CMessageStacks() noexcept(false)
{
    for (int ch = 0; ch < channels; ch++) {
        for (int pl = 0; pl < players; pl++) {
            CMessageStack **slot = At(ch, pl);
            if (*slot) {
                (*slot)->CallScalarDeleting(1);
                *slot = NULL;
            }
        }
    }
}

/* the original's slot 0 (0x57DD60) made directly: the destructor body, then game_delete when bit 0 of flags is set */
void CMessageStacks::CallScalarDeleting(uint32_t flags)
{
    this->CMessageStacks::~CMessageStacks();
    if (flags & 1)
        game_delete(this);
}

/* 0x57DD60 (thiscall, ret 4): the scalar deleting destructor; bit 0 of the flags deletes the object; returns this */
CMessageStacks *CC_THISCALL S4R_CMessageStacks_ScalarDeleting(CMessageStacks *self, uint32_t flags)
{
    self->CMessageStacks::~CMessageStacks();
    if (flags & 1)
        game_delete(self);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return self;
}

void CC_THISCALL S4R_CMessageStacks_DestructBody(CMessageStacks *self)
{
    self->CMessageStacks::~CMessageStacks();
    S4R_NO_TAIL_JUMP();
}
void CC_THISCALL S4R_CMessageStacks_ResetPlayer(CMessageStacks *self, int player) { self->ResetPlayer(player); }
void CC_THISCALL S4R_CMessageStacks_SetPlayerFlag(CMessageStacks *self, int player, uint8_t flag) { self->SetPlayerFlag(player, flag); }

/* 0x57E2D0 (thiscall, three stack arguments: tick, player, state; ret 0xC; returns eax). The listing compares tick - tick658 with 1
   (signed); below it, eax is that row and nothing else happens. Else the stack At(row, player & 0xFF) gets SetState(state & 0xFF)
   (CMessageStack::SetState, 0x57D770), and eax is its result. */
uint32_t CMessageStacks::SetStateAt(int32_t tick, uint32_t player, uint32_t state)
{
    const uint32_t row = static_cast<uint32_t>(tick) - static_cast<uint32_t>(tick658);
    if (static_cast<int32_t>(row) < 1)
        return row;
    CMessageStack *const stack = *At(static_cast<int32_t>(row), static_cast<int>(player & 0xFF));
    return stack->SetState(static_cast<int32_t>(state & 0xFF));
}

uint32_t CC_THISCALL S4R_CMessageStacks_SetStateAt(CMessageStacks *self, int32_t tick, uint32_t player, uint32_t state)
{
    const uint32_t r = self->SetStateAt(tick, player, state);
    S4R_NO_TAIL_JUMP();
    return r;
}
