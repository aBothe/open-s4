/**
 * @file CAIDarkTribe_CreateForPlayer_Sweep9.cpp
 * @brief CAIDarkTribe::CreateForPlayer (0x4FEE60): the factory of the Dark Tribe object with the player as a dword argument.
 */
#include "s4.h"
#include "game/ai/darktribe/CAIDarkTribe.hpp"
#include "UnwindGuard.hpp"
#include "msvc6_runtime.hpp"

namespace game::ai::darktribe {

/* 0x4FEE60 (stdcall, one stack argument: the player; ret 4; returns the object): the original has an exception frame with one unwind
   action and no catch: the block of 0x4084 bytes (operator new, 0x5B0242) gets the constructor (Construct, 0x4FE9A0, thiscall, one
   argument, ret 4), which returns the block. A null block gives null. When the constructor throws, the block is deleted again and
   the exception goes on (the guard below). */
CAIDarkTribe *CAIDarkTribe::CreateForPlayer(uint32_t player)
{
    void *block = msvc6::OperatorNew(0x4084u);
    if (block == nullptr)
        return nullptr;
    msvc6::UnwindGuard freeBlockOnThrow([&block] { msvc6::OperatorDelete(block); });
    CAIDarkTribe *const result = static_cast<CAIDarkTribe *>(block)->Construct(player);
    freeBlockOnThrow.Dismiss();
    return result;
}

} /* namespace game::ai::darktribe */

/* 0x4FEE60: thunk to CAIDarkTribe::CreateForPlayer (stdcall, one stack argument; ret 4; returns the object) */
game::ai::darktribe::CAIDarkTribe *CC_STDCALL S4R_CAIDarkTribe_CreateForPlayer_4FEE60(uint32_t player)
{
    game::ai::darktribe::CAIDarkTribe *const result = game::ai::darktribe::CAIDarkTribe::CreateForPlayer(player);
    S4R_NO_TAIL_JUMP();
    return result;
}
