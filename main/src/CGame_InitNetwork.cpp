/**
 * @file CGame_InitNetwork.cpp
 * @brief CGame_InitNetwork (global namespace): the destructor body and the scalar deleting destructor.
 */

/*
 * CGame_InitNetwork.cpp - the deleting destructor of CGame_InitNetwork (0x573940). Its body (0x573960) stores the base class
 * vtable (game::states::CGameState, 0x5D816C); the deleting destructor frees the object when bit 0 of the flags is set.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/states/StateFactories.hpp"
#include "game/GameState.hpp"
#include "CGame_InitNetwork.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/net/CNetGame.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/StateList.hpp"

/* the vtable of the base class game::states::CGameState (declared and hooked elsewhere) */
#define VTBL_CGameState ((const void *)EXE_ADDRESS(0x005D816C))
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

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

namespace {

/* a queue entry (0x10 bytes, from the allocator 0x5B0242): two links and a GameState at +8 (the state factory STATE_GAME,
 * 0x4C4850, and the parameter 0 at +0xC) */
struct Entry {
    void *link0;
    void *link4;
    ::GameState payload;
};
static_assert(sizeof(Entry) == 0x10, "a queue entry is 0x10 bytes");
static_assert(offsetof(Entry, payload) == 8, "the payload state is at +8");

/* 0x7B93CC: the queue object (its +4 is the last entry) */
struct EntryQueue {
    uint32_t unknown00;
    Entry *tail;
};

/* 0x5B0242 (cdecl, one argument: the byte count): operator new */
#define QUEUE_ALLOC(bytes) msvc6::OperatorNew(bytes)

/* 0x7B93CC as the entry queue (the same word is the state list's end sentinel, typed StateNode * in game::StateList) */
EntryQueue *&Queue() { return GAME_VAR(EntryQueue *, EXE_ADDRESS(0x007B93CC)); }

/* 0xA31270: the frame counter of PumpFrame */
int32_t &FrameCounter() { return GAME_VAR(int32_t, EXE_ADDRESS(0x00A31270)); }

} /* namespace */

/* 0x573970 (see the header): the frame counter. The count is stored before the compare, as in the original. */
bool CGame_InitNetwork::PumpFrame()
{
    int32_t &frames = FrameCounter();
    frames = static_cast<int32_t>(static_cast<uint32_t>(frames) + 1u);
    if (frames > 1000) {
        engine::IGfxEngine *const gfx = engine::IGfxEngine::Current();
        frames = 0;
        gfx->ShowFrame();
    }
    game::net::CNetGame *const net = game::net::CNetGame::Current();
    if (net != nullptr)
        net->Poll();
    return true;
}

bool CC_THISCALL S4R_CGame_InitNetwork_PumpFrame(CGame_InitNetwork *self)
{
    const bool r = self->PumpFrame();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x5739B0 (see the header): the entry is linked the way the original does it, in this order: the first word is the list head
 * (or the entry itself when there is no head), the old last entry (or the new one) is the entry's second link, the head's
 * last entry becomes the new one, and the old last entry's first link points at the new one. */
bool CGame_InitNetwork::HandleMessage(const void *message)
{
    const uint32_t kind = static_cast<const uint32_t *>(message)[1];
    if (kind == 0xFA1u)
        return true;
    if (kind != 0x18u)
        return false;
    EntryQueue *const queue = Queue();
    Entry *oldTail = queue->tail;
    Entry *const entry = static_cast<Entry *>(QUEUE_ALLOC(0x10u));
    entry->link0 = (queue != nullptr) ? static_cast<void *>(queue) : static_cast<void *>(entry);
    if (oldTail == nullptr)
        oldTail = entry;
    entry->link4 = oldTail;
    queue->tail = entry;
    static_cast<Entry *>(entry->link4)->link0 = entry;
    if (reinterpret_cast<uintptr_t>(entry) + 8u != 0u) {
        entry->payload.factory = STATE_GAME;
        entry->payload.param = 0;
    }
    ::game::StateList::Count() += 1;
    ::game::CGameStateHandler::StateListChanged() = 1;
    return true;
}

bool CC_THISCALL S4R_CGame_InitNetwork_HandleMessage(CGame_InitNetwork *self, const void *message)
{
    const bool r = self->HandleMessage(message);
    S4R_NO_TAIL_JUMP();
    return r;
}
