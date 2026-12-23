/* game/ai/darktribe/SAIKindIterator.hpp - SAIKindIterator: the object iterator of the Dark Tribe's squad manager (MarkObjects),
   a stack object of three dwords (kind at +0, the id of the current object at +4, the player at +8). Init (0x50BBC0) and Next
   (0x50BC00) are rebuilt, and First (0x50BBE0) too. Namespace game::ai::darktribe. */
#ifndef S4R_SAIKINDITERATOR_HPP
#define S4R_SAIKINDITERATOR_HPP

#include "msvc6.h"

namespace game::ai::darktribe {
struct SAIKindIterator {
    uint32_t kind;                            /* +0x00: the kind of the objects */
    uint32_t current;                         /* +0x04: the id of the current object (0 when none); moved by 0x50BBE0 and by Next */
    uint32_t player;                          /* +0x08: the player the objects belong to */

    /* 0x50BBC0 (thiscall, two stack arguments: the player, then the kind; ret 8): stores the kind and the player, clears the current object */
    void Init(uint32_t p, uint32_t k);

    /* 0x50BC00 (thiscall, ret 0): the next object of the kind after the current one; returns its id (0 at the end). See the .cpp. */
    void *Next();

    /* 0x50BBE0 (thiscall, ret 0): the first object of the kind: current becomes CSettlers::Lookup(player, kind) (0x455720), then
       KeepOrNext runs on this and its result is returned. */
    void *First();

    /* 0x50BC30 (thiscall, ret 0): when current is not 0 and its object lacks the flags 24 and 25, Next() is the result; otherwise
       current (0 when none) is returned. */
    void *KeepOrNext();
};
}

static_assert(sizeof(game::ai::darktribe::SAIKindIterator) == 12, "SAIKindIterator size");
static_assert(offsetof(game::ai::darktribe::SAIKindIterator, kind) == 0x00, "SAIKindIterator layout");
static_assert(offsetof(game::ai::darktribe::SAIKindIterator, current) == 0x04, "SAIKindIterator layout");
static_assert(offsetof(game::ai::darktribe::SAIKindIterator, player) == 0x08, "SAIKindIterator layout");

/* hook entry point (thiscall, two stack arguments, ret 8; 0x50BBC0; SAIKindIterator.cpp) */
void CC_THISCALL S4R_SAIKindIterator_Init(game::ai::darktribe::SAIKindIterator *self, uint32_t player, uint32_t kind);
/* hook entry point (thiscall, ret 0; 0x50BC00; SAIKindIterator.cpp) */
void *CC_THISCALL S4R_SAIKindIterator_Next(game::ai::darktribe::SAIKindIterator *self);
/* hook entry point (thiscall, ret 0; 0x50BBE0; SAIKindIterator.cpp) */
void *CC_THISCALL S4R_SAIKindIterator_First(game::ai::darktribe::SAIKindIterator *self);
/* hook entry point (thiscall, ret 0; 0x50BC30; SAIKindIterator.cpp) */
void *CC_THISCALL S4R_SAIKindIterator_KeepOrNext(game::ai::darktribe::SAIKindIterator *self);

#endif
