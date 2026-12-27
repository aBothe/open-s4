/* game/unnamed/CountedPointerArray.hpp - a counted array of object pointers whose owner is not known (guess; the owner class of the
 * array at +0xD98 of the object is not established: 0x513F00 is reached from an unwind action that destroys that member).
 *
 *   +0x00: count, a signed dword (the loop bound; read again after every release)
 *   +0x04: items, count pointers (the type does not bound them)
 *
 * Ported here (two addresses with the same body, one helper):
 *   0x50D6A0 and 0x513F00 ReleaseEachAndClear (thiscall, no arguments; ret 0): for each item in order, the item's slot 0 is called with
 *            the item as its only stack argument (stdcall: the callee pops it), then the item slot is cleared; count = 0.
 */
#ifndef S4R_GAME_UNNAMED_COUNTEDPOINTERARRAY_HPP
#define S4R_GAME_UNNAMED_COUNTEDPOINTERARRAY_HPP

#include "msvc6.h"

namespace game {
namespace unnamed {

class CountedPointerArray {
public:
    /* 0x50D6A0 and 0x513F00 (thiscall, no arguments; ret 0) */
    void ReleaseEachAndClear();

    int32_t count; /* +0x00 */
};

static_assert(offsetof(CountedPointerArray, count) == 0x00, "count");

} // namespace unnamed
} // namespace game

/* hook thunk of CountedPointerArray::ReleaseEachAndClear (0x50D6A0 and 0x513F00): this in ecx, plain ret */
void CC_THISCALL S4R_CountedPointerArray_ReleaseEachAndClear(game::unnamed::CountedPointerArray *self);

#endif
