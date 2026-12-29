/* game/ai/KeyedObjectEntry.hpp - the layout of the object entries read by the keyed nearest search (0x508BB0): the object of an id
   from the object table (0x738A4C, one pointer per id). Only the fields the search reads are named; the others are not known here.
   The names are guesses from the uses. Namespace game::ai. */
#ifndef S4R_GAME_AI_KEYEDOBJECTENTRY_HPP
#define S4R_GAME_AI_KEYEDOBJECTENTRY_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::ai {

struct KeyedObjectEntry {
    uint8_t  unknown00[0x18];
    /* +0x18: a packed position (x in the low word, y in the high word, signed); the search's anchor */
    uint32_t anchor;
    uint8_t  unknown1C[0x2A - 0x1C];
    /* +0x2A: the id of the next entry of the list (a word; 0 ends the list) */
    uint16_t nextId;
    uint8_t  unknown2C[0x4C - 0x2C];
    /* +0x4C: a packed position; its cell is y * width + x (the width at 0x6829A8) */
    uint32_t cell;
};

static_assert(offsetof(KeyedObjectEntry, anchor) == 0x18, "anchor");
static_assert(offsetof(KeyedObjectEntry, nextId) == 0x2A, "nextId");
static_assert(offsetof(KeyedObjectEntry, cell) == 0x4C, "cell");

} // namespace game::ai

#endif
