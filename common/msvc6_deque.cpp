/**
 * @file msvc6_deque.cpp
 * @brief msvc6 deque steps (uint16 elements; the iterator, the record of begin and end)
 * @details
 *   `src/msvc6_deque.cpp` (with `msvc6_deque.h`). Used by CMapObjectMgr::Kill (0x476070), which is not rebuilt yet.
 *   `DequeIterator::Increment` 0x477D70, `Decrement` 0x478A40, `Add` 0x4781F0 (thiscall, one argument, ret 4), `DequeRecord::PopFront` 0x4780A0, `PopBack` 0x478130, `Erase` 0x477A30 (thiscall, hidden return pointer and two iterators, ret 0x24). The side that moves is the shorter one, so the elements match the original but the block placement can differ; the operator delete 0x5AFEF6 is called through its address. Checked: checkrets 0 mismatches (2179 hooks); not yet run in the game.
 */

/* msvc6_deque.cpp - the hook entries of the deque steps of msvc6_deque.h (uint16_t elements). Each entry is the original
   address's calling convention: thiscall, with the arguments the original takes (ret 0, 4, 0x24). */
#include "msvc6.h"
#include "msvc6_deque.h"

void CC_THISCALL S4R_DequeIteratorInit(msvc6::DequeIterator<uint16_t> *self, uint16_t *elem, uint16_t **slot)  /* 0x4781C0 */
{
    self->Init(elem, slot);
}

/* 0x478260 (cdecl, three stack arguments: first, last, out; ret 0): copies the dword range [first, last) (4-byte map
   entries, i.e. the block pointers of a deque map) to out and returns the end of the copy (the original leaves the out
   pointer in eax). */
void **CC_CDECL S4R_DequeCopyRange(void *const *first, void *const *last, void **out)
{
    for (; first != last; ++first, ++out)
        *out = *first;
    return out;
}

/* 0x478120 (the original default constructor; thiscall, no arguments; ret 0): clears the four words to null */
void CC_THISCALL S4R_DequeIteratorClear(msvc6::DequeIterator<uint16_t> *self)
{
    self->Clear();
    S4R_NO_TAIL_JUMP();
}

/* 0x478AD0 (thiscall, one stack argument; ret 4): the copy of the iterator at src; the original returns this in eax */
msvc6::DequeIterator<uint16_t> *CC_THISCALL S4R_DequeIteratorCopy(msvc6::DequeIterator<uint16_t> *self,
                                                                  const msvc6::DequeIterator<uint16_t> *src)
{
    msvc6::DequeIterator<uint16_t> *r = self->CopyFrom(src);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x478AF0 (cdecl; result pointer, then first, last, dst by value; plain ret): the range copy of DequeIterator::CopyRange.
   The result pointer is returned in eax, as the original does. */
msvc6::DequeIterator<uint16_t> *CC_CDECL S4R_DequeIteratorCopyRange(msvc6::DequeIterator<uint16_t> *result,
                                                                    msvc6::DequeIterator<uint16_t> first,
                                                                    msvc6::DequeIterator<uint16_t> last,
                                                                    msvc6::DequeIterator<uint16_t> dst)
{
    msvc6::DequeIterator<uint16_t> *r = msvc6::DequeRecord<uint16_t>::CopyRange(result, first, last, dst);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x476EF0 (thiscall, no arguments; ret 0): the element count of the record, returned in eax */
uint32_t CC_THISCALL S4R_DequeRecordCount(const msvc6::DequeRecord<uint16_t> *self)
{
    const uint32_t r = self->Count();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x476F90 (stdcall, two stack arguments; ret 8): operator delete of the first argument; the second is not read */
void CC_STDCALL S4R_DequeRecordFreeBlock(void *block, uint32_t unused)
{
    msvc6::DequeRecord<uint16_t>::FreeBlock(block, unused);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_DequeRecordDrain(msvc6::DequeRecord<uint16_t> *self)
{
    self->Drain();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_DequeIncrement(msvc6::DequeIterator<uint16_t> *self)   /* 0x477D70 */
{
    self->Increment();
}

/* returns the iterator: the original keeps it in eax, and its callers read through it */
msvc6::DequeIterator<uint16_t> *CC_THISCALL S4R_DequeDecrement(msvc6::DequeIterator<uint16_t> *self)   /* 0x478A40 */
{
    self->Decrement();
    return self;
}

void CC_THISCALL S4R_DequeAdd(msvc6::DequeIterator<uint16_t> *self, int n)  /* 0x4781F0 */
{
    self->Add(n);
}

void CC_THISCALL S4R_DequeBuyFront(msvc6::DequeRecord<uint16_t> *self) { self->BuyFront(); }
void CC_THISCALL S4R_DequeBuyBack(msvc6::DequeRecord<uint16_t> *self) { self->BuyBack(); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_DequePopFront(msvc6::DequeRecord<uint16_t> *self)      /* 0x4780A0 */
{
    self->PopFront();
}

void CC_THISCALL S4R_DequePopBack(msvc6::DequeRecord<uint16_t> *self)       /* 0x478130 */
{
    self->PopBack();
}

void CC_THISCALL S4R_DequeErase(msvc6::DequeRecord<uint16_t> *self, msvc6::DequeIterator<uint16_t> *result,
                                msvc6::DequeIterator<uint16_t> first, msvc6::DequeIterator<uint16_t> last)  /* 0x477A30 */
{
    self->Erase(result, first, last);
}
