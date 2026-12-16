/* game/ecosector/CEcoBlockQueue.hpp - CEcoBlockQueue (provisional name): the 0xA10-byte search state the helpers 0x4F6BD0 (reset),
   0x4F6C00 (constructor body: owner, start and the block counts, then the queue reset), 0x4F6C70 (queue empty) and 0x4F6C90
   (next entry) work on. It holds a visited array of 0x80 dwords (+0x08), a ring queue of 0x400 words (+0x210) whose head and
   tail indices are at +0x208 and +0x20C (both masked with 0x3FF when they advance). Only Reset and IsEmpty are rebuilt; the
   constructor 0x4F6C00 (it calls 0x4F6F00, not rebuilt) and 0x4F6C90 (reads the table at 0x7798A4) are not yet.
   Namespace game::ecosector. */
#ifndef S4R_CECOBLOCKQUEUE_HPP
#define S4R_CECOBLOCKQUEUE_HPP

#include "msvc6.h"

namespace game::ecosector {

class CEcoBlockQueue {
public:
    CEcoBlockQueue *Reset();   /* 0x4F6BD0 (thiscall, ret 0): zeroes the whole 0xA10 bytes and returns this (eax) */
    bool IsEmpty() const;      /* 0x4F6C70 (thiscall, ret 0): head == tail */

    uint32_t owner;            /* +0x00: the first argument of the constructor 0x4F6C00 (not known yet) */
    uint16_t start;            /* +0x04: the word the constructor copies into the queue's first entry */
    uint8_t  blocksX;          /* +0x06: (map width + 15) / 16, rounded as the original does */
    uint8_t  blocksY;          /* +0x07: (map height + 15) / 16, rounded as the original does */
    uint32_t visited[0x80];    /* +0x08..+0x207: the visited marks, cleared by the constructor */
    uint32_t head;             /* +0x208 */
    uint32_t tail;             /* +0x20C */
    uint16_t queue[0x400];     /* +0x210..+0xA0F: the ring of block positions */
};

static_assert(sizeof(CEcoBlockQueue) == 0xA10, "CEcoBlockQueue size");
static_assert(offsetof(CEcoBlockQueue, visited) == 0x08, "CEcoBlockQueue::visited");
static_assert(offsetof(CEcoBlockQueue, head) == 0x208, "CEcoBlockQueue::head");
static_assert(offsetof(CEcoBlockQueue, tail) == 0x20C, "CEcoBlockQueue::tail");
static_assert(offsetof(CEcoBlockQueue, queue) == 0x210, "CEcoBlockQueue::queue");

} /* namespace game::ecosector */

game::ecosector::CEcoBlockQueue *CC_THISCALL S4R_CEcoBlockQueue_Reset(game::ecosector::CEcoBlockQueue *self);
bool CC_THISCALL S4R_CEcoBlockQueue_IsEmpty(const game::ecosector::CEcoBlockQueue *self);

#endif
