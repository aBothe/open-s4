/**
 * @file SUShortVector.cpp
 * @brief SUShortVector (= `msvc6::Vector<uint16_t>`, `msvc6_vector.h`: first +4, last +8, end +0xC)
 * @details
 *   the fill insert 0x41E3F0 (the generic `msvc6::Vector<T>::InsertN`: count copies of the value at a position; reallocation makes
 *   the size plus the larger of size and count). The vector is the selection of CInputProcessor (selectedIds at +0x70) and the other
 *   uint16 vectors that call the insert; the code moves 2-byte words only, so the instance is this one.
 */

/*
 * SUShortVector.cpp - the hook entry of 0x41E3F0 (thiscall, pos, count and value as stack arguments, ret 0xC).
 */
#include "msvc6.h"
#include "util/SUShortVector.hpp"

/* 0x41E3F0 (thiscall, ret 0xC): the fill insert of msvc6::Vector<uint16_t> */
void CC_THISCALL S4R_SUShortVector_InsertN(util::SUShortVector *self, uint16_t *pos, uint32_t count, const uint16_t *value)
{
    self->InsertN(pos, count, value);
}

/* 0x4348D0 (thiscall, ret 0): the thunk of msvc6::Vector<uint16_t>::Size. The original's sar of the byte difference is the same
   count as the word pointer difference. */
uint32_t CC_THISCALL S4R_SUShortVector_Size(util::SUShortVector *self)
{
    const uint32_t result = self->Size();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4348F0 (thiscall, two stack arguments; ret 8): the thunk of msvc6::Vector<uint16_t>::CopyDown. The original also stores the old
   end into its second stack argument slot; that stack artifact is not reproduced (the caller does not read it). eax is dest. */
uint16_t *CC_THISCALL S4R_SUShortVector_CopyDown(util::SUShortVector *self, uint16_t *dest, uint16_t *src)
{
    uint16_t *const result = self->CopyDown(dest, src);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x434930 (thiscall, two stack arguments: first and last; ret 8): a bare ret 8 on disk. Destroying uint16 elements does nothing,
   so the port has no effect and eax is left as it is. */
void CC_THISCALL S4R_SUShortVector_DestroyRange(util::SUShortVector *self, uint16_t *first, uint16_t *last)
{
    (void)self;
    (void)first;
    (void)last;
}

/* 0x442240 (thiscall, pos and the value's address as stack arguments; ret 8): the VC6 insert of one word. The original reads the
   word at the value's address (mov dx, [ecx]), so the value is a uint16 here. Its callers (PickObjectIdAt and three unrebuilt
   loops) do not read eax after it; eax is the new element's position and is returned anyway. */
uint16_t *CC_THISCALL S4R_SUShortVector_Insert(util::SUShortVector *self, uint16_t *pos, const uint16_t *value)
{
    uint16_t *const result = self->Insert(pos, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x442810 (cdecl, two stack arguments; plain ret): the one-word copy used by the selection code. The original reads src only when
   dest is not null, and returns dest in eax. */
uint16_t *CC_CDECL S4R_SUShortVector_CopyWord(uint16_t *dest, const uint16_t *src)
{
    if (dest != nullptr) {
        *dest = *src;
    }
    return dest;
}

/* 0x41E3C0 (thiscall, no arguments; plain ret): the vector destructor. The original calls operator delete (0x5AFEF6) on the
   block at +4, then stores null into +4, +8 and +0xC. The delete is not guarded, as in the original. */
void CC_THISCALL S4R_SUShortVector_Free(util::SUShortVector *self)
{
    msvc6::OperatorDelete(self->first);
    self->first = nullptr;
    self->last = nullptr;
    self->end = nullptr;
}
