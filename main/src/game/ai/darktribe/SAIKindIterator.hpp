/* game/ai/darktribe/SAIKindIterator.hpp - SAIKindIterator: the object iterator of the Dark Tribe's squad manager (MarkObjects),
   a stack object of three dwords (kind at +0, the current object at +4, the player at +8). Init is the original 0x50BBC0; the
   two other iterator functions (0x50BBE0 first, 0x50BC00 next) stay original, shared with other code. Namespace game::ai::darktribe. */
#ifndef S4R_SAIKINDITERATOR_HPP
#define S4R_SAIKINDITERATOR_HPP

#include "msvc6.h"

namespace game::ai::darktribe {
struct SAIKindIterator {
    uint32_t kind;                            /* +0x00: the kind of the objects */
    void *current;                            /* +0x04: the current object (moved by 0x50BBE0 and 0x50BC00) */
    uint32_t player;                          /* +0x08: the player the objects belong to */

    /* 0x50BBC0 (thiscall, two stack arguments: the player, then the kind; ret 8): stores the kind and the player, clears the current object */
    void Init(uint32_t p, uint32_t k);
};
}

static_assert(sizeof(game::ai::darktribe::SAIKindIterator) == 12, "SAIKindIterator size");
static_assert(offsetof(game::ai::darktribe::SAIKindIterator, kind) == 0x00, "SAIKindIterator layout");
static_assert(offsetof(game::ai::darktribe::SAIKindIterator, current) == 0x04, "SAIKindIterator layout");
static_assert(offsetof(game::ai::darktribe::SAIKindIterator, player) == 0x08, "SAIKindIterator layout");

/* hook entry point (thiscall, two stack arguments, ret 8; 0x50BBC0; SAIKindIterator.cpp) */
void CC_THISCALL S4R_SAIKindIterator_Init(game::ai::darktribe::SAIKindIterator *self, uint32_t player, uint32_t kind);

#endif
