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
 * DequeRecord<T> (0x30 bytes): one record of the object lists (the eco sector manager's lists, CMapObjectMgr's task
 * lists): the begin iterator at +4, the end iterator at +0x14, the map at +0x24 and its slot count at +0x28, the element
 * count at +0x2C.
 *
 * The operator new and delete of the game (0x5B0242 and 0x5AFEF6, cdecl, one argument) allocate and free blocks and the
 * map. They are called through their addresses: the game's own allocator, a boundary.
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
    msvc6::OperatorDelete(p);
}

/* operator new of the game (0x5B0242): the same boundary */
inline void *DequeAlloc(uint32_t bytes)
{
    return msvc6::OperatorNew(bytes);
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

    /* 0x478120 (the original default constructor; thiscall, no arguments; ret 0): clears the four words to null. */
    void Clear()
    {
        blockFirst = nullptr;
        blockEnd = nullptr;
        cur = nullptr;
        node = nullptr;
    }

    /* 0x478AD0 (copy of an iterator from a pointer; thiscall, one stack argument; ret 4; returns this): the four words of
       *src are copied to this, in the order blockFirst, blockEnd, cur, node. */
    DequeIterator *CopyFrom(const DequeIterator *src)
    {
        blockFirst = src->blockFirst;
        blockEnd = src->blockEnd;
        cur = src->cur;
        node = src->node;
        return this;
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

    /* pop_front's end of a block (0x472150 in the exe for CEntityEvent): the block is freed and begin moves to the next one;
       a deque that is empty now loses its iterators and its map */
    void PopFrontBlock()
    {
        OperatorDelete(*begin.node++);
        if (count == 0) {
            begin = DequeIterator<T>{};
            end = DequeIterator<T>{};
            OperatorDelete(map);
        } else {
            begin.Init(*begin.node, begin.node);
        }
    }

    /* pop_back's end of a block (0x472270): the same from the back */
    void PopBackBlock()
    {
        OperatorDelete(*end.node--);
        if (count == 0) {
            if (begin.node != end.node)
                OperatorDelete(*begin.node);
            begin = DequeIterator<T>{};
            end = DequeIterator<T>{};
            OperatorDelete(map);
        } else {
            end.Init(*end.node + DequeIterator<T>::BlockElems, end.node);
        }
    }

    /* the number of elements from a to b (b not before a) */
    static int Distance(const DequeIterator<T> &a, const DequeIterator<T> &b)
    {
        return (int)(b.node - a.node) * DequeIterator<T>::BlockElems + (int)(b.cur - b.blockFirst)
             - (int)(a.cur - a.blockFirst);
    }

    /* 0x478AF0 (cdecl; the result pointer, then first, last and dst passed by value as four words each, blockFirst, blockEnd,
       cur, node; plain ret; returns the result pointer in eax): copies the elements from first.cur up to last.cur into dst,
       advancing dst's cursor and its block (the dst slot moves to the next block when its cursor reaches the block end, the
       source slot likewise). When first.cur equals last.cur nothing is copied and result is dst. blockFirst of first and of
       last are not read. */
    static DequeIterator<T> *CopyRange(DequeIterator<T> *result, DequeIterator<T> first, DequeIterator<T> last,
                                       DequeIterator<T> dst)
    {
        T *dstFirst = dst.blockFirst;
        T *dstEnd = dst.blockEnd;
        T *dstCur = dst.cur;
        T **dstNode = dst.node;
        if (first.cur != last.cur) {
            T *srcEnd = first.blockEnd;
            T **srcNode = first.node;
            T *srcCur = first.cur;
            do {
                *dstCur = *srcCur;
                dstCur += 1;
                if (dstCur == dstEnd) {
                    dstNode += 1;
                    dstFirst = *dstNode;
                    dstCur = dstFirst;
                    dstEnd = dstFirst + DequeIterator<T>::BlockElems;
                }
                srcCur += 1;
                if (srcCur == srcEnd) {
                    srcNode += 1;
                    srcCur = *srcNode;
                    srcEnd = srcCur + DequeIterator<T>::BlockElems;
                }
            } while (srcCur != last.cur);
        }
        result->blockFirst = dstFirst;
        result->blockEnd = dstEnd;
        result->cur = dstCur;
        result->node = dstNode;
        return result;
    }

    /* 0x476E40 (thiscall, no arguments; ret 0): every element is popped from the front, which frees the blocks and the map. */
    void Drain()
    {
        while (count != 0) {
            begin.cur += 1;
            count -= 1;
            if (count == 0 || begin.cur == begin.blockEnd)
                PopFront();
        }
    }

    /* 0x476EF0 (thiscall, no arguments; ret 0): the element count, the word at +0x2C (the original returns it in eax). */
    uint32_t Count() const
    {
        return count;
    }

    /* 0x476F90 (stdcall, two stack arguments; ret 8; no this): operator delete of the first argument (the game's allocator,
       0x5AFEF6); the second argument is popped and not read. */
    static void FreeBlock(void *block, uint32_t /* unused */)
    {
        DequeFree(block);
    }

    /* 0x477F00 (_Buyfront, thiscall, no arguments; ret 0): a new block in front; begin.cur is left one past the place of the
       next element. Cases, as the original branches:
         count == 0                        the block and a map of two slots; both iterators at the block's element 0x401;
         a free map slot before begin      the new block takes it;
         one block only and no room        the block moves to the next slot, the new one takes its place;
         otherwise                         a map of twice the used slots, the used ones copied to its middle. */
    void BuyFront()
    {
        T *block = static_cast<T *>(DequeAlloc(MSVC_DEQUE_BLOCK_BYTES));
        if (count == 0) {
            mapSize = 2;
            map = static_cast<T **>(DequeAlloc(2 * sizeof(T *)));
            map[1] = block;
            DequeIterator<T> middle;
            middle.Init(block + DequeIterator<T>::BlockElems / 2 + 1, &map[1]);
            begin = middle;
            end = middle;
            return;
        }
        T **front;
        if (map < begin.node) {
            front = begin.node - 1;
        } else if (end.node == begin.node) {
            end.node = begin.node + 1;
            begin.node[1] = *begin.node;
            front = begin.node;
        } else {
            const int used = static_cast<int>(end.node - begin.node) + 1;
            T **grown = static_cast<T **>(DequeAlloc(static_cast<uint32_t>(2 * used) * sizeof(T *)));
            T **copied = grown + used / 2;
            for (int i = 0; i < used; i++)
                copied[i] = begin.node[i];
            DequeFree(map);
            map = grown;
            mapSize = static_cast<uint32_t>(2 * used);
            front = copied - 1;
            *front = block;
            DequeIterator<T> last;
            last.Init(end.cur, front + used);
            end = last;
        }
        *front = block;
        DequeIterator<T> first;
        first.Init(block + DequeIterator<T>::BlockElems, front);
        begin = first;
    }

    /* 0x477DA0 (_Buyback, thiscall, no arguments; ret 0): a new block at the back. Cases, as the original branches:
         count == 0                        the block and a map of two slots; both iterators at the block's element 0x400 (cur = block + 0x800 bytes);
         the end's map slot is not the last one   the slot after the end takes the block; end moves to it, its cur is the block's start;
         the end is in the last slot       a map of twice the used slots: the used ones (begin to end) are copied to its middle, the
                                           block follows them; begin keeps its cur, end is the block's start.
       The count does not change. */
    void BuyBack()
    {
        T *block = static_cast<T *>(DequeAlloc(MSVC_DEQUE_BLOCK_BYTES));
        if (count == 0) {
            mapSize = 2;
            map = static_cast<T **>(DequeAlloc(2 * sizeof(T *)));
            map[1] = block;
            DequeIterator<T> middle;
            middle.Init(block + DequeIterator<T>::BlockElems / 2, &map[1]);
            begin = middle;
            end = middle;
            return;
        }
        if (end.node < map + mapSize - 1) {
            end.node += 1;
            *end.node = block;
            end.blockFirst = block;
            end.blockEnd = block + DequeIterator<T>::BlockElems;
            end.cur = block;
            return;
        }
        const int used = static_cast<int>(end.node - begin.node) + 1;
        int32_t bytes = static_cast<int32_t>(2 * used) * 4;
        if (bytes < 0)
            bytes = 0;
        T **grown = static_cast<T **>(DequeAlloc(static_cast<uint32_t>(bytes)));
        T **copied = grown + used / 2;
        T **dst = copied;
        for (T **src = begin.node; src != end.node + 1; ++src, ++dst)
            *dst = *src;
        DequeFree(map);
        map = grown;
        mapSize = static_cast<uint32_t>(2 * used);
        copied[used] = block;
        begin.blockFirst = copied[0];
        begin.blockEnd = copied[0] + DequeIterator<T>::BlockElems;
        begin.node = copied;
        end.blockFirst = block;
        end.blockEnd = block + DequeIterator<T>::BlockElems;
        end.cur = block;
        end.node = copied + used;
    }

    /* push_back (0x479240 in the exe for uint16_t): end always names a free slot; a new block is bought as soon as the last
       one of the current block is taken */
    void PushBack(T value)
    {
        const bool hasRoom = count != 0 && end.cur != end.blockEnd;
        if (!hasRoom)
            BuyBack();
        T *const place = end.cur;
        end.cur = place + 1;
        if (place)
            *place = value;
        if (hasRoom && end.cur == end.blockEnd)
            BuyBack();
        count++;
    }

    /* push_front, inlined in the original: a new block when the deque is empty or begin is at its block's start */
    void PushFront(T value)
    {
        if (count == 0 || begin.cur == begin.blockFirst)
            BuyFront();
        T *place = begin.cur - 1;
        begin.cur = place;
        if (place)
            *place = value;
        count++;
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

    /* operator= (0x4783A0 in the exe for uint16_t): the common elements are overwritten, then the rest of this deque is
       erased or the rest of the source is pushed at the back */
    void Assign(const DequeRecord &source)
    {
        if (this == &source)
            return;
        DequeIterator<T> in = source.begin;
        DequeIterator<T> out = begin;
        if (source.count <= count) {
            while (in.cur != source.end.cur) {
                *out.cur = *in.cur;
                in.Increment();
                out.Increment();
            }
            DequeIterator<T> following;
            Erase(&following, out, end);
        } else {
            for (uint32_t i = count; i != 0; i--) {
                *out.cur = *in.cur;
                in.Increment();
                out.Increment();
            }
            while (in.cur != source.end.cur) {
                PushBack(*in.cur);
                in.Increment();
            }
        }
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
void CC_THISCALL S4R_DequeIteratorClear(msvc6::DequeIterator<uint16_t> *self);
void CC_THISCALL S4R_DequeRecordDrain(msvc6::DequeRecord<uint16_t> *self); /* 0x476E40 (ret 0) */
msvc6::DequeIterator<uint16_t> *CC_THISCALL S4R_DequeIteratorCopy(msvc6::DequeIterator<uint16_t> *self,
                                                                  const msvc6::DequeIterator<uint16_t> *src); /* 0x478AD0 (ret 4) */
msvc6::DequeIterator<uint16_t> *CC_CDECL S4R_DequeIteratorCopyRange(msvc6::DequeIterator<uint16_t> *result,
                                                                    msvc6::DequeIterator<uint16_t> first,
                                                                    msvc6::DequeIterator<uint16_t> last,
                                                                    msvc6::DequeIterator<uint16_t> dst); /* 0x478AF0 (cdecl, ret 0) */
uint32_t CC_THISCALL S4R_DequeRecordCount(const msvc6::DequeRecord<uint16_t> *self); /* 0x476EF0 (ret 0) */
void CC_STDCALL S4R_DequeRecordFreeBlock(void *block, uint32_t unused); /* 0x476F90 (stdcall, ret 8) */
void CC_THISCALL S4R_DequeIncrement(msvc6::DequeIterator<uint16_t> *self);
msvc6::DequeIterator<uint16_t> *CC_THISCALL S4R_DequeDecrement(msvc6::DequeIterator<uint16_t> *self);
void CC_THISCALL S4R_DequeAdd(msvc6::DequeIterator<uint16_t> *self, int n);
void CC_THISCALL S4R_DequeIteratorInit(msvc6::DequeIterator<uint16_t> *self, uint16_t *elem, uint16_t **slot);
void **CC_CDECL S4R_DequeCopyRange(void *const *first, void *const *last, void **out);
void CC_THISCALL S4R_DequeBuyFront(msvc6::DequeRecord<uint16_t> *self);
void CC_THISCALL S4R_DequeBuyBack(msvc6::DequeRecord<uint16_t> *self); /* 0x477DA0 (thiscall, ret 0) */
void CC_THISCALL S4R_DequePopFront(msvc6::DequeRecord<uint16_t> *self);
void CC_THISCALL S4R_DequePopBack(msvc6::DequeRecord<uint16_t> *self);
void CC_THISCALL S4R_DequeErase(msvc6::DequeRecord<uint16_t> *self, msvc6::DequeIterator<uint16_t> *result,
                                msvc6::DequeIterator<uint16_t> first, msvc6::DequeIterator<uint16_t> last);

#endif
