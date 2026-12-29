/* game/ecosector/CEcoTriple.hpp - CEcoTriple: the 12-byte element of CEcoTripleList, as CEcoManager slot 62 (0x4FA350)
   writes it: an owner dword, then a word value, the cell x and the cell y, and a flag byte (1 for every element slot 62
   adds). Namespace game::ecosector. The name is provisional: the list's owner is not identified. */
#ifndef S4R_CECOTRIPLE_HPP
#define S4R_CECOTRIPLE_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::ecosector {

struct CEcoTriple {
    uint32_t owner; /* +0x00: the player (slot 62's second argument) */
    uint16_t value; /* +0x04: the result of the source's second probe (not named further) */
    uint16_t x;     /* +0x06: the cell x (the low byte of the queue cell) */
    uint16_t y;     /* +0x08: the cell y (the high byte of the queue cell) */
    uint8_t flag;   /* +0x0A: 1 */
    uint8_t pad;    /* +0x0B: not written */
};

static_assert(sizeof(CEcoTriple) == 0xC, "CEcoTriple size");
static_assert(offsetof(CEcoTriple, value) == 0x04, "CEcoTriple::value");
static_assert(offsetof(CEcoTriple, x) == 0x06, "CEcoTriple::x");
static_assert(offsetof(CEcoTriple, y) == 0x08, "CEcoTriple::y");
static_assert(offsetof(CEcoTriple, flag) == 0x0A, "CEcoTriple::flag");

} /* namespace game::ecosector */

#endif
