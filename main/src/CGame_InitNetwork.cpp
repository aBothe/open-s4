/**
 * @file CGame_InitNetwork.cpp
 * @brief CGame_InitNetwork (global namespace): the destructor body and the scalar deleting destructor.
 */

/*
 * CGame_InitNetwork.cpp - the deleting destructor body (0x573940) and the two slots of the state: Run (PumpFrame, 0x573970)
 * and HandleEvent (HandleMessage, 0x5739B0). The vptr is set by the C++ constructor (base CGameState, then this class).
 */
#include "msvc6.h"
#include "game/states/StateFactories.hpp"
#include "game/GameState.hpp"
#include "CGame_InitNetwork.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/net/CNetGame.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/StateList.hpp"

/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

/* 0x573940 (thiscall, one stack argument; ret 4; returns this): the destructor, then the block is freed when bit 0 is set */
void *CGame_InitNetwork::DeletingDestructor(uint8_t flags)
{
    this->CGame_InitNetwork::~CGame_InitNetwork();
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

/* 0x5B0242 (cdecl, one argument: the byte count): operator new */
#define QUEUE_ALLOC(bytes) msvc6::OperatorNew(bytes)

/* 0xA31270: the frame counter of PumpFrame */
int32_t &FrameCounter() { static int32_t counter; return counter; } /* 0xA31270 */

} /* namespace */

/* 0x573970 (see the header): the frame counter. The count is stored before the compare, as in the original. */
bool CGame_InitNetwork::Run()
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
    const bool r = self->CGame_InitNetwork::Run();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x5739B0 (see the header): the entry is linked the way the original does it, in this order: the first word is the list head
 * (or the entry itself when there is no head), the old last entry (or the new one) is the entry's second link, the head's
 * last entry becomes the new one, and the old last entry's first link points at the new one. */
bool CGame_InitNetwork::HandleEvent(const engine::CEvn_Event *message)
{
    const unsigned kind = message->type;
    if (kind == 0xFA1u)
        return true;
    if (kind != 0x18u)
        return false;
    /* the end sentinel of the state list: its prev is the last node */
    StateNode *const sentinel = ::game::StateList::Head();
    StateNode *oldTail = sentinel->prev;
    StateNode *const entry = static_cast<StateNode *>(QUEUE_ALLOC(sizeof(StateNode)));
    entry->next = (sentinel != nullptr) ? sentinel : entry;
    if (oldTail == nullptr)
        oldTail = entry;
    entry->prev = oldTail;
    sentinel->prev = entry;
    entry->prev->next = entry;
    if (reinterpret_cast<uintptr_t>(entry) + 8u != 0u) {
        entry->value.factory = STATE_GAME;
        entry->value.param = 0;
    }
    ::game::StateList::Count() += 1;
    ::game::CGameStateHandler::StateListChanged() = 1;
    return true;
}

bool CC_THISCALL S4R_CGame_InitNetwork_HandleMessage(CGame_InitNetwork *self, const void *message)
{
    const bool r = self->CGame_InitNetwork::HandleEvent(static_cast<const engine::CEvn_Event *>(message));
    S4R_NO_TAIL_JUMP();
    return r;
}
