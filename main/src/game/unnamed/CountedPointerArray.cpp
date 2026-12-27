/**
 * @file CountedPointerArray.cpp
 * @brief game::unnamed::CountedPointerArray::ReleaseEachAndClear (0x50D6A0 and 0x513F00; see CountedPointerArray.hpp)
 * @details
 *   Function 0x50D6A0 of S4_Main.exe (thiscall, no arguments; ret 0), identical to 0x513F00:
 *     for (i = 0; i < count; ++i) {       // count is read again on each pass
 *         item = items[i];
 *         push item; mov ecx, [item]; call [ecx]      // slot 0, stdcall: the callee pops the item
 *         items[i] = 0;
 *     }
 *     count = 0;
 *   The original sets ecx to the item's vtable before the call. A stdcall callee ignores ecx, so the port does not set it.
 */

#include "game/unnamed/CountedPointerArray.hpp"

namespace game {
namespace unnamed {

namespace {
/* the byte offset of the items, after the count dword */
constexpr uintptr_t kItemsOffset = 4u;

/* slot 0 of an item: stdcall, one stack argument (the item), the callee pops it */
using ReleaseItemFn = void(CC_STDCALL *)(void *item);
} // namespace

/* 0x50D6A0 (thiscall, no arguments; ret 0); 0x513F00 has the same body */
void CountedPointerArray::ReleaseEachAndClear()
{
    void **const items = reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + kItemsOffset);
    for (int32_t index = 0; index < count; ++index) {
        void *const item = items[index];
        reinterpret_cast<ReleaseItemFn>(VFUNC(item, 0))(item);
        items[index] = nullptr;
    }
    count = 0;
}

} // namespace unnamed
} // namespace game

void CC_THISCALL S4R_CountedPointerArray_ReleaseEachAndClear(game::unnamed::CountedPointerArray *self)
{
    self->ReleaseEachAndClear();
    S4R_NO_TAIL_JUMP();
}
