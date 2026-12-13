/**
 * @file SAIOwnerIterator.hpp
 * @brief SAIOwnerIterator, SAIOwnerNode
 * @details
 *   `src/game/ai/SAIOwnerIterator.hpp`, `SAIOwnerNode.hpp`
 *   the owner's list iterator (two dwords: cur at +0, next at +4; Begin = 0x514FC0 with the base owner+0x5C and the bucket 2, so the list head is owner+0xCC; Next = 0x514FE0: the next node whose +0xC is above 0, kept as the original's call) and the node record of the lists (vtable, type +0x08, active count +0x0C, the pointer to the id word +0x10, next +0x24, the byte +0x37, flags +0x38, id +0x3C, last time +0x44; the key is the slot 4 call with 2, the order the slot 8 call with three arguments). Shared by the three helper files.
 */

/* game/ai/SAIOwnerIterator.hpp - SAIOwnerIterator: the iterator over one of the owner's node lists, a stack object of two
   dwords (cur at +0, next at +4). The original's functions are kept (they belong to the owner's list code, outside the
   attack family): 0x514FC0 (Begin: cur = 0, next = the bucket of the list: owner + 0x5C + 0x68 + index * 4, called with the
   base owner + 0x5C and the bucket index, ret 8) and 0x514FE0 (Next: walks next while the node's +0xC is not above 0,
   stores the node as cur and its +0x24 as next, returns 1; at the end cur and next are 0 and it returns 0, ret 0).
   Namespace game::ai. */
#ifndef S4R_SAIOWNERITERATOR_HPP
#define S4R_SAIOWNERITERATOR_HPP

#include "msvc6.h"
#include "game/ai/SAIOwnerNode.hpp"

/* the original's functions (thiscall: the iterator in ecx; Begin takes the base and the bucket index) */
#define FUN_00514FC0_IterBegin ((void (CC_THISCALL *)(void *, void *, uint32_t))0x00514FC0)
#define FUN_00514FE0_IterNext  ((uint8_t (CC_THISCALL *)(void *))0x00514FE0)

namespace game::ai {
struct SAIOwnerIterator {
    SAIOwnerNode   *cur;             /* +0x00: the node the last Next returned */
    SAIOwnerNode   *next;            /* +0x04: the node after it (the Next walks from here) */

    /* the owner's list: base = owner + 0x5C, bucket index (2 for the attack family) */
    void Begin(void *base, uint32_t index)
    {
        FUN_00514FC0_IterBegin(this, base, index);
    }

    /* the next node with a positive active count; false at the end */
    bool Next()
    {
        return FUN_00514FE0_IterNext(this) != 0;
    }
};
}

static_assert(offsetof(game::ai::SAIOwnerIterator, cur) == 0x00, "SAIOwnerIterator layout");
static_assert(offsetof(game::ai::SAIOwnerIterator, next) == 0x04, "SAIOwnerIterator layout");
static_assert(sizeof(game::ai::SAIOwnerIterator) == 0x08, "SAIOwnerIterator layout");

#endif
