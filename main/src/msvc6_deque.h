/* msvc6_deque.h - std::deque<T> as VC6 lays it out, as far as the rebuilt code walks it
 *
 * A deque is a map of blocks: a map of pointers to blocks, each block 0x1000 bytes (0x800 unsigned shorts). Only
 * the iterator and a record that holds two of them are shared here; the deque object itself (the map, its size and
 * offset) is not read by the rebuilt code and is not modelled.
 *
 * DequeIterator<T> (16 bytes):
 *   +0x00 blockFirst  the first element of the current block
 *   +0x04 blockEnd    the end of the current block (blockFirst + 0x1000 bytes)
 *   +0x08 cur         the current element
 *   +0x0C node        the map slot of the current block (a pointer to the block pointer)
 * A walk moves to the next block by node += 1 and blockFirst = *node.
 *
 * DequeRecord<T> (0x30 bytes): one record of the eco sector manager and the object registry lists (CEcoSector_Save.cpp,
 * SaveGameWriter_Objects.cpp): the begin iterator at +4, the end iterator at +0x14, the count at +0x2C.
 */
#ifndef S4R_MSVC6_DEQUE_H
#define S4R_MSVC6_DEQUE_H

#include "msvc6.h"

namespace msvc6 {

/* the size of a block of the map, in bytes (VC6 _DEQUE_BLOCK_BYTES for these elements) */
#define MSVC_DEQUE_BLOCK_BYTES 0x1000u

template <class T> struct DequeIterator {
    T  *blockFirst; /* +0x00 */
    T  *blockEnd;   /* +0x04 */
    T  *cur;        /* +0x08 */
    T **node;       /* +0x0C */

    /* the first element of the block that node points to, the iterator at its start */
    void EnterBlock() { blockFirst = *node; cur = blockFirst; blockEnd = blockFirst + MSVC_DEQUE_BLOCK_BYTES / sizeof(T); }
    /* the next block of the map (the walk of a save: the current element was the last of its block) */
    void NextBlock() { node++; EnterBlock(); }
};

static_assert(sizeof(DequeIterator<uint16_t>) == 0x10, "DequeIterator is 0x10 bytes");
static_assert(offsetof(DequeIterator<uint16_t>, blockEnd) == 0x04, "DequeIterator::blockEnd");
static_assert(offsetof(DequeIterator<uint16_t>, cur) == 0x08, "DequeIterator::cur");
static_assert(offsetof(DequeIterator<uint16_t>, node) == 0x0C, "DequeIterator::node");

template <class T> struct DequeRecord {
    uint32_t          pad00;  /* +0x00: not read by the rebuilt code */
    DequeIterator<T>  begin;  /* +0x04 */
    DequeIterator<T>  end;    /* +0x14 */
    uint8_t           pad24[8];
    uint32_t          count;  /* +0x2C */
};

static_assert(sizeof(DequeRecord<uint16_t>) == 0x30, "DequeRecord is 0x30 bytes");
static_assert(offsetof(DequeRecord<uint16_t>, begin) == 0x04, "DequeRecord::begin");
static_assert(offsetof(DequeRecord<uint16_t>, end) == 0x14, "DequeRecord::end");
static_assert(offsetof(DequeRecord<uint16_t>, count) == 0x2C, "DequeRecord::count");

}

#endif
