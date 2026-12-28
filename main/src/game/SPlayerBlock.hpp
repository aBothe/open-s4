/* game/SPlayerBlock.hpp - SPlayerBlock (namespace game, a struct; the name is a guess): the 0x70-byte block that the original
 * 0x4B8860 initialises. Two callers: CPlayerGameData::Reset (the keyBlock member, at +0x08 of the object, 0x4B88C0) and the
 * loop at 0x4B6D90, which passes the record 0x7D1B68 + 0x90 * n (the owner of that record is not known).
 * Layout as the constructor stores it (0x4B8860):
 *   +0x00 dword 1, +0x04 an EncodedMana of 0, +0x08 0x17A65B3C, +0x0C 0x83476350;
 *   +0x10 seqA: eight dwords, the first 0x93476345, each next one minus 0x6CB89CBB;
 *   +0x30 seqB: eight dwords, the first 0xBDBDBE07, each next one minus 0x38567497;
 *   +0x50 filled: eight dwords of 0xFFFFFFFF.
 * Save and Load of CPlayerGameData move this block as the bytes of its first counted block (0x70 bytes). */
#ifndef S4R_SPLAYERBLOCK_HPP
#define S4R_SPLAYERBLOCK_HPP

#include "msvc6.h"
#include "game/statistics/EncodedMana.hpp"

namespace game {

struct SPlayerBlock {
    uint32_t word00;       /* +0x00: 1 (the constructor's first store) */
    game::statistics::EncodedMana mana; /* +0x04: 0 after Init */
    uint32_t word08;       /* +0x08: 0x17A65B3C */
    uint32_t word0C;       /* +0x0C: 0x83476350 */
    uint32_t seqA[8];      /* +0x10: the first sequence of keys (the step is 0x6CB89CBB, subtracted) */
    uint32_t seqB[8];      /* +0x30: the second sequence of keys (the step is 0x38567497, subtracted) */
    uint32_t filled[8];    /* +0x50: all 0xFFFFFFFF */

    /* 0x4B8860 (thiscall, no arguments; ret 0): fills the block as described above. Returns 0xFFFFFFFF: the eax the original
       leaves at its ret (the last rep stosd fill). Neither caller reads eax. */
    uint32_t Init();
};

static_assert(sizeof(SPlayerBlock) == 0x70, "SPlayerBlock size");
static_assert(offsetof(SPlayerBlock, word00) == 0x00, "SPlayerBlock::word00");
static_assert(offsetof(SPlayerBlock, seqA) == 0x10, "SPlayerBlock::seqA");
static_assert(offsetof(SPlayerBlock, seqB) == 0x30, "SPlayerBlock::seqB");
static_assert(offsetof(SPlayerBlock, filled) == 0x50, "SPlayerBlock::filled");

} /* namespace game */

/* hook entry point (SPlayerBlock.cpp) */
uint32_t CC_THISCALL S4R_SPlayerBlock_Init(game::SPlayerBlock *self); /* 0x4B8860 (thiscall, ret 0) */

#endif
