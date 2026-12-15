/**
 * @file CAIWatchTowers.cpp
 * @brief CAIWatchTowers (namespace game::ai): the eight virtual slots (0x518180 to 0x518280).
 */

/*
 * CAIWatchTowers.cpp - the AI's watch towers (CAIWatchTowers.hpp). Rebuilt: the eight virtual slots.
 *
 * Helpers, kept as calls to the originals (thiscall unless noted):
 *   0x517FF0  reset of the entry array (ecx = entries; no arguments)
 *   0x517FD0  set of one entry (ecx = entry; three stack arguments, ret 0xC)
 *   0x518110  allocate: +8 (used) and +0xC (top) each go up by one; returns the new top
 *   0x518120  release of one entry (one argument): resets it and takes one from used
 *   0x518150  the check of an index against used (one argument; 1 when index <= used)
 *   0x5180C0  the next entry in use from the given index (one argument)
 *   0x518000  update of one entry (ecx = entry); returns its flags (bit 1 of the result: the callback is due)
 */
#include "s4.h"
#include "game/ai/CAIWatchTowers.hpp"

using game::ai::CAIWatchTowers;

namespace {

#define FUN_00517FF0_Reset     ((void (CC_THISCALL *)(void *entries))0x00517FF0)
#define FUN_00517FD0_SetEntry  ((void (CC_THISCALL *)(void *entry, uint32_t a, uint32_t b, uint32_t c))0x00517FD0)
#define FUN_00518110_Allocate  ((uint32_t (CC_THISCALL *)(void *self))0x00518110)
#define FUN_00518120_Release   ((void (CC_THISCALL *)(void *self, uint32_t index))0x00518120)
#define FUN_00518150_InUse     ((bool (CC_THISCALL *)(void *self, uint32_t index))0x00518150)
#define FUN_005180C0_NextUsed  ((uint32_t (CC_THISCALL *)(void *self, uint32_t from))0x005180C0)
#define FUN_00518000_Update    ((uint32_t (CC_THISCALL *)(void *entry))0x00518000)

/* the no-op callback (0x5182B0, ret 8): the value the callback holds after Init and ResetCallback */
const uint32_t kNoOpCallback = 0x005182B0;

/* entry i of the tower list: 8 bytes at +0x10 + 8 * i; its first dword is -1 when it is free */
uint8_t *EntryAt(CAIWatchTowers *self, uint32_t index)
{
    return self->entries + 8 * index;
}

} /* namespace */

/* 0x518180 (ret 0): slot 0, Init. Resets the entry array, then the flag, used, top and the cursor and counter. */
void CC_THISCALL S4R_CAIWatchTowers_Init(CAIWatchTowers *self)
{
    FUN_00517FF0_Reset(self->entries);
    self->flag = 1;
    self->used = 0;
    self->top = 0;
    self->cursor = 0;
    self->counter = 0;
}

/* 0x5181B0 (ret 0): slot 1. Clears the flag when it is set. */
void CC_THISCALL S4R_CAIWatchTowers_ClearFlag(CAIWatchTowers *self)
{
    if (self->flag != 0)
        self->flag = 0;
}

/* 0x5182C0 (ret 4): slot 2. A non-zero argument clears the callback; zero sets the no-op. */
void CC_THISCALL S4R_CAIWatchTowers_SetCallbackSuppressed(CAIWatchTowers *self, uint32_t suppressed)
{
    self->callback = suppressed != 0 ? 0 : kNoOpCallback;
}

/* 0x5182F0 (ret 0): slot 3. Sets the callback to the no-op. */
void CC_THISCALL S4R_CAIWatchTowers_ResetCallback(CAIWatchTowers *self)
{
    self->callback = kNoOpCallback;
}

/* 0x5181C0 (ret 0xC): slot 4. Allocates a new top entry, sets it from the three arguments and returns its index. */
uint32_t CC_THISCALL S4R_CAIWatchTowers_Allocate(CAIWatchTowers *self, uint32_t a, uint32_t b, uint32_t c)
{
    const uint32_t index = FUN_00518110_Allocate(self);
    FUN_00517FD0_SetEntry(EntryAt(self, index), a, b, c);
    return index;
}

/* 0x5181F0 (ret 4): slot 5. Releases the entry when the index is in use and the entry is not free. */
void CC_THISCALL S4R_CAIWatchTowers_Remove(CAIWatchTowers *self, uint32_t index)
{
    if (!FUN_00518150_InUse(self, index))
        return;
    if (*reinterpret_cast<const int32_t *>(EntryAt(self, index)) == -1)
        return;
    FUN_00518120_Release(self, index);
}

/* 0x518220 (ret 0): slot 6, the time-sliced tick. The counter goes down by used; while it is below zero, it goes up by 15,
   the cursor moves to the next entry in use, that entry is updated, and the callback is called when its flags have bit 1. */
void CC_THISCALL S4R_CAIWatchTowers_Tick(CAIWatchTowers *self)
{
    self->counter -= self->used;
    if (self->counter >= 0)
        return;
    do {
        self->counter += 0xF;
        const uint32_t next = FUN_005180C0_NextUsed(self, static_cast<uint32_t>(self->cursor));
        self->cursor = static_cast<int32_t>(next);
        const uint32_t flags = FUN_00518000_Update(EntryAt(self, next));
        if ((flags & 2) != 0) {
            /* the callback: stdcall, (index, flags) */
            reinterpret_cast<void (CC_STDCALL *)(uint32_t, uint32_t)>(self->callback)(next, flags);
        }
    } while (self->counter < 0);
}

/* 0x518280 (ret 0): slot 7. Updates every entry from 1 to top that is not free. */
void CC_THISCALL S4R_CAIWatchTowers_UpdateEntries(CAIWatchTowers *self)
{
    for (int32_t i = 1; i <= self->top; ++i) {
        uint8_t *entry = EntryAt(self, static_cast<uint32_t>(i));
        if (*reinterpret_cast<const int32_t *>(entry) != -1)
            FUN_00518000_Update(entry);
    }
}
