/* game/ai/CFlaggedKindCursor.hpp - CFlaggedKindCursor (the name is a guess: no RTTI class; a 12-byte cursor that the caller keeps on
   its stack, the Lua native Vehicles.GetFerryCargoInArea (0x481142 calls NextFlagged)). Fields: the player, the kind (the list the walk
   reads) and the object the walk stands on. The first object is the list head of the word table 0x732058 at kind + 6 * player (0
   when none). Then the chain is followed through the word at +0x2A of each object (the same chain as CKindHeadCursor). NextFlagged
   returns the first object with UnderConstruction (0x1000000) or Bit25 (0x2000000) set. Unlike CKindHeadCursor::NextWordHead
   (0x50C0A0) it has no OutOfAction test and no kind counting: it is a single walk. Namespace game::ai. */
#ifndef S4R_GAME_AI_CFLAGGEDKINDCURSOR_HPP
#define S4R_GAME_AI_CFLAGGEDKINDCURSOR_HPP

#include "msvc6.h"

namespace game::simulation {
class ObjectBase;
}

namespace game::ai {

class CFlaggedKindCursor {
public:
    uint32_t player;                         /* +0x00: the player (the outer index of the word table) */
    uint32_t kind;                           /* +0x04: the kind (the inner index of the word table) */
    game::simulation::ObjectBase *current;   /* +0x08: the object the walk stands on (null at the end) */

    /* 0x46C6B0 (thiscall, no arguments; ret 0): the head of the list, then the chain; returns the first object with 0x3000000
       (UnderConstruction or Bit25) set, or null. The field current holds the same value on return. */
    game::simulation::ObjectBase *NextFlagged();
};

static_assert(sizeof(game::ai::CFlaggedKindCursor) == 0xC, "three dwords: player, kind, current");

}

/* the hook entry (thiscall, no arguments; ret 0) */
game::simulation::ObjectBase *CC_THISCALL S4R_CFlaggedKindCursor_NextFlagged(game::ai::CFlaggedKindCursor *self); /* 0x46C6B0 */

#endif
