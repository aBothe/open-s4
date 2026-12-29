/* CRingBuffer_CEvn_Logic.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * The instance of the ring-buffer template for CEvn_Logic (RTTI name ?$CRingBuffer@VCEvn_Logic@@, vtable 0x5DC41C, seven
 * slots). Its layout:
 *   +0x00 vptr
 *   +0x04 capacity, +0x08 head, +0x0C tail, +0x10 savedHead
 *   +0x14 the entries, 0x20 bytes each (EventEngine.dll CEvn_Logic), with their count in the dword before them
 */
#ifndef S4R_CRINGBUFFER_CEVNLOGIC_HPP
#define S4R_CRINGBUFFER_CEVNLOGIC_HPP

#include <stddef.h>
#include "msvc6.h"

class CRingBuffer_CEvn_Logic {
public:
    /* the number of entries of the one ring the game builds */
    static constexpr uint32_t EntryCount = 0x400;

    /* the constructor, inline in the original's load (0x4E4710): empty indices and EntryCount constructed entries */
    CRingBuffer_CEvn_Logic();

    /* slot 0. 0x4E73B0 (thiscall, one stack argument; ret 4) is the deleting form; 0x4E4BB0 (ret 0) is the body: it releases
     * the entries at +0x14 through slot 2 of the first entry's vtable with flag 3 (when set). */
    virtual ~CRingBuffer_CEvn_Logic();

    /* slot 1, 0x4E72A0 (thiscall, one stack argument (the source entry); ret 4): when the tail moved on by one is not the head,
     * copies bytes 4 to 0x1F of the source into the entry at the tail (bytes 0 to 3 of the entry are not written) and moves
     * the tail on; returns true. When the buffer is full it returns false and changes nothing. */
    virtual bool PutTailEntry(const void *source);

    /* slot 2, 0x4E7340 (thiscall, no arguments; ret 0): takes the entry at the head. Returns entries + head * 0x20 and moves
     * the head on: head = (head + 1) % capacity (the division by a zero capacity faults, as in the original). */
    virtual void *TakeHeadEntry();

    /* slot 3, 0x4E7360 (ret 0): true when head differs from tail (the name is a guess from the two indices) */
    virtual bool HeadIsNotTail() const;

    /* slot 4, 0x4E7370 (ret 0): copies head into savedHead */
    virtual void SaveHead();

    /* slot 5, 0x4E7380 (ret 0): true when savedHead differs from tail */
    virtual bool SavedHeadIsNotTail() const;

    /* slot 6, 0x4E7390 (ret 0): returns the entry at savedHead and moves savedHead on, modulo the capacity */
    virtual void *TakeSavedEntry();

    uint32_t capacity;  /* +0x04: the number of entries; the divisor of the index wraps */
    uint32_t head;      /* +0x08: the index of the next entry to take */
    uint32_t tail;      /* +0x0C: the index PutTailEntry writes */
    uint32_t savedHead; /* +0x10: a copy of head (the name is a guess) */
    void    *entries;   /* +0x14 */
};

static_assert(offsetof(CRingBuffer_CEvn_Logic, capacity) == 0x04, "capacity");
static_assert(offsetof(CRingBuffer_CEvn_Logic, head) == 0x08, "head");
static_assert(offsetof(CRingBuffer_CEvn_Logic, tail) == 0x0C, "tail");
static_assert(offsetof(CRingBuffer_CEvn_Logic, savedHead) == 0x10, "savedHead");
static_assert(offsetof(CRingBuffer_CEvn_Logic, entries) == 0x14, "entries");
static_assert(sizeof(CRingBuffer_CEvn_Logic) == 0x18, "the second base of CLogicRingBuffer follows at +0x18");

void CC_THISCALL S4R_CRingBuffer_CEvn_Logic_DestructorBody(CRingBuffer_CEvn_Logic *self); /* 0x4E4BB0 (ret 0) */
void *CC_THISCALL S4R_CRingBuffer_CEvn_Logic_DeletingDestructor(CRingBuffer_CEvn_Logic *self, uint8_t flags); /* 0x4E73B0 */
void *CC_THISCALL S4R_CRingBuffer_CEvn_Logic_TakeHeadEntry(CRingBuffer_CEvn_Logic *self); /* 0x4E7340 */
bool CC_THISCALL S4R_CRingBuffer_CEvn_Logic_HeadIsNotTail(const CRingBuffer_CEvn_Logic *self); /* 0x4E7360 */
void CC_THISCALL S4R_CRingBuffer_CEvn_Logic_SaveHead(CRingBuffer_CEvn_Logic *self); /* 0x4E7370 */
bool CC_THISCALL S4R_CRingBuffer_CEvn_Logic_SavedHeadIsNotTail(const CRingBuffer_CEvn_Logic *self); /* 0x4E7380 */
bool CC_THISCALL S4R_CRingBuffer_CEvn_Logic_PutTailEntry(CRingBuffer_CEvn_Logic *self, const void *source); /* 0x4E72A0 */
void *CC_THISCALL S4R_CRingBuffer_CEvn_Logic_TakeSavedEntry(CRingBuffer_CEvn_Logic *self); /* 0x4E7390 */

#endif
