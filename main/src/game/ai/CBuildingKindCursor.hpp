/* game/ai/CBuildingKindCursor.hpp - CBuildingKindCursor (the name is a guess): a CBitCursor over the players, with the kind of the
   building lists it looks for. The base is at offset 0, so the fields are: the cursor's five dwords (CBitCursor, +0x00 .. +0x10),
   the value at +0x14 (set to the kind by Begin), the found object at +0x18 and the kind at +0x1C (input). Used by the caller
   at 0x50C330 (not a caller in the rebuild yet). Namespace game::ai. */
#ifndef S4R_CBUILDINGKINDCURSOR_HPP
#define S4R_CBUILDINGKINDCURSOR_HPP

#include "msvc6.h"
#include "game/ai/CBitCursor.hpp"

namespace game::ai {

class CBuildingKindCursor : public CBitCursor {
public:
    uint32_t value;     /* +0x14: the kind, set by Begin */
    uint32_t found;     /* +0x18: the first object of the kind for the current player (0 when none) */
    uint32_t kind;      /* +0x1C: the kind to look for (input) */

    /* 0x50C330 (thiscall, no arguments; ret 0): Begin. Starts the player cursor. When the start is 0, the value and the found
       object become 0. Otherwise the value becomes the kind, and the found object is the first building of the kind of the
       current player (CBuildingLists::FirstObject on the table at 0x6E4F80). When that gives 0, the original 0x50C370 (Next,
       not rebuilt) runs on this object. */
    void Begin();
};

}

static_assert(sizeof(game::ai::CBuildingKindCursor) == 0x20, "CBuildingKindCursor is eight dwords");

void CC_THISCALL S4R_CBuildingKindCursor_Begin(game::ai::CBuildingKindCursor *self); /* 0x50C330 (thiscall, ret 0) */

#endif
