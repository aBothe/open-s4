/* CRingBuffer_CEvn_Logic.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * The instance of the ring-buffer template for CEvn_Logic (RTTI name ?$CRingBuffer@VCEvn_Logic@@, vtable 0x5DC41C). Its
 * layout, from the functions that read it:
 *   +0x00 the vtable (stored by the deleting destructor 0x4E73B0)
 *   +0x04 the capacity (the divisor of the index arithmetic in 0x4E7340 and 0x4E72A0; the name is a guess)
 *   +0x08 the head: the index of the entry that 0x4E7340 takes next
 *   +0x0C the tail: the index that 0x4E72A0 (slot 1) uses for its entry; the name is a guess
 *   +0x14 the pointer the deleting destructor releases (see the note on owned14 below)
 * The entries are 0x20 bytes each (0x4E7340 computes head * 0x20 + the pointer at +0x14).
 */
#ifndef S4R_CRINGBUFFER_CEVNLOGIC_HPP
#define S4R_CRINGBUFFER_CEVNLOGIC_HPP

#include <stddef.h>
#include "msvc6.h"
#include "WrapperTrace.hpp"

class CRingBuffer_CEvn_Logic {
public:
    /* 0x4E73B0 (vtable slot 0 of 0x5DC41C; thiscall, one stack argument; ret 4): stores the vtable, releases the pointer at
     * +0x14 through slot 2 of its vtable with flag 3 (when set), then frees the object when bit 0 of flags is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);

    /* 0x4E4BB0 (thiscall, no arguments; ret 0; the destructor body without the delete): stores the vtable and releases the pointer at
     * +0x14 through slot 2 with flag 3. The deleting destructor runs this body first. */
    void DestructorBody();

    /* 0x4E7340 (vtable slot 2 of 0x5DC41C; thiscall, no arguments; ret 0): takes the entry at the head. Returns
     * entries + head * 0x20 and moves the head on: head = (head + 1) % capacity (the division by a zero capacity faults,
     * as in the original). */
    void *TakeHeadEntry();

    /* 0x4E7360 (vtable slot 3 of 0x5DC41C; thiscall, no arguments; ret 0): true when head differs from tail (the name is a
     * guess from the two indices). */
    bool HeadIsNotTail() const;

    /* 0x4E7370 (vtable slot 4; thiscall, no arguments; ret 0): copies head into savedHead (+0x10). */
    __attribute__((noinline)) void SaveHead();

    /* 0x4E7380 (vtable slot 5; thiscall, no arguments; ret 0): true when savedHead differs from tail. */
    __attribute__((noinline)) bool SavedHeadIsNotTail() const;

    /* 0x4E72A0 (vtable slot 1 of 0x5DC41C and of 0x5DC3FC; thiscall, one stack argument (the source entry); ret 4): when the tail
     * moved on by one is not the head, copies bytes 4 to 0x1F of the source into the entry at the tail (bytes 0 to 3 of the entry
     * are not written) and moves the tail on; returns true. When the buffer is full it returns false and changes nothing. */
    __attribute__((noinline)) bool PutTailEntry(const void *source);

    /* 0x4E7390 (vtable slot 6; thiscall, no arguments; ret 0): returns the entry at savedHead and moves savedHead on, modulo the
     * capacity (the same as TakeHeadEntry, with savedHead). */
    __attribute__((noinline)) void *TakeSavedEntry();

    /* vtable slot 4 (SaveHead; thiscall, no arguments; ret 0): the vtable route when S4R_WRAPPER_VIRTUAL, else SaveHead */
    void CallSaveHead()
    {
        S4R_COUNT_WRAPPER(CRingBuffer_SaveHead);
        if (S4R_WRAPPER_VIRTUAL(CRingBuffer_SaveHead))
            reinterpret_cast<void (CC_THISCALL *)(void *)>(VFUNC(this, 4))(this);
        else
            SaveHead();
    }

    /* vtable slot 5 (SavedHeadIsNotTail; thiscall, no arguments; ret 0): the eax of the call; the callers keep its low byte */
    uint32_t CallSavedHeadIsNotTail()
    {
        S4R_COUNT_WRAPPER(CRingBuffer_SavedHeadIsNotTail);
        if (S4R_WRAPPER_VIRTUAL(CRingBuffer_SavedHeadIsNotTail))
            return reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(this, 5))(this);
        return SavedHeadIsNotTail() ? 1u : 0u;
    }

    /* vtable slot 6 (TakeSavedEntry; thiscall, no arguments; ret 0) */
    void *CallTakeSavedEntry()
    {
        S4R_COUNT_WRAPPER(CRingBuffer_TakeSavedEntry);
        if (S4R_WRAPPER_VIRTUAL(CRingBuffer_TakeSavedEntry))
            return reinterpret_cast<void *(CC_THISCALL *)(void *)>(VFUNC(this, 6))(this);
        return TakeSavedEntry();
    }

    /* vtable slot 1 (PutTailEntry; thiscall, the source entry as its one argument; ret 4: the eax, the callers keep its low byte) */
    uint32_t CallPutTailEntry(const void *source)
    {
        S4R_COUNT_WRAPPER(CRingBuffer_PutTailEntry);
        if (S4R_WRAPPER_VIRTUAL(CRingBuffer_PutTailEntry))
            return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, const void *)>(VFUNC(this, 1))(this, source);
        return PutTailEntry(source) ? 1u : 0u;
    }

    void    *vtable;     /* +0x00: the vtable (0x5DC41C; stored by the deleting destructor) */
    uint32_t capacity;   /* +0x04: the number of entries; the divisor of the head's wrap (0x4E7340) */
    uint32_t head;       /* +0x08: the index of the next entry to take (0x4E7340 writes it) */
    uint32_t tail;       /* +0x0C: the index used by 0x4E72A0 for its entry (PutTailEntry); a guess from its use */
    uint32_t savedHead;  /* +0x10: a copy of head, written by SaveHead (0x4E7370) and read by SavedHeadIsNotTail (0x4E7380);
                          * the name is a guess */
    /* +0x14: read by 0x4E7340 as the base of the 0x20-byte entries (TakeHeadEntry) and released by the destructor through
     * slot 2 with flag 3. Both uses cannot be one object type as far as known: the destructor's reading is not resolved
     * yet (the destructor is kept as it was). */
    void    *owned14;
};

static_assert(offsetof(CRingBuffer_CEvn_Logic, vtable) == 0x00, "vtable");
static_assert(offsetof(CRingBuffer_CEvn_Logic, capacity) == 0x04, "capacity");
static_assert(offsetof(CRingBuffer_CEvn_Logic, head) == 0x08, "head");
static_assert(offsetof(CRingBuffer_CEvn_Logic, tail) == 0x0C, "tail");
static_assert(offsetof(CRingBuffer_CEvn_Logic, savedHead) == 0x10, "savedHead");
static_assert(offsetof(CRingBuffer_CEvn_Logic, owned14) == 0x14, "owned14");

void CC_THISCALL S4R_CRingBuffer_CEvn_Logic_DestructorBody(CRingBuffer_CEvn_Logic *self); /* 0x4E4BB0 (ret 0) */
void *CC_THISCALL S4R_CRingBuffer_CEvn_Logic_DeletingDestructor(CRingBuffer_CEvn_Logic *self, uint8_t flags); /* 0x4E73B0 */
void *CC_THISCALL S4R_CRingBuffer_CEvn_Logic_TakeHeadEntry(CRingBuffer_CEvn_Logic *self); /* 0x4E7340 */
bool CC_THISCALL S4R_CRingBuffer_CEvn_Logic_HeadIsNotTail(const CRingBuffer_CEvn_Logic *self); /* 0x4E7360 */
void CC_THISCALL S4R_CRingBuffer_CEvn_Logic_SaveHead(CRingBuffer_CEvn_Logic *self); /* 0x4E7370 */
bool CC_THISCALL S4R_CRingBuffer_CEvn_Logic_SavedHeadIsNotTail(const CRingBuffer_CEvn_Logic *self); /* 0x4E7380 */
bool CC_THISCALL S4R_CRingBuffer_CEvn_Logic_PutTailEntry(CRingBuffer_CEvn_Logic *self, const void *source); /* 0x4E72A0 */
void *CC_THISCALL S4R_CRingBuffer_CEvn_Logic_TakeSavedEntry(CRingBuffer_CEvn_Logic *self); /* 0x4E7390 */

#endif
