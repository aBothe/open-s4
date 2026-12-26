/**
 * @file SPlayerBlock.cpp
 * @brief SPlayerBlock (namespace game, a struct; name a guess)
 * @details
 *   SPlayerBlock::Init (0x4B8860, thiscall, ret 0): the constants and the two key sequences of the 0x70-byte block. Called by
 *   CPlayerGameData::Reset (original code calls it; the rebuilt Reset calls Init directly) and by the original loop at 0x4B6D90.
 *   Read in full.
 */

/* game/SPlayerBlock.cpp - SPlayerBlock::Init (0x4B8860). The original stores the four header dwords, then loops eight times:
 * the current key of each sequence is stored, then the key is decreased by its step. The eight dwords at +0x50 are filled
 * with 0xFFFFFFFF by rep stosd, which leaves eax at 0xFFFFFFFF for the ret. No exception frame. */
#include "msvc6.h"
#include "game/SPlayerBlock.hpp"
#include "game/statistics/PlayerCounterRecord.hpp"

namespace game {

/* 0x4B8860 (thiscall, no arguments; ret 0) */
uint32_t SPlayerBlock::Init()
{
    word00 = 1;
    encodedMana = game::statistics::PlayerCounterRecord::kManaKey; /* no mana */
    word08 = 0x17A65B3Cu;
    word0C = 0x83476350u;

    uint32_t keyA = 0x93476345u;
    uint32_t keyB = 0xBDBDBE07u;
    for (int i = 0; i < 8; i++) {
        seqA[i] = keyA;
        seqB[i] = keyB;
        keyA -= 0x6CB89CBBu;
        keyB -= 0x38567497u;
    }

    for (int i = 0; i < 8; i++)
        filled[i] = 0xFFFFFFFFu;

    return 0xFFFFFFFFu;
}

} /* namespace game */

/* 0x4B8860 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_SPlayerBlock_Init(game::SPlayerBlock *self)
{
    const uint32_t result = self->Init();
    S4R_NO_TAIL_JUMP();
    return result;
}
