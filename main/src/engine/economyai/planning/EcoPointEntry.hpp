/*
 * EcoPointEntry.hpp - one entry of the 12-byte vectors that the eco manager's slots 45, 47, 62 and 63 fill for the records of
 * EconomyAI.dll (game::ecosector::CEcoTriple seen from the DLL). The names are guesses from the reads.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOPOINTENTRY_HPP
#define S4R_ENGINE_ECONOMYAI_ECOPOINTENTRY_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine::economyai {

struct EcoPointEntry {
    uint32_t unknownAt00;   /* +0x00: not read */
    int16_t value;          /* +0x04: the amount C of the estimate built from the entry (guess) */
    int16_t x;              /* +0x06: x of the entry's point (signed 16 bit) */
    int16_t y;              /* +0x08: y of the entry's point (signed 16 bit) */
    int16_t unknownAt0A;    /* +0x0A: not read */
};

static_assert(offsetof(EcoPointEntry, value) == 0x04, "EcoPointEntry::value");
static_assert(offsetof(EcoPointEntry, x) == 0x06, "EcoPointEntry::x");
static_assert(offsetof(EcoPointEntry, y) == 0x08, "EcoPointEntry::y");
static_assert(sizeof(EcoPointEntry) == 0x0C, "EcoPointEntry size");

} /* namespace engine::economyai */

#endif
