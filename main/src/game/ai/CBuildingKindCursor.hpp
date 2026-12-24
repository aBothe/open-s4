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
    uint32_t kind;      /* +0x1C: the kind to look for (input); Next starts the kinds again from it */
    uint32_t kindLimit; /* +0x20: the last kind index; Next advances the player cursor past it */

    /* 0x50C370 (thiscall, no arguments; ret 0): Next. Walks the building chain of the found object (the next id is the word at +0x2A
       of the object, from CObjectList), skipping objects whose dword at +0x14 has 0x4000000 set. When the chain is done,
       the kind value goes up by one (FirstObject for each kind); past kindLimit the player cursor advances (Advance) and the kind
       value restarts at kind. Returns the found object id, or 0 when the cursor is done. */
    uint32_t Next();

    /* 0x50C2F0 (thiscall, three stack arguments: the mask, the kind, the kind limit; ret 0xC): Setup. Clears value and found, then
       CBitCursor::Init(mask) (0x50BB00). When that is false, kind and kindLimit become 0 and the result is false. Otherwise kind =
       the second argument, kindLimit = the third argument, or the kind when the third is 0; the result is true. */
    bool Setup(uint32_t mask, uint32_t kindArg, uint32_t kindLimitArg);

    /* 0x50C330 (thiscall, no arguments; ret 0): Begin. Returns the object it leaves in found (the same value as the original's eax:
       the first object of the kind, or the result of Next when there is none, or 0 for a start of 0). Callers use the return value. Starts the player cursor. When the start is 0, the value and the found
       object become 0. Otherwise the value becomes the kind, and the found object is the first building of the kind of the
       current player (CBuildingLists::FirstObject on the table at 0x6E4F80). When that gives 0, the original 0x50C370 (Next,
       not rebuilt) runs on this object. */
    uint32_t Begin();
};

}

static_assert(sizeof(game::ai::CBuildingKindCursor) == 0x24, "CBuildingKindCursor is nine dwords");

bool CC_THISCALL S4R_CBuildingKindCursor_Setup(game::ai::CBuildingKindCursor *self, uint32_t mask, uint32_t kindArg, uint32_t kindLimitArg); /* 0x50C2F0 (thiscall, ret 0xC) */
uint32_t CC_THISCALL S4R_CBuildingKindCursor_Begin(game::ai::CBuildingKindCursor *self); /* 0x50C330 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CBuildingKindCursor_Next(game::ai::CBuildingKindCursor *self); /* 0x50C370 (thiscall, ret 0) */

#endif
