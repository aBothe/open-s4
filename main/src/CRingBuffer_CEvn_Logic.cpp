/**
 * @file CRingBuffer_CEvn_Logic.cpp
 * @brief The ring-buffer instance for CEvn_Logic (global namespace).
 */

#include "s4.h"
#include "msvc6_ehvec.h"
#include "msvc6_runtime.hpp"
#include "UnwindGuard.hpp"
#include "CRingBuffer_CEvn_Logic.hpp"
#include "engine/CEvn_LogicEntry.hpp"

/* 0x4E73E0 (thiscall): the constructor of one entry; 0x5C109C: the import of its destructor */
#define CEVN_LOGIC_ENTRY_CONSTRUCTOR 0x004E73E0u
#define CEVN_LOGIC_ENTRY_DESTRUCTOR_IMPORT 0x005C109Cu

CRingBuffer_CEvn_Logic::CRingBuffer_CEvn_Logic()
{
    tail = 0;
    head = 0;
    savedHead = 0;
    capacity = EntryCount;

    void *constructed = nullptr;
    void *elementBlock = game_new(4 + EntryCount * 0x20);
    msvc6::UnwindGuard guardElements([&elementBlock] {
        if (elementBlock)
            game_delete(elementBlock);
    });
    if (elementBlock) {
        /* the block starts with the element count; the elements follow it */
        *static_cast<uint32_t *>(elementBlock) = EntryCount;
        void *const elements = static_cast<uint8_t *>(elementBlock) + 4;
        msvc6::EhVectorConstructorIterator(elements, 0x20, EntryCount,
                                           reinterpret_cast<void (CC_THISCALL *)(void *)>(CEVN_LOGIC_ENTRY_CONSTRUCTOR),
                                           reinterpret_cast<void (CC_THISCALL *)(void *)>(IAT_PTR(CEVN_LOGIC_ENTRY_DESTRUCTOR_IMPORT)));
        constructed = elements;
    }
    entries = constructed;
    guardElements.Dismiss();
}

/* 0x4E4BB0: the entries are CEvn_Logic objects of EventEngine.dll; slot 2 of the first one with flags 3 destroys the array
   and frees the block */
CRingBuffer_CEvn_Logic::~CRingBuffer_CEvn_Logic()
{
    if (entries)
        static_cast<engine::CEvn_LogicEntry *>(entries)->VectorDeletingDestructor(3);
}

/* 0x4E7340 (slot 2; thiscall, no arguments; ret 0): the entry at the head, then the head moves on by one, modulo
 * the capacity. The original computes the entry from the old head before the division, and stores the remainder at +0x08. */
void *CRingBuffer_CEvn_Logic::TakeHeadEntry()
{
    const uint32_t oldHead = head;
    uint8_t *entry = reinterpret_cast<uint8_t *>(entries) + oldHead * 0x20; /* 0x20-byte entries */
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
    uint8_t *const entry = reinterpret_cast<uint8_t *>(entries) + tail * 0x20;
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
    uint8_t *const entry = reinterpret_cast<uint8_t *>(entries) + oldSaved * 0x20;
    savedHead = (oldSaved + 1) % capacity;
    return entry;
}

/* 0x4E4BB0 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CRingBuffer_CEvn_Logic_DestructorBody(CRingBuffer_CEvn_Logic *self)
{
    self->CRingBuffer_CEvn_Logic::~CRingBuffer_CEvn_Logic();
    S4R_NO_TAIL_JUMP();
}

/* 0x4E73B0 (thiscall, one stack argument; ret 4; returns this) */
void *CC_THISCALL S4R_CRingBuffer_CEvn_Logic_DeletingDestructor(CRingBuffer_CEvn_Logic *self, uint8_t flags)
{
    self->CRingBuffer_CEvn_Logic::~CRingBuffer_CEvn_Logic();
    if (flags & 1)
        game_delete(self);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return self;
}

void *CC_THISCALL S4R_CRingBuffer_CEvn_Logic_TakeHeadEntry(CRingBuffer_CEvn_Logic *self)
{
    void *r = self->CRingBuffer_CEvn_Logic::TakeHeadEntry();
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CRingBuffer_CEvn_Logic_HeadIsNotTail(const CRingBuffer_CEvn_Logic *self)
{
    const bool r = self->CRingBuffer_CEvn_Logic::HeadIsNotTail();
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CRingBuffer_CEvn_Logic_SaveHead(CRingBuffer_CEvn_Logic *self)
{
    self->CRingBuffer_CEvn_Logic::SaveHead();
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_CRingBuffer_CEvn_Logic_SavedHeadIsNotTail(const CRingBuffer_CEvn_Logic *self)
{
    const bool r = self->CRingBuffer_CEvn_Logic::SavedHeadIsNotTail();
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CRingBuffer_CEvn_Logic_PutTailEntry(CRingBuffer_CEvn_Logic *self, const void *source)
{
    const bool r = self->CRingBuffer_CEvn_Logic::PutTailEntry(source);
    S4R_NO_TAIL_JUMP();
    return r;
}

void *CC_THISCALL S4R_CRingBuffer_CEvn_Logic_TakeSavedEntry(CRingBuffer_CEvn_Logic *self)
{
    void *r = self->CRingBuffer_CEvn_Logic::TakeSavedEntry();
    S4R_NO_TAIL_JUMP();
    return r;
}
