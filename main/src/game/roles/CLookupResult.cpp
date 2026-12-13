/**
 * @file CLookupResult.cpp
 * @brief CLookupResult (guess: the 8-byte result of the settler lookup 0x4551D0: a found flag at +0, the object pointer at +4)
 * @details
 *   `src/game/roles/CLookupResult.cpp` (with `CLookupResult.hpp`)
 *   `CLookupResult::TakeFrom` (0x4580B0): moves the flag and the pointer to this, clears the source's flag. Callers: 0x4551D0 (0x4552C1) and 0x4554BF, not yet rebuilt. Checked: checkrets 0 mismatches (2117 hooks); romans1 seed trace identical with the move skipped and on (7 of 7).
 */

/* game/roles/CLookupResult.cpp - CLookupResult::TakeFrom (0x4580B0). */
#include "msvc6.h"
#include "game/roles/CLookupResult.hpp"

namespace game::roles {

/* 0x4580B0 (thiscall, the source as the stack argument; ret 4) */
void CLookupResult::TakeFrom(CLookupResult *src)
{
    found = src->found;
    src->found = 0;
    object = src->object;
}

}

void CC_THISCALL S4R_CLookupResult_TakeFrom(game::roles::CLookupResult *self, game::roles::CLookupResult *src)
{
    self->TakeFrom(src);
}
