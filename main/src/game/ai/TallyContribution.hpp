/* game/ai/TallyContribution.hpp - the record that TallyCounts::Add reads (0x50DEF0). Its name is a guess from that use:
   the class that owns the record is not identified. Only the fields below are read; the record is longer. */
#ifndef S4R_GAME_AI_TALLYCONTRIBUTION_HPP
#define S4R_GAME_AI_TALLYCONTRIBUTION_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::ai {

struct TallyContribution {
    uint16_t counts[8];      /* +0x00: eight unsigned 16-bit counts, added to the eight TallyCounts::counts */
    uint8_t  notRead[0x17];  /* +0x10..+0x26: not read by 0x50DEF0 */
    uint8_t  flagsA;         /* +0x27: ORed into TallyCounts::flagsA */
    uint8_t  flagsB;         /* +0x28: ORed into TallyCounts::flagsB */
};

static_assert(offsetof(TallyContribution, counts) == 0x00, "TallyContribution::counts");
static_assert(offsetof(TallyContribution, flagsA) == 0x27, "TallyContribution::flagsA");
static_assert(offsetof(TallyContribution, flagsB) == 0x28, "TallyContribution::flagsB");

} /* namespace game::ai */

#endif
