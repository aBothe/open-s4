/*
 * EcoIndexPair.hpp - an 8-byte element of the vectors of EconomyAI.dll (two dwords, copied as one unit by the original).
 * The names of the two dwords are guesses: the listings only copy the 8 bytes.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOINDEXPAIR_HPP
#define S4R_ENGINE_ECONOMYAI_ECOINDEXPAIR_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine {
namespace economyai {

class EcoIndexPair {
public:
    int32_t first;  /* +0x00 (guess) */
    int32_t second; /* +0x04 (guess) */
};

static_assert(offsetof(EcoIndexPair, first) == 0x00, "EcoIndexPair::first");
static_assert(offsetof(EcoIndexPair, second) == 0x04, "EcoIndexPair::second");
static_assert(sizeof(EcoIndexPair) == 0x08, "EcoIndexPair size");

} /* namespace economyai */
} /* namespace engine */

#endif
