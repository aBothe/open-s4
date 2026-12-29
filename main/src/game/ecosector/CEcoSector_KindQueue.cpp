/**
 * @file CEcoSector_KindQueue.cpp
 * @brief CEcoSector (the eco sector, RTTI)
 * @details
 *   `src/game/ecosector/CEcoSector_KindQueue.cpp` (with `CEcoSector.hpp`)
 *   `CEcoSector::PushToKindQueue` (0x49C6E0): the word of an object id goes to the back of the queue of a kind.
 */

/* game/ecosector/CEcoSector_KindQueue.cpp - CEcoSector::PushToKindQueue (0x49C6E0; thiscall, two stack arguments: the id and the
   kind; ret 8; eax is the new count at every exit). The queue of the kind is the record at kindQueues.begin + 0x30 * kind, a
   msvc6::DequeRecord<uint16_t>. Read to the last ret (0x49C87F).
   The original's paths, as the branches of the listing:
     - count != 0 and end.cur != end.blockEnd: the word goes to end.cur, which moves on by one element; when the end is then at
       the block's end, 0x477DA0 (not rebuilt: the next block at the back) runs.
     - otherwise a block of 0x1000 bytes is allocated first (for every case below). count == 0: a map of two slots, the block in
       map[1], begin and end at the block's element 0x400 (the original adds 0x800 bytes to the block address).
     - count != 0 and the map has a free slot after end.node: the block takes the next slot and end is set to its start.
     - count != 0 and no free slot: 0x4795A0 (not rebuilt; thiscall, one argument: the new slot count 2 * used; returns the start
       of the copied slots) builds the new map; the block takes slot "used"; begin is rebased on the copy (Init with begin.cur).
     - the last two cases and the count == 0 case end with the same tail: the word goes to end.cur (an element on, the word is
       stored only when the cursor is not null) and the count goes up. */
#include "s4.h"
#include "game/ecosector/CEcoSector.hpp"
#include "msvc6_deque.h"

namespace game::ecosector {

uint32_t CEcoSector::PushToKindQueue(uint32_t id, uint32_t kind)
{
    msvc6::DequeRecord<uint16_t> *const rec =
        reinterpret_cast<msvc6::DequeRecord<uint16_t> *>(static_cast<uintptr_t>(kindQueues.begin) + static_cast<uintptr_t>(kind) * 0x30u);
    const uint16_t word = static_cast<uint16_t>(id);

    rec->PushBack(word);
    return rec->count;
}

} /* namespace game::ecosector */

/* the hook entry (thiscall, two stack arguments; ret 8) */
uint32_t CC_THISCALL S4R_CEcoSector_PushToKindQueue49C6E0(game::ecosector::CEcoSector *self, uint32_t id, uint32_t kind)
{
    const uint32_t result = self->PushToKindQueue(id, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}
