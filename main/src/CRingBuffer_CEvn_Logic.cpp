/**
 * @file CRingBuffer_CEvn_Logic.cpp
 * @brief The ring-buffer instance for CEvn_Logic (global namespace): the scalar deleting destructor.
 */

/*
 * CRingBuffer_CEvn_Logic.cpp - the deleting destructor of the CEvn_Logic ring buffer (0x4E73B0, vtable 0x5DC41C). The pointer
 * at +0x14 is read first, then the vtable is stored; the child's slot 2 is called with flag 3 when the pointer is set, and the
 * object is freed when bit 0 of the flags is set.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "CRingBuffer_CEvn_Logic.hpp"

/* the game's vtable of this instance (its slot 0 is the deleting destructor) */
#define VTBL_CRingBuffer_CEvn_Logic ((const void *)EXE_ADDRESS(0x005DC41C))
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

/* 0x4E4BB0 (thiscall, no arguments; ret 0): the body of the destructor, see the header */
void CRingBuffer_CEvn_Logic::DestructorBody()
{
    void *child = owned14;
    *reinterpret_cast<const void **>(this) = VTBL_CRingBuffer_CEvn_Logic;
    if (child)
        ((void (CC_THISCALL *)(void *, int))VFUNC(child, 2))(child, 3);
}

void *CRingBuffer_CEvn_Logic::DeletingDestructor(uint8_t flags)
{
    DestructorBody();
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

/* 0x4E7340 (vtable slot 2; thiscall, no arguments; ret 0): the entry at the head, then the head moves on by one, modulo
 * the capacity. The original computes the entry from the old head before the division, and stores the remainder at +0x08. */
void *CRingBuffer_CEvn_Logic::TakeHeadEntry()
{
    const uint32_t oldHead = head;
    uint8_t *entry = reinterpret_cast<uint8_t *>(owned14) + oldHead * 0x20; /* 0x20-byte entries */
    head = (oldHead + 1) % capacity;
    return entry;
}

/* 0x4E7360 (vtable slot 3; thiscall, no arguments; ret 0): head != tail, as a bool (setne al). */
bool CRingBuffer_CEvn_Logic::HeadIsNotTail() const
{
    return head != tail;
}

/* 0x4E7370 (vtable slot 4; thiscall, no arguments; ret 0): savedHead = head. */
void CRingBuffer_CEvn_Logic::SaveHead()
{
    savedHead = head;
}

/* 0x4E7380 (vtable slot 5; thiscall, no arguments; ret 0): savedHead != tail, as a bool (setne al). */
bool CRingBuffer_CEvn_Logic::SavedHeadIsNotTail() const
{
    return savedHead != tail;
}

/* 0x4E72A0 (vtable slot 1; thiscall, one stack argument (the source entry); ret 4). The original computes the tail's entry
 * address first, then tests (tail + 1) % capacity against the head; the copy reads source bytes 4 to 0x1F (the source must be
 * readable: a null source faults on the first read, as in the original), and the tail is then set to (tail + 1) % capacity. */
bool CRingBuffer_CEvn_Logic::PutTailEntry(const void *source)
{
    if ((tail + 1) % capacity == head)
        return false;
    uint8_t *const entry = reinterpret_cast<uint8_t *>(owned14) + tail * 0x20;
    const uint8_t *const from = static_cast<const uint8_t *>(source);
    for (uint32_t i = 4; i < 0x20; ++i)
        entry[i] = from[i];
    tail = (tail + 1) % capacity;
    return true;
}

/* 0x4E7390 (vtable slot 6; thiscall, no arguments; ret 0): the entry at savedHead, then savedHead moves on modulo capacity. */
void *CRingBuffer_CEvn_Logic::TakeSavedEntry()
{
    const uint32_t oldSaved = savedHead;
    uint8_t *const entry = reinterpret_cast<uint8_t *>(owned14) + oldSaved * 0x20;
    savedHead = (oldSaved + 1) % capacity;
    return entry;
}

/* 0x4E4BB0 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CRingBuffer_CEvn_Logic_DestructorBody(CRingBuffer_CEvn_Logic *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

void *CC_THISCALL S4R_CRingBuffer_CEvn_Logic_DeletingDestructor(CRingBuffer_CEvn_Logic *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

void *CC_THISCALL S4R_CRingBuffer_CEvn_Logic_TakeHeadEntry(CRingBuffer_CEvn_Logic *self)
{
    void *r = self->TakeHeadEntry();
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CRingBuffer_CEvn_Logic_HeadIsNotTail(const CRingBuffer_CEvn_Logic *self)
{
    const bool r = self->HeadIsNotTail();
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CRingBuffer_CEvn_Logic_SaveHead(CRingBuffer_CEvn_Logic *self)
{
    self->SaveHead();
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_CRingBuffer_CEvn_Logic_SavedHeadIsNotTail(const CRingBuffer_CEvn_Logic *self)
{
    const bool r = self->SavedHeadIsNotTail();
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CRingBuffer_CEvn_Logic_PutTailEntry(CRingBuffer_CEvn_Logic *self, const void *source)
{
    const bool r = self->PutTailEntry(source);
    S4R_NO_TAIL_JUMP();
    return r;
}

void *CC_THISCALL S4R_CRingBuffer_CEvn_Logic_TakeSavedEntry(CRingBuffer_CEvn_Logic *self)
{
    void *r = self->TakeSavedEntry();
    S4R_NO_TAIL_JUMP();
    return r;
}
