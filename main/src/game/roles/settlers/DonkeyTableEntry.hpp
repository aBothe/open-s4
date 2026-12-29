/* game/roles/settlers/DonkeyTableEntry.hpp - one of the two 12-byte entries of the donkey role's table at +0x54
   (CDonkeyRole::HasTableEntry) */
#ifndef S4R_DONKEYTABLEENTRY_HPP
#define S4R_DONKEYTABLEENTRY_HPP

#include <stdint.h>

namespace game::roles::settlers {

struct DonkeyTableEntry {
    uint32_t first;   /* +0x00: tested by HasTableEntry */
    uint32_t field04; /* +0x04: not used by the rebuilt code */
    union {
        uint32_t field08; /* +0x08: zeroed by the constructor (entry 0; meaning not known) */
        uint8_t  byte08;  /* +0x08: the constructor zeroes only this byte of entry 1 */
    };
};

static_assert(sizeof(DonkeyTableEntry) == 0x0C, "a donkey table entry is 12 bytes");

}

#endif
