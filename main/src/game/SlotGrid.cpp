/**
 * @file SlotGrid.cpp
 * @brief SlotGrid::AppendColumn (0x57DEC0). The owner class is a guess; see SlotGrid.hpp.
 */

#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/SlotGrid.hpp"
#include "game/net/CMessageStack.hpp"
#include "UnwindGuard.hpp"

namespace game {

/* 0x57DEC0 (thiscall on the grid, no stack arguments, ret 0; al = 1). Original listing:
 *   for (row = 0; row < rowCount; ++row) {
 *       block = game_new(0x1C);                      // 0x5B0242 (operator new)
 *       if (block) cell = construct(block)            // state 0: 0x57D4B0; a throw frees the block
 *       cells[filledColumns + 8 * row] = cell;       // the value of eax after the constructor (or 0)
 *   }
 *   ++filledColumns; return true;
 * The loop bound is re-read every pass (signed compare, jl). */
bool SlotGrid::AppendColumn()
{
    /* the slots start at +0x14 and run past the one declared element, so they are indexed through a plain pointer */
    void **const slots = reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + offsetof(SlotGrid, cells));
    for (int32_t row = 0; row < rowCount; ++row) {
        void *cell = nullptr;
        void *const block = game_new(0x1C);
        if (block != nullptr) {
            /* the unwind action of the original: the constructor threw, so the block is freed again */
            msvc6::UnwindGuard onThrow([&] { game_delete(block); });
            cell = S4R_CMessageStack_Construct(static_cast<game::net::CMessageStack *>(block));
            onThrow.Dismiss();
        }
        slots[filledColumns + 8u * static_cast<uint32_t>(row)] = cell;
    }
    ++filledColumns;
    return true;
}

/* 0x57DE90 (thiscall on the grid, one stack argument: the wanted column count; ret 4; al = 1). Original listing:
 *   if (filledColumns >= count) return true;
 *   for (missing = count - filledColumns; missing != 0; --missing) AppendColumn();   // ecx = this on every call
 *   return true;
 * The compare is unsigned (jae). */
bool SlotGrid::EnsureColumnCount(uint32_t columnCount)
{
    if (filledColumns >= columnCount)
        return true;
    for (uint32_t missing = columnCount - filledColumns; missing != 0; --missing)
        AppendColumn();
    return true;
}

} /* namespace game */

/* hook thunk: 0x57DEC0 */
bool CC_THISCALL S4R_SlotGrid_AppendColumn(game::SlotGrid *self)
{
    const bool result = self->AppendColumn();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook thunk: 0x57DE90 */
bool CC_THISCALL S4R_SlotGrid_EnsureColumnCount(game::SlotGrid *self, uint32_t columnCount)
{
    const bool result = self->EnsureColumnCount(columnCount);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}
