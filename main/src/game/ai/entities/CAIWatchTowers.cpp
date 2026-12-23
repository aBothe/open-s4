/**
 * @file CAIWatchTowers.cpp
 * @brief CAIWatchTowers (namespace game::ai): the eight virtual slots (0x518180 to 0x518280).
 * @details
 *   The vtable is 0x5F7A48 (no base class).
 */

/*
 * CAIWatchTowers.cpp - the AI's watch towers (CAIWatchTowers.hpp). Rebuilt: the eight virtual slots.
 *
 * Helpers, kept as calls to the originals (thiscall unless noted):
 *   0x518000  update of one entry (ecx = entry); returns its flags (bit 1 of the result: the callback is due)
 *
 * Members rebuilt here as well (called by the slots above): AllocateIndex (0x518110), InUse (0x518150), NextUsed (0x5180C0),
 * ResetEntry (0x517FF0), SetEntry (0x517FD0) and Release (0x518120).
 */
#include "s4.h"
#include "game/ai/entities/CAIWatchTowers.hpp"

using game::ai::entities::CAIWatchTowers;

namespace {

#define FUN_00518000_Update    ((uint32_t (CC_THISCALL *)(void *entry))0x00518000)

/* the no-op callback (0x5182B0, ret 8): the value the callback holds after Init and ResetCallback */
const uint32_t kNoOpCallback = 0x005182B0;

/* entry i of the tower list: 8 bytes at +0x10 + 8 * i; its first dword is -1 when it is free */
uint8_t *EntryAt(CAIWatchTowers *self, uint32_t index)
{
    return self->entries + 8 * index;
}

} /* namespace */

namespace game::ai::entities {

/* 0x518180 (ret 0): slot 0, Init. Resets the entry array, then the flag, used, top and the cursor and counter. */
void CAIWatchTowers::Init()
{
    ResetEntry(this->entries);
    this->flag = 1;
    this->used = 0;
    this->top = 0;
    this->cursor = 0;
    this->counter = 0;
}

/* 0x5181B0 (ret 0): slot 1. Clears the flag when it is set. */
void CAIWatchTowers::ClearFlag()
{
    if (this->flag != 0)
        this->flag = 0;
}

/* 0x5182C0 (ret 4): slot 2. A non-zero argument clears the callback; zero sets the no-op. */
void CAIWatchTowers::SetCallbackSuppressed(uint32_t suppressed)
{
    this->callback = suppressed != 0 ? 0 : kNoOpCallback;
}

/* 0x5182F0 (ret 0): slot 3. Sets the callback to the no-op. */
void CAIWatchTowers::ResetCallback()
{
    this->callback = kNoOpCallback;
}

/* 0x5181C0 (ret 0xC): slot 4. Allocates a new top entry, sets it from the three arguments and returns its index. */
uint32_t CAIWatchTowers::Allocate(uint32_t a, uint32_t b, uint32_t c)
{
    const uint32_t index = AllocateIndex();
    SetEntry(EntryAt(this, index), a, b, c);
    return index;
}

/* 0x5181F0 (ret 4): slot 5. Releases the entry when the index is in use and the entry is not free.
   Not reproduced: the original's eax on return (the InUse result, 0 or 1, from the test in Release); the slot is void here. */
void CAIWatchTowers::Remove(uint32_t index)
{
    if (!InUse(index))
        return;
    if (*reinterpret_cast<const int32_t *>(EntryAt(this, index)) == -1)
        return;
    Release(index);
}

/* 0x517FF0 (thiscall: ecx = the entry; ret 0): the first dword of the entry becomes -1 (free). The original writes this one
   dword only; Init passes entry 0, so only that entry is marked. */
void CAIWatchTowers::ResetEntry(void *entry)
{
    *reinterpret_cast<int32_t *>(entry) = -1;
}

/* 0x517FD0 (thiscall: ecx = the entry; three stack arguments; ret 0xC): word 0 = a + (b << 16), word 4 = c << 24 (unsigned). */
void CAIWatchTowers::SetEntry(void *entry, uint32_t a, uint32_t b, uint32_t c)
{
    uint32_t *words = reinterpret_cast<uint32_t *>(entry);
    words[0] = a + (b << 16);
    words[1] = c << 24;
}

/* 0x518120 (thiscall, one stack argument; ret 4): when index is in use (InUse, 0x518150), the entry is reset and used goes
   down by one. eax is the InUse result on both paths, so the function returns it. */
bool CAIWatchTowers::Release(uint32_t index)
{
    const bool inUse = InUse(index);
    if (inUse) {
        ResetEntry(EntryAt(this, index));
        this->used -= 1;
    }
    return inUse;
}

/* 0x518220 (ret 0): slot 6, the time-sliced tick. The counter goes down by used; while it is below zero, it goes up by 15,
   the cursor moves to the next entry in use, that entry is updated, and the callback is called when its flags have bit 1. */
void CAIWatchTowers::Tick()
{
    this->counter -= this->used;
    if (this->counter >= 0)
        return;
    do {
        this->counter += 0xF;
        const uint32_t next = NextUsed(static_cast<uint32_t>(this->cursor));
        this->cursor = static_cast<int32_t>(next);
        const uint32_t flags = FUN_00518000_Update(EntryAt(this, next));
        if ((flags & 2) != 0) {
            /* the callback: stdcall, (index, flags) */
            reinterpret_cast<void (CC_STDCALL *)(uint32_t, uint32_t)>(this->callback)(next, flags);
        }
    } while (this->counter < 0);
}

/* 0x518280 (ret 0): slot 7. Updates every entry from 1 to top that is not free. */
void CAIWatchTowers::UpdateEntries()
{
    for (int32_t i = 1; i <= this->top; ++i) {
        uint8_t *entry = EntryAt(this, static_cast<uint32_t>(i));
        if (*reinterpret_cast<const int32_t *>(entry) != -1)
            FUN_00518000_Update(entry);
    }
}

/* 0x518110 (ret 0): AllocateIndex. Adds one to used and one to top; returns the new top (the index of the new entry). */
uint32_t CAIWatchTowers::AllocateIndex()
{
    this->used += 1;
    this->top += 1;
    return static_cast<uint32_t>(this->top);
}

/* 0x518150 (ret 4): InUse. True when index <= used. The original compares them unsigned (cmp used, index; sbb). */
bool CAIWatchTowers::InUse(uint32_t index)
{
    return static_cast<uint32_t>(this->used) >= index;
}

/* 0x5180C0 (ret 4): NextUsed. The first entry in use after from, scanning from+1 up to top (signed compares, as the original).
   If none, it scans again from entry 2 to top. Returns the index found, or 0.
   Bug of the original kept: the second scan starts at entry 2, so entry 1 is only reached by the first scan (from = 0). */
uint32_t CAIWatchTowers::NextUsed(uint32_t from)
{
    const int32_t last = this->top;
    int32_t i = static_cast<int32_t>(from);
    while (i < last) {
        ++i;
        if (*reinterpret_cast<const int32_t *>(EntryAt(this, static_cast<uint32_t>(i))) != -1)
            return static_cast<uint32_t>(i);
    }
    for (int32_t j = 2; j <= last; ++j) {
        if (*reinterpret_cast<const int32_t *>(EntryAt(this, static_cast<uint32_t>(j))) != -1)
            return static_cast<uint32_t>(j);
    }
    return 0;
}

} /* namespace game::ai::entities */

/* 0x518180: thunk to CAIWatchTowers::Init */
void CC_THISCALL S4R_CAIWatchTowers_Init(CAIWatchTowers *self)
{
    self->Init();
}

/* 0x5181B0: thunk to CAIWatchTowers::ClearFlag */
void CC_THISCALL S4R_CAIWatchTowers_ClearFlag(CAIWatchTowers *self)
{
    self->ClearFlag();
}

/* 0x5182C0: thunk to CAIWatchTowers::SetCallbackSuppressed */
void CC_THISCALL S4R_CAIWatchTowers_SetCallbackSuppressed(CAIWatchTowers *self, uint32_t suppressed)
{
    self->SetCallbackSuppressed(suppressed);
}

/* 0x5182F0: thunk to CAIWatchTowers::ResetCallback */
void CC_THISCALL S4R_CAIWatchTowers_ResetCallback(CAIWatchTowers *self)
{
    self->ResetCallback();
}

/* 0x5181C0: thunk to CAIWatchTowers::Allocate */
uint32_t CC_THISCALL S4R_CAIWatchTowers_Allocate(CAIWatchTowers *self, uint32_t a, uint32_t b, uint32_t c)
{
    return self->Allocate(a, b, c);
}

/* 0x5181F0: thunk to CAIWatchTowers::Remove */
void CC_THISCALL S4R_CAIWatchTowers_Remove(CAIWatchTowers *self, uint32_t index)
{
    self->Remove(index);
}

/* 0x518220: thunk to CAIWatchTowers::Tick */
void CC_THISCALL S4R_CAIWatchTowers_Tick(CAIWatchTowers *self)
{
    self->Tick();
}

/* 0x518280: thunk to CAIWatchTowers::UpdateEntries */
void CC_THISCALL S4R_CAIWatchTowers_UpdateEntries(CAIWatchTowers *self)
{
    self->UpdateEntries();
}

/* 0x518110: thunk to CAIWatchTowers::AllocateIndex */
uint32_t CC_THISCALL S4R_CAIWatchTowers_AllocateIndex(CAIWatchTowers *self)
{
    const uint32_t index = self->AllocateIndex();
    S4R_NO_TAIL_JUMP();
    return index;
}

/* 0x517FF0: thunk to CAIWatchTowers::ResetEntry (thiscall, ecx = the entry) */
void CC_THISCALL S4R_CAIWatchTowers_ResetEntry(void *entry)
{
    CAIWatchTowers::ResetEntry(entry);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump) */
}

/* 0x517FD0: thunk to CAIWatchTowers::SetEntry (thiscall, ecx = the entry, three arguments; ret 0xC) */
void CC_THISCALL S4R_CAIWatchTowers_SetEntry(void *entry, uint32_t a, uint32_t b, uint32_t c)
{
    CAIWatchTowers::SetEntry(entry, a, b, c);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0xC here (no tail jump) */
}

/* 0x518120: thunk to CAIWatchTowers::Release */
bool CC_THISCALL S4R_CAIWatchTowers_Release(CAIWatchTowers *self, uint32_t index)
{
    const bool released = self->Release(index);
    S4R_NO_TAIL_JUMP();
    return released;
}

/* 0x518150: thunk to CAIWatchTowers::InUse */
bool CC_THISCALL S4R_CAIWatchTowers_InUse(CAIWatchTowers *self, uint32_t index)
{
    const bool inUse = self->InUse(index);
    S4R_NO_TAIL_JUMP();
    return inUse;
}

/* 0x5180C0: thunk to CAIWatchTowers::NextUsed */
uint32_t CC_THISCALL S4R_CAIWatchTowers_NextUsed(CAIWatchTowers *self, uint32_t from)
{
    const uint32_t next = self->NextUsed(from);
    S4R_NO_TAIL_JUMP();
    return next;
}
