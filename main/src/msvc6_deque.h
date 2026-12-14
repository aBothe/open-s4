/* msvc6_deque.h - std::deque<T> as VC6 lays it out, as far as the rebuilt code walks it
 *
 * A deque is a map of blocks: a map of pointers to blocks, each block 0x1000 bytes (0x800 unsigned shorts). The iterator
 * and the record that holds the begin and end iterators are here, with the steps the original code takes on them: the
 * iterator steps (0x477D70, 0x478A40, 0x4781F0), pop_front (0x4780A0), pop_back (0x478130) and erase(first, last)
 * (0x477A30). Each step is the original's; see the function comments for the addresses.
 *
 * DequeIterator<T> (16 bytes):
 *   +0x00 blockFirst  the first element of the current block
 *   +0x04 blockEnd    the end of the current block (blockFirst + 0x1000 bytes)
 *   +0x08 cur         the current element
 *   +0x0C node        the map slot of the current block (a pointer to the block pointer)
 * A walk moves to the next block by node += 1 and blockFirst = *node.
 *
 * DequeRecord<T> (0x30 bytes): one record of the object lists (the eco sector manager's lists, CObjectManager's task
 * lists): the begin iterator at +4, the end iterator at +0x14, the map at +0x24 and its slot count at +0x28, the element
 * count at +0x2C.
 *
 * The operator delete of the game (0x5AFEF6, cdecl, one argument) frees blocks and the map. It is called through its
 * address: it is the game's own allocator, a boundary.
 */
#ifndef S4R_MSVC6_DEQUE_H
#define S4R_MSVC6_DEQUE_H

#include "msvc6.h"

namespace msvc6 {

/* the size of a block of the map, in bytes (VC6 _DEQUE_BLOCK_BYTES for these elements) */
#define MSVC_DEQUE_BLOCK_BYTES 0x1000u

/* operator delete of the game (0x5AFEF6): a boundary, the game's allocator */
inline void DequeFree(void *p)
{
    ((void (CC_CDECL *)(void *))0x005AFEF6)(p);
}

template <class T> struct DequeIterator {
    T  *blockFirst; /* +0x00 */
    T  *blockEnd;   /* +0x04 */
    T  *cur;        /* +0x08 */
    T **node;       /* +0x0C */

    static const int BlockElems = MSVC_DEQUE_BLOCK_BYTES / sizeof(T);

    /* the first element of the block that node points to, the iterator at its start */
    void EnterBlock() { blockFirst = *node; cur = blockFirst; blockEnd = blockFirst + BlockElems; }
    /* the next block of the map (the walk of a save: the current element was the last of its block) */
    void NextBlock() { node++; EnterBlock(); }

    /* 0x4781C0 (constructor from an element and its map slot, thiscall, two stack arguments; ret 8): the iterator takes
       the block that node points to and the element cur in it. */
    void Init(T *elem, T **slot)
    {
        node = slot;
        blockFirst = *slot;
        blockEnd = blockFirst + BlockElems;
        cur = elem;
    }

    /* 0x477D70 (operator++): the next element; at the end of the block the next block's first element */
    void Increment()
    {
        cur += 1;
        if (cur == blockEnd)
            NextBlock();
    }

    /* 0x478A40 (operator--): the previous element; at the start of a block the last element of the block before */
    void Decrement()
    {
        if (cur == blockFirst) {
            node -= 1;
            blockFirst = *node;
            blockEnd = blockFirst + BlockElems;
            cur = blockEnd;
        }
        cur -= 1;
    }

    /* 0x4781F0 (operator+=, one stack argument, ret 4): moves n elements, across blocks. The block count is the floor of
       the element offset in blocks; the node moves by it, the remainder is the place in the new block. */
    void Add(int n)
    {
        T *newCur = cur + n;
        int off = (int)(newCur - blockFirst);
        int blocks = off / BlockElems;
        if (off % BlockElems < 0)
            blocks--;
        if (blocks == 0) {
            cur = newCur;
            return;
        }
        node += blocks;
        blockFirst = *node;
        blockEnd = blockFirst + BlockElems;
        cur = blockFirst + (off - blocks * BlockElems);
    }
};

static_assert(sizeof(DequeIterator<uint16_t>) == 0x10, "DequeIterator is 0x10 bytes");
static_assert(offsetof(DequeIterator<uint16_t>, blockEnd) == 0x04, "DequeIterator::blockEnd");
static_assert(offsetof(DequeIterator<uint16_t>, cur) == 0x08, "DequeIterator::cur");
static_assert(offsetof(DequeIterator<uint16_t>, node) == 0x0C, "DequeIterator::node");

template <class T> struct DequeRecord {
    uint32_t          pad00;  /* +0x00: not read by the rebuilt code */
    DequeIterator<T>  begin;  /* +0x04 */
    DequeIterator<T>  end;    /* +0x14 */
    T               **map;    /* +0x24: the map of block pointers (freed when the deque is empty) */
    uint32_t          mapSize; /* +0x28: the slot count of the map (not read by the rebuilt code) */
    uint32_t          count;  /* +0x2C: the element count */

    /* the number of elements from a to b (b not before a) */
    static int Distance(const DequeIterator<T> &a, const DequeIterator<T> &b)
    {
        return (int)(b.node - a.node) * DequeIterator<T>::BlockElems + (int)(b.cur - b.blockFirst)
             - (int)(a.cur - a.blockFirst);
    }

    /* 0x4780A0 (pop_front, thiscall, ret 0): the first block is freed; begin moves to the next block. When the deque is
       then empty, both iterators are cleared and the map is freed. The caller has moved begin.cur past the element. */
    void PopFront()
    {
        T **old = begin.node;
        begin.node = old + 1;
        DequeFree(*old);
        if (count == 0) {
            begin.blockFirst = nullptr; begin.blockEnd = nullptr; begin.cur = nullptr; begin.node = nullptr;
            end.blockFirst = nullptr;   end.blockEnd = nullptr;   end.cur = nullptr;   end.node = nullptr;
            DequeFree(map);
        } else {
            begin.EnterBlock();
        }
    }

    /* 0x478130 (pop_back, thiscall, ret 0): the last block is freed; end moves to the end of the block before. When the
       deque is then empty, the block of begin is freed as well if it is the one end points to, both iterators are cleared,
       and the map is freed. */
    void PopBack()
    {
        T **old = end.node;
        end.node = old - 1;
        DequeFree(*old);
        if (count == 0) {
            if (begin.node == end.node)
                DequeFree(*begin.node);
            begin.blockFirst = nullptr; begin.blockEnd = nullptr; begin.cur = nullptr; begin.node = nullptr;
            end.blockFirst = nullptr;   end.blockEnd = nullptr;   end.cur = nullptr;   end.node = nullptr;
            DequeFree(map);
        } else {
            end.blockFirst = *end.node;
            end.blockEnd = end.blockFirst + DequeIterator<T>::BlockElems;
            end.cur = end.blockEnd;
        }
    }

    /* 0x477A30 (erase(first, last), thiscall, hidden return pointer and two iterators; ret 0x24): removes the elements of
       [first, last) and writes the iterator of the element that followed them to result (begin + the count before first).
       The elements before first move up (the front side) or the elements after last move down (the back side), whichever
       is shorter, then the same number of blocks or elements are popped from that end. The side choice is the shorter one;
       the original's choice differs only in which block is left in place, not in the elements. */
    void Erase(DequeIterator<T> *result, DequeIterator<T> first, DequeIterator<T> last)
    {
        int n = Distance(first, last);
        int before = Distance(begin, first);
        int after = (int)count - n - before;

        if (n > 0) {
            if (before < after) {
                /* front side: copy the elements before first back over the erased range, then drop n from the front */
                DequeIterator<T> src = first;
                DequeIterator<T> dst = last;
                for (int i = 0; i < before; i++) {
                    src.Decrement();
                    dst.Decrement();
                    *dst.cur = *src.cur;
                }
                for (int i = 0; i < n; i++) {
                    begin.cur += 1;
                    count--;
                    if (count == 0 || begin.cur == begin.blockEnd)
                        PopFront();
                }
            } else {
                /* back side: copy the elements after last forward over the erased range, then drop n from the back */
                DequeIterator<T> src = last;
                DequeIterator<T> dst = first;
                for (int i = 0; i < after; i++) {
                    *dst.cur = *src.cur;
                    dst.Increment();
                    src.Increment();
                }
                for (int i = 0; i < n; i++) {
                    if (end.cur == end.blockFirst)
                        PopBack();
                    end.cur -= 1;
                    count--;
                    if (count == 0)
                        PopBack();
                }
            }
        }

        /* the result: begin + before (0x4781F0 on a copy of begin) */
        *result = begin;
        result->Add(before);
    }
};

static_assert(sizeof(DequeRecord<uint16_t>) == 0x30, "DequeRecord is 0x30 bytes");
static_assert(offsetof(DequeRecord<uint16_t>, begin) == 0x04, "DequeRecord::begin");
static_assert(offsetof(DequeRecord<uint16_t>, end) == 0x14, "DequeRecord::end");
static_assert(offsetof(DequeRecord<uint16_t>, map) == 0x24, "DequeRecord::map");
static_assert(offsetof(DequeRecord<uint16_t>, mapSize) == 0x28, "DequeRecord::mapSize");
static_assert(offsetof(DequeRecord<uint16_t>, count) == 0x2C, "DequeRecord::count");

}

/* the hook entries of the deque steps (uint16_t elements, the list records of the object manager and the eco sectors) */
void CC_THISCALL S4R_DequeIncrement(msvc6::DequeIterator<uint16_t> *self);
void CC_THISCALL S4R_DequeDecrement(msvc6::DequeIterator<uint16_t> *self);
void CC_THISCALL S4R_DequeAdd(msvc6::DequeIterator<uint16_t> *self, int n);
void CC_THISCALL S4R_DequeIteratorInit(msvc6::DequeIterator<uint16_t> *self, uint16_t *elem, uint16_t **slot);
uint16_t *CC_CDECL S4R_DequeCopyRange(const uint16_t *first, const uint16_t *last, uint16_t *out);
void CC_THISCALL S4R_DequePopFront(msvc6::DequeRecord<uint16_t> *self);
void CC_THISCALL S4R_DequePopBack(msvc6::DequeRecord<uint16_t> *self);
void CC_THISCALL S4R_DequeErase(msvc6::DequeRecord<uint16_t> *self, msvc6::DequeIterator<uint16_t> *result,
                                msvc6::DequeIterator<uint16_t> first, msvc6::DequeIterator<uint16_t> last);

#endif
