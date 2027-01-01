/**
 * @file CStateGame_Create.cpp
 * @brief CStateGame: the state factory (0x4C4850, STATE_GAME)
 * @details
 *   The listing: game_new(0x238) (0x5B0242). A null result returns 0. Otherwise the constructor (0x4C4950, Construct)
 *   runs on the block with the factory's argument, and its result (this) is returned. The factory's EH frame (unwind
 *   action 0x5B7600: game_delete of the block) frees the block when the constructor throws; kept with try/catch.
 *   cdecl, one stack argument, ret 0 (the caller pops it).
 */

/* CStateGame_Create.cpp - CStateGame::Create, the state factory of the running game */
#include "msvc6.h"
#include "game/states/StateFactories.hpp"
#include "game/states/CStateGame.hpp"
#include "util/GameHeap.hpp"

namespace game::states::game {

/* 0x4C4850 (cdecl, one stack argument, ret 0): the state factory (STATE_GAME). */
CGameState *CC_CDECL CStateGame::Create(int unused)
{
    CStateGame *mem = util::NewBytes<CStateGame>(0x238);
    if (mem == nullptr)
        return nullptr;
    try {
        return new (mem) CStateGame(unused);
    } catch (...) {
        util::Free(mem); /* unwind action of the original factory (0x5B7600) */
        throw;
    }
}

} /* namespace game::states::game */
