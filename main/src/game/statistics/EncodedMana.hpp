/* game/statistics/EncodedMana.hpp - EncodedMana (namespace game::statistics): the mana of a player as the game stores it, a
 * dword XOR kKey. No type of the original: the game has the XOR inline. The key alone (no mana) is what SPlayerBlock::Init
 * stores. Plain data, 4 bytes, so it can be a member of a record at a fixed address. */
#ifndef S4R_ENCODEDMANA_HPP
#define S4R_ENCODEDMANA_HPP

#include <stdint.h>

namespace game::statistics {

struct EncodedMana {
    static constexpr uint32_t kKey = 0x27356334u;

    uint32_t encoded; /* +0x00: the mana XOR kKey */

    uint32_t Get() const { return encoded ^ kKey; }
    void Set(uint32_t mana) { encoded = mana ^ kKey; }
    /* 32 bits, wraps (as 0x4B7760) */
    void Add(uint32_t amount) { Set(Get() + amount); }
    /* stops at 0 (unsigned compare, as 0x4B77A0) */
    void Subtract(uint32_t amount)
    {
        const uint32_t mana = Get();
        Set(mana < amount ? 0u : mana - amount);
    }
};

static_assert(sizeof(EncodedMana) == 4, "EncodedMana is one dword");

} /* namespace game::statistics */

#endif
