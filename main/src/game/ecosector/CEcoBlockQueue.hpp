/* game/ecosector/CEcoBlockQueue.hpp - CEcoBlockQueue (provisional name): the 0xA10-byte search state the helpers 0x4F6BD0 (reset),
   0x4F6C00 (constructor: owner, block counts, start scan, then the queue reset), 0x4F6C70 (queue empty), 0x4F6F00 (start scan over
   the passable cells), 0x4F6FC0 (does the record chain of an entry hold the owner) and 0x4F6C90 (next cell: pop the queue and
   enqueue the passable neighbours) work on. It holds a visited bitmap (+0x08: 8 bytes per block row, bit x & 7 of byte x >> 3),
   a ring queue of 0x400 words (+0x210) whose head and tail indices are at +0x208 and +0x20C (both masked with 0x3FF when they
   advance). The packed cell is (y << 8) + x.
   Open question: the constructor reads the same global (0x6829A8) for both blocksX and blocksY, so the two counts are always equal.
   Whether the original meant a second global for the height is not checked.
   Namespace game::ecosector. */
#ifndef S4R_CECOBLOCKQUEUE_HPP
#define S4R_CECOBLOCKQUEUE_HPP

#include "msvc6.h"

namespace game::ecosector {

class CEcoBlockQueue {
public:
    CEcoBlockQueue *Reset();          /* 0x4F6BD0 (thiscall, ret 0): zeroes the whole 0xA10 bytes and returns this (eax) */
    bool IsEmpty() const;             /* 0x4F6C70 (thiscall, ret 0): head == tail */
    void Init(uint32_t ownerValue);   /* 0x4F6C00 (thiscall, ret 4): the constructor body */
    void DtorBody();                  /* 0x4F6BF0 (thiscall, ret 0): the destructor body, a bare ret: the queue owns no storage */
    void FindStart();                 /* 0x4F6F00 (thiscall, ret 0): the first passable cell whose entry chain holds the owner */
    bool OwnsEntryChain(uint32_t entry) const; /* 0x4F6FC0 (thiscall, ret 4): the record chain from entry holds the owner */
    int32_t NextCell();               /* 0x4F6C90 (thiscall, ret 0): pops the head cell and enqueues its passable neighbours;
                                         returns the popped packed cell, or -1 when the owner has no entry or the queue is empty */
    void VisitNeighbour(uint32_t x, uint32_t y, uint8_t passBit); /* one neighbour of NextCell: marks it visited and enqueues it when
                                                                     passable and unvisited (inlined in the original, four times) */

    uint32_t owner;            /* +0x00: the owner (player index) the constructor stores; looked up in the table at 0x7798A4 */
    uint16_t start;            /* +0x04: the packed cell (y << 8) + x the queue starts from; set by FindStart */
    uint8_t  blocksX;          /* +0x06: the block count from the global at 0x6829A8 (see the open question above) */
    uint8_t  blocksY;          /* +0x07: the block count, read from the same global as blocksX */
    uint32_t visited[0x80];    /* +0x08..+0x207: the visited bitmap, cleared by the constructor */
    uint32_t head;             /* +0x208 */
    uint32_t tail;             /* +0x20C */
    uint16_t queue[0x400];     /* +0x210..+0xA0F: the ring of packed cells */
};

static_assert(sizeof(CEcoBlockQueue) == 0xA10, "CEcoBlockQueue size");
static_assert(offsetof(CEcoBlockQueue, owner) == 0x00, "CEcoBlockQueue::owner");
static_assert(offsetof(CEcoBlockQueue, start) == 0x04, "CEcoBlockQueue::start");
static_assert(offsetof(CEcoBlockQueue, blocksX) == 0x06, "CEcoBlockQueue::blocksX");
static_assert(offsetof(CEcoBlockQueue, blocksY) == 0x07, "CEcoBlockQueue::blocksY");
static_assert(offsetof(CEcoBlockQueue, visited) == 0x08, "CEcoBlockQueue::visited");
static_assert(offsetof(CEcoBlockQueue, head) == 0x208, "CEcoBlockQueue::head");
static_assert(offsetof(CEcoBlockQueue, tail) == 0x20C, "CEcoBlockQueue::tail");
static_assert(offsetof(CEcoBlockQueue, queue) == 0x210, "CEcoBlockQueue::queue");

} /* namespace game::ecosector */

game::ecosector::CEcoBlockQueue *CC_THISCALL S4R_CEcoBlockQueue_Reset(game::ecosector::CEcoBlockQueue *self);
bool CC_THISCALL S4R_CEcoBlockQueue_IsEmpty(const game::ecosector::CEcoBlockQueue *self);
void CC_THISCALL S4R_CEcoBlockQueue_Init(game::ecosector::CEcoBlockQueue *self, uint32_t ownerValue);
void CC_THISCALL S4R_CEcoBlockQueue_DtorBody(game::ecosector::CEcoBlockQueue *self);
void CC_THISCALL S4R_CEcoBlockQueue_FindStart(game::ecosector::CEcoBlockQueue *self);
bool CC_THISCALL S4R_CEcoBlockQueue_OwnsEntryChain(const game::ecosector::CEcoBlockQueue *self, uint32_t entry);
int32_t CC_THISCALL S4R_CEcoBlockQueue_NextCell(game::ecosector::CEcoBlockQueue *self);

#endif
