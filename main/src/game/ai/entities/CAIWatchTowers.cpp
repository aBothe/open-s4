/**
 * @file CAIWatchTowers.cpp
 * @brief CAIWatchTowers (namespace game::ai): the eight virtual slots (0x518180 to 0x518280).
 * @details
 *   No base class. The vtable is the compiler's; the exe's 0x5F7A48 is no longer written.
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
#include "msvc6.h"
#include "game/movement/WalkTables.hpp"
#include "game/ai/entities/CAIWatchTowers.hpp"
#include "game/map/CellIndex.hpp"

using game::ai::entities::CAIWatchTowers;

namespace {

/* the DLL variable of the global watch-tower object (the exe's old place 0x807380 is a moved global): zero-filled, so no
   constructor runs at start-up; ConstructGlobal constructs it */
alignas(4) uint8_t kWatchTowersStorage[sizeof(CAIWatchTowers)] = {};

/* the entry update's offset table (0x518000, read from the exe with pefile at 0x5F8131 .. 0x5F817C): 19 (dx, dy) pairs of signed
   bytes, in order; the original reads them from the record at byte -1 (dx) and byte 0 (dy) of each four-byte step. */
const int8_t kUpdateOffsets[19][2] = {
    {0, 0}, {1, 0}, {1, 1}, {0, 1}, {-1, 0}, {-1, -1}, {0, -1}, {2, 0}, {2, 1}, {2, 2},
    {1, 2}, {0, 2}, {-1, 1}, {-2, 0}, {-2, -1}, {-2, -2}, {-1, -2}, {0, -2}, {1, -1},
};

/* the no-op callback (0x5182B0, ret 8): the value the callback holds after Init and ResetCallback */
/* a function: the address of ours is not a compile-time constant of type uint32_t */
uint32_t NoOpCallbackValue() { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&S4R_CAIWatchTowers_NoOpCallback)); }

/* entry i of the tower list; its first dword is -1 when it is free */
CAIWatchTowers::Entry *EntryAt(CAIWatchTowers *self, uint32_t index)
{
    return &self->entries[index];
}

} /* namespace */

namespace game::ai::entities {

/* the global object: the DLL variable above (not a function-local static) */
CAIWatchTowers &CAIWatchTowers::Instance()
{
    return *reinterpret_cast<CAIWatchTowers *>(kWatchTowersStorage);
}

/* 0x518160 (thiscall, no arguments; ret 0): the constructor body (see the header). The compiler stores the vtable pointer. */
CAIWatchTowers::CAIWatchTowers()
{
    flag = 0;
    callback = NoOpCallbackValue();
}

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
    this->callback = suppressed != 0 ? 0 : NoOpCallbackValue();
}

/* 0x5182F0 (ret 0): slot 3. Sets the callback to the no-op. */
void CAIWatchTowers::ResetCallback()
{
    this->callback = NoOpCallbackValue();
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
    static_cast<Entry *>(entry)->position = static_cast<uint32_t>(-1);
}

/* 0x517FD0 (thiscall: ecx = the entry; three stack arguments; ret 0xC): word 0 = a + (b << 16), word 4 = c << 24 (unsigned). */
void CAIWatchTowers::SetEntry(void *entry, uint32_t a, uint32_t b, uint32_t c)
{
    Entry *const tower = static_cast<Entry *>(entry);
    tower->position = a + (b << 16);
    tower->kindAndValue = c << 24;
}

/* 0x517FB0 (thiscall: ecx = the entry; one stack argument; ret 4): the second dword becomes (its top byte) | value. The value is
   not masked, so a negative value also sets the top byte (as the original's or does). */
void CAIWatchTowers::SetEntryValue(void *entry, uint32_t value)
{
    Entry *const tower = static_cast<Entry *>(entry);
    tower->kindAndValue = (tower->kindAndValue & 0xFF000000u) | value;
}

/* 0x518000 (thiscall: ecx = the entry, no stack arguments; ret 0; eax = the flags). The position x is the low word of the first
   dword. For each of the 19 offsets (dx, dy) the candidate (dx * 16 + x, dy * 16 + x) is taken when both are below the grid
   stride (0x7D8948, unsigned compares); the cell is (dx * 16 + x) >> 4 + 64 * ((dy * 16 + x) >> 4). The sum adds
   W[9 * cell] - W[9 * cell + kind] over the taken cells, where W is the word table at 0x820324 and kind is the top byte of the
   second dword. The entry's second dword low 24 bits then receive the sum (SetEntryValue). The flags: bit 1 when the sum differs
   from the low 24 bits of the second dword, bit 0 when the sum is above zero. Kept as in the listing: both candidate coordinates
   use the same x (the low word), so the y of the entry is not read here. */
uint32_t CAIWatchTowers::UpdateEntry(void *entry)
{
    const Entry *const tower = static_cast<const Entry *>(entry);
    const int32_t x = static_cast<int32_t>(tower->position & 0xFFFFu);
    const uint32_t second = tower->kindAndValue;
    const uint32_t kind = second >> 24;
    const uint32_t stride = static_cast<uint32_t>(game::map::CellStride());

    int32_t sum = 0;
    for (const auto &offset : kUpdateOffsets) {
        const int32_t dy = offset[1];
        const int32_t dx = offset[0];
        const int32_t candY = dy * 16 + x;
        const int32_t candX = dx * 16 + x;
        if (static_cast<uint32_t>(candY) < stride && static_cast<uint32_t>(candX) < stride) {
            const uint32_t cell = static_cast<uint32_t>((candX >> 4) + ((candY >> 4) << 6));
            const int32_t atKind = static_cast<int32_t>(static_cast<uint16_t>(game::movement::WalkTables::CellShorts()[cell * 9u + kind]));
            const int32_t atBase = static_cast<int32_t>(static_cast<uint16_t>(game::movement::WalkTables::CellShorts()[cell * 9u]));
            sum += atBase - atKind;
        }
    }

    const uint32_t low24 = second & 0x00FFFFFFu;
    const uint32_t flags = (static_cast<uint32_t>(sum) != low24 ? 2u : 0u) | (sum > 0 ? 1u : 0u);
    SetEntryValue(entry, static_cast<uint32_t>(sum));
    return flags;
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
        const uint32_t flags = UpdateEntry(EntryAt(this, next));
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
        Entry *entry = EntryAt(this, static_cast<uint32_t>(i));
        if (static_cast<int32_t>(entry->position) != -1)
            UpdateEntry(entry);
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
        if (static_cast<int32_t>(EntryAt(this, static_cast<uint32_t>(i))->position) != -1)
            return static_cast<uint32_t>(i);
    }
    for (int32_t j = 2; j <= last; ++j) {
        if (static_cast<int32_t>(EntryAt(this, static_cast<uint32_t>(j))->position) != -1)
            return static_cast<uint32_t>(j);
    }
    return 0;
}

/* 0x5182B0 (stdcall, two stack arguments: index, flags; ret 8): the no-op callback. The original does nothing. */
void CAIWatchTowers::NoOpCallback(uint32_t, uint32_t)
{
}

} /* namespace game::ai::entities */

/* 0x518180: thunk to CAIWatchTowers::Init (qualified: a direct call, not through the vtable) */
void CC_THISCALL S4R_CAIWatchTowers_Init(CAIWatchTowers *self)
{
    self->CAIWatchTowers::Init();
}

/* 0x5181B0: thunk to CAIWatchTowers::ClearFlag */
void CC_THISCALL S4R_CAIWatchTowers_ClearFlag(CAIWatchTowers *self)
{
    self->CAIWatchTowers::ClearFlag();
}

/* 0x5182C0: thunk to CAIWatchTowers::SetCallbackSuppressed */
void CC_THISCALL S4R_CAIWatchTowers_SetCallbackSuppressed(CAIWatchTowers *self, uint32_t suppressed)
{
    self->CAIWatchTowers::SetCallbackSuppressed(suppressed);
}

/* 0x5182F0: thunk to CAIWatchTowers::ResetCallback */
void CC_THISCALL S4R_CAIWatchTowers_ResetCallback(CAIWatchTowers *self)
{
    self->CAIWatchTowers::ResetCallback();
}

/* 0x5181C0: thunk to CAIWatchTowers::Allocate */
uint32_t CC_THISCALL S4R_CAIWatchTowers_Allocate(CAIWatchTowers *self, uint32_t a, uint32_t b, uint32_t c)
{
    return self->CAIWatchTowers::Allocate(a, b, c);
}

/* 0x5181F0: thunk to CAIWatchTowers::Remove */
void CC_THISCALL S4R_CAIWatchTowers_Remove(CAIWatchTowers *self, uint32_t index)
{
    self->CAIWatchTowers::Remove(index);
}

/* 0x518220: thunk to CAIWatchTowers::Tick */
void CC_THISCALL S4R_CAIWatchTowers_Tick(CAIWatchTowers *self)
{
    self->CAIWatchTowers::Tick();
}

/* 0x518280: thunk to CAIWatchTowers::UpdateEntries */
void CC_THISCALL S4R_CAIWatchTowers_UpdateEntries(CAIWatchTowers *self)
{
    self->CAIWatchTowers::UpdateEntries();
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

/* 0x518000: thunk to CAIWatchTowers::UpdateEntry (thiscall, no stack arguments; ret 0; eax = the flags) */
uint32_t CC_THISCALL S4R_CAIWatchTowers_UpdateEntry(void *entry)
{
    const uint32_t flags = CAIWatchTowers::UpdateEntry(entry);
    S4R_NO_TAIL_JUMP();
    return flags;
}

/* 0x517FB0: thunk to CAIWatchTowers::SetEntryValue (thiscall, one stack argument; ret 4) */
void CC_THISCALL S4R_CAIWatchTowers_SetEntryValue(void *entry, uint32_t value)
{
    CAIWatchTowers::SetEntryValue(entry, value);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 here (no tail jump) */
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

/* 0x518160 (thiscall, no arguments; ret 0; eax = this): the constructor, placed at self */
game::ai::entities::CAIWatchTowers *CC_THISCALL S4R_CAIWatchTowers_ConstructInPlace(game::ai::entities::CAIWatchTowers *self)
{
    game::ai::entities::CAIWatchTowers *const result = new (self) game::ai::entities::CAIWatchTowers();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x518310 (cdecl, no arguments; ret 0; eax = the object): constructs the global object (Instance) */
game::ai::entities::CAIWatchTowers *game::ai::entities::CAIWatchTowers::ConstructGlobal()
{
    return new (&Instance()) CAIWatchTowers();
}

game::ai::entities::CAIWatchTowers *CC_CDECL S4R_CAIWatchTowers_ConstructGlobal()
{
    game::ai::entities::CAIWatchTowers *const result = game::ai::entities::CAIWatchTowers::ConstructGlobal();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5182B0: the no-op callback (stdcall, two stack arguments; ret 8) */
void CC_STDCALL S4R_CAIWatchTowers_NoOpCallback(uint32_t index, uint32_t flags)
{
    game::ai::entities::CAIWatchTowers::NoOpCallback(index, flags);
    S4R_NO_TAIL_JUMP();
}
