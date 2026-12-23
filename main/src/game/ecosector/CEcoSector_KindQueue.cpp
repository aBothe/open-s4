/**
 * @file CEcoSector_KindQueue.cpp
 * @brief CEcoSector (the eco sector, RTTI)
 * @details
 *   `src/game/ecosector/CEcoSector_KindQueue.cpp` (with `CEcoSector.hpp`)
 *   `CEcoSector::PushToKindQueue` (0x49C6E0): the word of an object id goes to the back of the queue of a kind.
 */

/* game/ecosector/CEcoSector_KindQueue.cpp - CEcoSector::PushToKindQueue (0x49C6E0; thiscall, two stack arguments: the id and the
   kind; ret 8; eax is the new count at every exit). The queue of the kind is the record at v188.begin + 0x30 * kind, a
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

/* 0x4795A0 (thiscall, one stack argument: the number of map slots; ret 4; returns the start of the copied slots) */
using GrowMapFn = uint16_t **(CC_THISCALL *)(void *, uint32_t);
/* 0x477DA0 (thiscall, no arguments; ret 0): the next block at the back of a queue whose end block is full */
using NextBackBlockFn = void(CC_THISCALL *)(void *);

uint32_t CEcoSector::PushToKindQueue(uint32_t id, uint32_t kind)
{
    msvc6::DequeRecord<uint16_t> *const rec =
        reinterpret_cast<msvc6::DequeRecord<uint16_t> *>(static_cast<uintptr_t>(v188.begin) + static_cast<uintptr_t>(kind) * 0x30u);
    const uint16_t word = static_cast<uint16_t>(id);

    if (rec->count != 0 && rec->end.cur != rec->end.blockEnd) {
        uint16_t *const cur = rec->end.cur;
        rec->end.cur = cur + 1;
        if (cur != nullptr)
            *cur = word;
        if (rec->end.cur == rec->end.blockEnd)
            ((NextBackBlockFn)0x00477DA0)(rec);
    } else {
        uint16_t *const block = static_cast<uint16_t *>(msvc6::DequeAlloc(MSVC_DEQUE_BLOCK_BYTES));
        if (rec->count == 0) {
            rec->mapSize = 2;
            rec->map = static_cast<uint16_t **>(msvc6::DequeAlloc(2u * sizeof(uint16_t *)));
            rec->map[1] = block;
            uint16_t *const elem = block + 0x400; /* the original adds 0x800 bytes to the block's address */
            rec->begin.Init(elem, &rec->map[1]);
            rec->end = rec->begin;
        } else if (rec->end.node < rec->map + (rec->mapSize - 1u)) {
            /* a free slot after end.node: the block takes it */
            rec->end.node += 1;
            *rec->end.node = block;
            msvc6::DequeIterator<uint16_t> last;
            last.Init(block, rec->end.node);
            rec->end = last;
        } else {
            /* no free slot: a new map of twice the used slots; the copy starts at its middle */
            const uint32_t used = static_cast<uint32_t>(rec->end.node - rec->begin.node) + 1u;
            uint16_t **const grown = ((GrowMapFn)0x004795A0)(rec, 2u * used);
            uint16_t **const newSlot = grown + used;
            *newSlot = block;
            msvc6::DequeIterator<uint16_t> first;
            first.Init(rec->begin.cur, grown);
            rec->begin = first;
            msvc6::DequeIterator<uint16_t> last;
            last.Init(block, newSlot);
            rec->end = last;
        }
        /* the tail of the original (0x49C85D): the word goes to end.cur, which moves on by one element */
        uint16_t *const cur = rec->end.cur;
        rec->end.cur = cur + 1;
        if (cur != nullptr)
            *cur = word;
    }
    rec->count += 1;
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
