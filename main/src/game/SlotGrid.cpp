/**
 * @file SlotGrid.cpp
 * @brief SlotGrid::AppendColumn (0x57DEC0). The owner class is a guess; see SlotGrid.hpp.
 */

#include "s4.h"
#include "game/SlotGrid.hpp"
#include "UnwindGuard.hpp"

namespace game {

/* the constructor of one row block, thiscall on the block, no stack arguments, ret 0; eax result: the block */
typedef void *(CC_THISCALL *ItemConstructFn)(void *block);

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
            cell = reinterpret_cast<ItemConstructFn>(0x0057D4B0)(block);
            onThrow.Dismiss();
        }
        slots[filledColumns + 8u * static_cast<uint32_t>(row)] = cell;
    }
    ++filledColumns;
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
