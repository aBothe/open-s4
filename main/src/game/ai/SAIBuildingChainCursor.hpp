/* game/ai/SAIBuildingChainCursor.hpp - SAIBuildingChainCursor (the name is a guess from its use): a one-dword cursor over the
   chain of buildings of one player and kind in CBuildingLists. The dword is the id of the building to report next (0 or less:
   none). Begin (0x509990, thiscall, two stack arguments: the player and the kind, ret 8) stores the first id of the chain and
   returns the cursor in eax. Next (0x5099B0, thiscall, two stack arguments: the x and y out pointers, ret 8) reports the
   position of the building at the cursor (the dword at +0x4C: x in the low word, y in the high word, signed) and moves the
   cursor to the building's next id (the word at +0x2A). Both are rebuilt; the caller of both is CAINormalPlayerAI's helper
   0x50CCE0, which stays original. Namespace game::ai. */
#ifndef S4R_SAIBUILDINGCHAINCURSOR_HPP
#define S4R_SAIBUILDINGCHAINCURSOR_HPP

#include "msvc6.h"

namespace game::ai {
struct SAIBuildingChainCursor {
    int32_t next;  /* +0x00: the id of the building to report next; 0 or less when there is none */

    /* 0x509990 (thiscall, two stack arguments: the player, the kind; ret 8): next = CBuildingLists::FirstObject(player, kind).
       Returns this (the original leaves the cursor in eax). See the hook entry below. */
    void Begin(uint32_t player, uint32_t kind);

    /* 0x5099B0 (thiscall, two stack arguments: the x and y out pointers; ret 8): false (and nothing written) when next is 0 or
       less; otherwise the building of next: *x = its low word (unsigned), *y = its high word (signed), next = its +0x2A word.
       Returns true. A missing object or one that is not a building (kind 8) is read at address 0 + 0x2A by the original and
       crashes; the rebuilt code does the same (see the .cpp). */
    bool Next(uint32_t *x, int32_t *y);
};
}

static_assert(offsetof(game::ai::SAIBuildingChainCursor, next) == 0x00, "SAIBuildingChainCursor layout");
static_assert(sizeof(game::ai::SAIBuildingChainCursor) == 0x04, "SAIBuildingChainCursor layout");

/* hook entry points (SAIBuildingChainCursor.cpp; file scope) */
game::ai::SAIBuildingChainCursor *CC_THISCALL S4R_SAIBuildingChainCursor_Begin(game::ai::SAIBuildingChainCursor *self, uint32_t player, uint32_t kind); /* 0x509990 (thiscall, ret 8) */
bool CC_THISCALL S4R_SAIBuildingChainCursor_Next(game::ai::SAIBuildingChainCursor *self, uint32_t *x, int32_t *y);                                  /* 0x5099B0 (thiscall, ret 8) */

#endif
