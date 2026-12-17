/**
 * @file CEffects.cpp
 * @brief CEffects (RTTI, vtable 0x5D6F74): the table accessors at 0x4A3B40 and the other entries not yet rebuilt
 */

#include "s4.h"
#include "game/CEffects.hpp"
#include "game/map/Landscape.hpp"
#include "engine/IGfxEngine.hpp"
#include "resources/CGfxManager.hpp"
#include "resources/CSoundManager.hpp"

/* 0x4A3B40 (thiscall, one argument, ret 4): the int32 at this + index * 4 + 0x441B8 */
int32_t CEffects::ReadTable441B8(int32_t index)
{
    return *reinterpret_cast<const int32_t *>(reinterpret_cast<const char *>(this) + static_cast<uintptr_t>(static_cast<uint32_t>(index)) * 4 + 0x441B8);
}

/* 0x4A3D50 (thiscall, one argument, ret 4): the int32 at this + index * 4 + 0x401B0 */
int32_t CEffects::ReadTable401B0(int32_t index)
{
    return *reinterpret_cast<const int32_t *>(reinterpret_cast<const char *>(this) + static_cast<uintptr_t>(static_cast<uint32_t>(index)) * 4 + 0x401B0);
}

/* 0x4A3D30 (thiscall, two arguments, ret 8; vtable slot 19): stores value at this + index * 4 + 0x401B0 */
void CEffects::WriteTable401B0(int32_t index, int32_t value)
{
    *reinterpret_cast<int32_t *>(reinterpret_cast<char *>(this) + static_cast<uintptr_t>(static_cast<uint32_t>(index)) * 4 + 0x401B0) = value;
}

/* 0x4A3590 (thiscall, one argument, ret 4): see the header for the entry and grid layout */
void CEffects::LinkEntry(int32_t index)
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    uint8_t *const entry = base + 0x41B0 + static_cast<uintptr_t>(static_cast<uint32_t>(index)) * 60;
    if (entry[0] == 0) {
        entry[0] = 1;
        *reinterpret_cast<uint32_t *>(entry + 0x34) = GAME_VAR(uint32_t, 0x00650074);
    }
    const int32_t x = *reinterpret_cast<const int32_t *>(entry + 0x10);
    const int32_t y = *reinterpret_cast<const int32_t *>(entry + 0x14);
    const uintptr_t cell = static_cast<uintptr_t>(static_cast<uint32_t>(((y >> 4) << 6) + (x >> 4)));
    uint16_t *const grid = reinterpret_cast<uint16_t *>(base + 0x20B0);
    const uint16_t oldHead = grid[cell];
    grid[cell] = static_cast<uint16_t>(index);
    *reinterpret_cast<uint16_t *>(entry + 0x38) = 0;
    *reinterpret_cast<uint16_t *>(entry + 0x3A) = oldHead;
    if (oldHead != 0) {
        uint8_t *const oldEntry = base + 0x41B0 + static_cast<uintptr_t>(oldHead) * 60;
        *reinterpret_cast<uint16_t *>(oldEntry + 0x38) = static_cast<uint16_t>(index);
    }
}

int32_t CC_THISCALL S4R_CEffects_ReadTable441B8(CEffects *self, int32_t index)
{
    const int32_t result = self->ReadTable441B8(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CEffects_ReadTable401B0(CEffects *self, int32_t index)
{
    const int32_t result = self->ReadTable401B0(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CEffects_WriteTable401B0(CEffects *self, int32_t index, int32_t value)
{
    self->WriteTable401B0(index, value);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A3CB0 (thiscall, one argument, ret 4): see the header; the entry is 60 bytes at this + 0x41B0 */
uint8_t CEffects::GetEntryByte5(int32_t index)
{
    const uint32_t i = static_cast<uint32_t>(index);
    if (i == 0 || i >= 0x1000)
        return 0;
    const uint8_t *const entry = reinterpret_cast<const uint8_t *>(this) + 0x41B0 + static_cast<uintptr_t>(i) * 60;
    if (entry[0] != 8)
        return 0;
    return entry[5];
}

/* 0x4A3C10 (thiscall, two arguments, ret 8): see the header */
void CEffects::SetEntryField30(int32_t index, int32_t value)
{
    const uint32_t i = static_cast<uint32_t>(index);
    if (i == 0 || i >= 0x1000)
        return;
    uint8_t *const entry = reinterpret_cast<uint8_t *>(this) + 0x41B0 + static_cast<uintptr_t>(i) * 60;
    if (entry[0] != 8)
        return;
    int32_t clamped = value;
    if (clamped < 10)
        clamped = 10;
    else if (clamped > 500)
        clamped = 500;
    *reinterpret_cast<int32_t *>(entry + 0x30) = clamped;
}

uint8_t CC_THISCALL S4R_CEffects_GetEntryByte5(CEffects *self, int32_t index)
{
    const uint8_t result = self->GetEntryByte5(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CEffects_SetEntryField30(CEffects *self, int32_t index, int32_t value)
{
    self->SetEntryField30(index, value);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A3CE0 (thiscall, two arguments, ret 8): see the header */
void CEffects::SetEntryByte5Modulo(int32_t index, int32_t value)
{
    const uint32_t i = static_cast<uint32_t>(index);
    if (i == 0 || i >= 0x1000)
        return;
    uint8_t *const entry = reinterpret_cast<uint8_t *>(this) + 0x41B0 + static_cast<uintptr_t>(i) * 60;
    if (entry[0] != 8 || entry[4] <= 1)
        return;
    if (value < 0)
        return;
    entry[5] = static_cast<uint8_t>(value % static_cast<int32_t>(entry[4]));
}

void CC_THISCALL S4R_CEffects_SetEntryByte5Modulo(CEffects *self, int32_t index, int32_t value)
{
    self->SetEntryByte5Modulo(index, value);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_LinkEntry(CEffects *self, int32_t index)
{
    self->LinkEntry(index);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A3600 (thiscall, one argument, ret 4): see the header for the entry and grid layout */
void CEffects::UnlinkEntry(int32_t index)
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    uint8_t *const entry = base + 0x41B0 + static_cast<uintptr_t>(static_cast<uint32_t>(index)) * 60;
    const uint16_t prev = *reinterpret_cast<const uint16_t *>(entry + 0x38);
    const uint16_t next = *reinterpret_cast<const uint16_t *>(entry + 0x3A);
    if (prev != 0) {
        uint8_t *const prevEntry = base + 0x41B0 + static_cast<uintptr_t>(prev) * 60;
        *reinterpret_cast<uint16_t *>(prevEntry + 0x3A) = next;
    } else {
        const int32_t x = *reinterpret_cast<const int32_t *>(entry + 0x10);
        const int32_t y = *reinterpret_cast<const int32_t *>(entry + 0x14);
        const uintptr_t cell = static_cast<uintptr_t>(static_cast<uint32_t>(((y >> 4) << 6) + (x >> 4)));
        reinterpret_cast<uint16_t *>(base + 0x20B0)[cell] = next;
    }
    if (next != 0) {
        uint8_t *const nextEntry = base + 0x41B0 + static_cast<uintptr_t>(next) * 60;
        *reinterpret_cast<uint16_t *>(nextEntry + 0x38) = prev;
    }
    *reinterpret_cast<uint16_t *>(entry + 0x38) = 0;
    *reinterpret_cast<uint16_t *>(entry + 0x3A) = 0;
}

/* vtable slot 3 (0x4A33A0, thiscall, no arguments, ret 0): see the header */
void CEffects::ReleaseMember()
{
    if (this == nullptr)
        return;
    void *const member = reinterpret_cast<uint8_t *>(this) + 8;
    typedef void(CC_THISCALL * DeleteFn)(void *, uint32_t);
    reinterpret_cast<DeleteFn>(VFUNC(member, 0))(member, 1);
}

void CC_THISCALL S4R_CEffects_ReleaseMember(CEffects *self)
{
    self->ReleaseMember();
    S4R_NO_TAIL_JUMP();
}

/* 0x4A3540 (thiscall, one argument, ret 4): see the header for the free list */
void CEffects::FreeEntry(int32_t index)
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    uint8_t *const entry = base + 0x41B0 + static_cast<uintptr_t>(static_cast<uint32_t>(index)) * 60;
    entry[0] = 0;
    const uint16_t head = *reinterpret_cast<const uint16_t *>(base + 0x4226);
    *reinterpret_cast<uint16_t *>(base + 0x4226) = static_cast<uint16_t>(index);
    *reinterpret_cast<uint16_t *>(entry + 0x3A) = head;
    *reinterpret_cast<uint16_t *>(entry + 0x38) = 1;
    if (head != 0) {
        uint8_t *const headEntry = base + 0x41B0 + static_cast<uintptr_t>(head) * 60;
        *reinterpret_cast<uint16_t *>(headEntry + 0x38) = static_cast<uint16_t>(index);
    }
}

/* vtable slot 9 (0x4A39E0, thiscall, one argument, ret 4): see the header */
void CEffects::ReleaseEntry(int32_t index)
{
    const uint32_t idx = static_cast<uint32_t>(index);
    if (idx == 0 || idx >= 0x1000)
        return;
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    uint8_t *const entry = base + 0x41B0 + static_cast<uintptr_t>(idx) * 60;
    const uint8_t kind = entry[0];
    if (kind == 0)
        return;
    if (kind == 8) {
        const uint32_t id = entry[1];
        if (id < 0x74) {
            int32_t *const counter = reinterpret_cast<int32_t *>(base + 0x441B8 + static_cast<uintptr_t>(id) * 4);
            if (*counter > 0)
                *counter -= 1;
        }
    }
    UnlinkEntry(index);
    FreeEntry(index);
}

void CC_THISCALL S4R_CEffects_FreeEntry(CEffects *self, int32_t index)
{
    self->FreeEntry(index);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_ReleaseEntry(CEffects *self, int32_t index)
{
    self->ReleaseEntry(index);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_UnlinkEntry(CEffects *self, int32_t index)
{
    self->UnlinkEntry(index);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A3C60 (thiscall, four stack arguments, ret 0x10; eax result; the name is a guess). A zero index returns 0 at once. Else the
   entry is unlinked (UnlinkEntry), filled by the original 0x4A27A0 (thiscall with the entry as this, the index and the next two
   arguments, ret 0xC; rebuilt as Entry::SetTarget, reached through its address) and linked again (LinkEntry). The fourth argument is never read. */
int32_t CEffects::RefillEntry(int32_t index, int32_t a2, int32_t a3, int32_t a4)
{
    (void)a4;
    if (index == 0) {
        return 0;
    }
    UnlinkEntry(index);
    uint8_t *const entry = reinterpret_cast<uint8_t *>(this) + 0x41B0 + static_cast<uintptr_t>(static_cast<uint32_t>(index)) * 60;
    const int32_t result = reinterpret_cast<int32_t(CC_THISCALL *)(void *, int32_t, int32_t, int32_t)>(0x004A27A0u)(entry, index, a2, a3);
    LinkEntry(index);
    return result;
}

int32_t CC_THISCALL S4R_CEffects_RefillEntry(CEffects *self, int32_t index, int32_t a2, int32_t a3, int32_t a4)
{
    const int32_t result = self->RefillEntry(index, a2, a3, a4);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4A3D60 (thiscall, three stack arguments, ret 0xC; eax result; the name is a guess). Index 0 or >= 0x1000 gives 0, and so
   does an entry whose kind byte is 0 or 0xB. Else the free-list head (the word at +0x4226) is taken out (UnlinkEntry), filled
   by the original 0x4A2DF0 (thiscall, ret 0x10; not rebuilt) with the head's entry as this and (arg1, index, the entry of
   index, arg3), and linked again (LinkEntry). Returns the head, or 0 when the list is empty. */
int32_t CEffects::FillFromFreeHead(uint32_t arg1, uint32_t index, uint32_t arg3)
{
    if (index == 0 || index >= 0x1000)
        return 0;
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    uint8_t *const source = base + 0x41B0 + static_cast<uintptr_t>(index) * 60;
    const uint8_t kind = source[0];
    if (kind == 0 || kind == 0xB)
        return 0;
    const uint32_t head = *reinterpret_cast<const uint16_t *>(base + 0x4226);
    if (head == 0)
        return 0;
    UnlinkEntry(static_cast<int32_t>(head));
    uint8_t *const headEntry = base + 0x41B0 + static_cast<uintptr_t>(head) * 60;
    using FillFn = void(CC_THISCALL *)(void *, uint32_t, uint32_t, void *, uint32_t);
    reinterpret_cast<FillFn>(0x004A2DF0u)(headEntry, arg1, index, source, arg3);
    LinkEntry(static_cast<int32_t>(head));
    return static_cast<int32_t>(head);
}

/* 0x4A3DE0 (thiscall, three stack arguments, ret 0xC): for an index in 1..0xFFF whose entry has kind 0xB, stores a2 at +0x20 and
   a3 at +0x24 of the entry. Otherwise nothing happens. */
void CEffects::SetEntryPair20(uint32_t index, int32_t a2, int32_t a3)
{
    if (index == 0 || index >= 0x1000)
        return;
    uint8_t *const entry = reinterpret_cast<uint8_t *>(this) + 0x41B0 + static_cast<uintptr_t>(index) * 60;
    if (entry[0] != 0xB)
        return;
    *reinterpret_cast<int32_t *>(entry + 0x20) = a2;
    *reinterpret_cast<int32_t *>(entry + 0x24) = a3;
}

void CC_THISCALL S4R_CEffects_SetEntryPair20(CEffects *self, uint32_t index, int32_t a2, int32_t a3)
{
    self->SetEntryPair20(index, a2, a3);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A3EA0 (thiscall, one stack argument, ret 4): for an index in 1..0xFFF whose entry has kind 0xB, returns 1 when its byte
   +0x18 was nonzero and clears that byte; otherwise returns 0 and changes nothing. */
uint8_t CEffects::TakeEntryFlag18(uint32_t index)
{
    if (index == 0 || index >= 0x1000)
        return 0;
    uint8_t *const entry = reinterpret_cast<uint8_t *>(this) + 0x41B0 + static_cast<uintptr_t>(index) * 60;
    if (entry[0] != 0xB)
        return 0;
    const uint8_t was = entry[0x18];
    entry[0x18] = 0;
    return was != 0 ? 1 : 0;
}

uint8_t CC_THISCALL S4R_CEffects_TakeEntryFlag18(CEffects *self, uint32_t index)
{
    const uint8_t result = self->TakeEntryFlag18(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4A3690 (thiscall, no arguments, ret): the sweep of the entry table. The dword at +0x441B0 is 0 and +0x441B4 the tick (the
   dword at +0x20 of the object at 0xA32A04); the free-list head word at +0x4226 is 0. Then for each index from 2 to 0xFFF: an
   entry whose kind byte (+0) is not 0 is kept while its tick (tick minus +8) is below its span (+0xC), otherwise it is unlinked
   (UnlinkEntry). Every entry that is free (or was just unlinked) is cleared and chained after the previous free entry: +0x38
   takes the previous index, the previous entry's +0x3A takes this index (index 1's +0x3A is the head word at +0x4226). */
void CEffects::SweepEntries()
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    const int32_t tick = *reinterpret_cast<const int32_t *>(GAME_VAR(uint8_t *, 0x00A32A04) + 0x20);
    *reinterpret_cast<int32_t *>(base + 0x441B0) = 0;
    *reinterpret_cast<int32_t *>(base + 0x441B4) = tick;
    *reinterpret_cast<uint16_t *>(base + 0x4226) = 0;
    uint32_t prev = 1;
    for (uint32_t index = 2; index < 0x1000; ++index) {
        uint8_t *const entry = base + 0x41B0 + index * 60;
        if (entry[0] != 0) {
            const int32_t elapsed = tick - *reinterpret_cast<const int32_t *>(entry + 8);
            if (elapsed < *reinterpret_cast<const int32_t *>(entry + 0xC))
                continue;
            UnlinkEntry(static_cast<int32_t>(index));
        }
        for (uint32_t k = 0; k < 60; ++k)
            entry[k] = 0;
        *reinterpret_cast<uint16_t *>(entry + 0x38) = static_cast<uint16_t>(prev);
        *reinterpret_cast<uint16_t *>(base + 0x41B0 + prev * 60 + 0x3A) = static_cast<uint16_t>(index);
        prev = index;
    }
}

void CC_THISCALL S4R_CEffects_SweepEntries(CEffects *self)
{
    self->SweepEntries();
    S4R_NO_TAIL_JUMP();
}

/* 0x4A3E20 (thiscall, one stack argument, ret 4; no result): for an index in 1..0xFFF whose entry has kind 0xB and whose partner
   (the dword at +0x30) is in 1..0xFFF with a kind other than 0 and 0xB, the entry is unlinked, filled from the partner's entry by
   0x4A2DB0 (thiscall, one argument, ret 4; not rebuilt) and linked again. */
void CEffects::RefillFromPartner(uint32_t index)
{
    if (index == 0 || index >= 0x1000)
        return;
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    uint8_t *const entry = base + 0x41B0 + static_cast<uintptr_t>(index) * 60;
    if (entry[0] != 0xB)
        return;
    const uint32_t partner = *reinterpret_cast<const uint32_t *>(entry + 0x30);
    if (partner == 0 || partner >= 0x1000)
        return;
    uint8_t *const partnerEntry = base + 0x41B0 + static_cast<uintptr_t>(partner) * 60;
    if (partnerEntry[0] == 0 || partnerEntry[0] == 0xB)
        return;
    UnlinkEntry(static_cast<int32_t>(index));
    reinterpret_cast<void(CC_THISCALL *)(void *, void *)>(0x004A2DB0u)(entry, partnerEntry);
    LinkEntry(static_cast<int32_t>(index));
}

void CC_THISCALL S4R_CEffects_RefillFromPartner(CEffects *self, uint32_t index)
{
    self->RefillFromPartner(index);
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_CEffects_FillFromFreeHead(CEffects *self, uint32_t arg1, uint32_t index, uint32_t arg3)
{
    const int32_t result = self->FillFromFreeHead(arg1, index, arg3);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4A3800 (thiscall, six stack arguments, ret 0x18; eax result; vtable slot 6; the name is a guess). With an empty free list
   (the word at +0x4226 is 0) the result is arg4. Else the head is taken out (UnlinkEntry), filled by the original 0x4A22C0
   (thiscall, six stack arguments, ret 0x18; not rebuilt) with the head's entry as this and (arg1..arg6), and linked again
   (LinkEntry). The result is the head's span (the dword at +0xC) plus arg4. */
int32_t CEffects::FillFreeHeadSpan(uint32_t arg1, uint32_t arg2, uint32_t arg3, uint32_t arg4, uint32_t arg5, uint32_t arg6)
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    const uint32_t head = *reinterpret_cast<const uint16_t *>(base + 0x4226);
    if (head == 0)
        return static_cast<int32_t>(arg4);
    UnlinkEntry(static_cast<int32_t>(head));
    uint8_t *const headEntry = base + 0x41B0 + static_cast<uintptr_t>(head) * 60;
    using FillFn = void(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
    reinterpret_cast<FillFn>(0x004A22C0u)(headEntry, arg1, arg2, arg3, arg4, arg5, arg6);
    LinkEntry(static_cast<int32_t>(head));
    const int32_t span = *reinterpret_cast<const int32_t *>(headEntry + 0xC);
    return static_cast<int32_t>(static_cast<uint32_t>(span) + arg4);
}

int32_t CC_THISCALL S4R_CEffects_FillFreeHeadSpan(CEffects *self, uint32_t arg1, uint32_t arg2, uint32_t arg3, uint32_t arg4, uint32_t arg5, uint32_t arg6)
{
    const int32_t result = self->FillFreeHeadSpan(arg1, arg2, arg3, arg4, arg5, arg6);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4A3EE0 (thiscall, no arguments, ret; the name is a guess): walks the grid cells from the cursor (the dword at +0x441B0: x in
   the low word, y in the high word). With s the map size in cells shifted right by 4 (Landscape::Size() >> 4, the grid's block
   count) the walk takes (s * s + 31) / 32 steps. Each step
   visits the cell (x, y) of the grid (word table +0x20B0, index y * 64 + x): x is advanced after the visit, and wraps to 0 when it
   reaches s with y advancing (y wraps to 0 at s). Each entry in the cell's chain (through +0x3A) whose time (the dword at +0x20 of
   this, minus the dword at entry + 8) is at or past its span (+0xC) is unlinked and freed (FreeEntry); the others stay. The cursor
   is stored at the end as (y << 16) + x. */
void CEffects::SweepCellsFromCursor()
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    const int32_t size = game::map::Landscape::Get().Size() >> 4; /* the grid is in blocks of 16 cells (see LinkEntry) */
    const uint32_t tick = *reinterpret_cast<const uint32_t *>(base + 0x20);
    const uint32_t cursor = *reinterpret_cast<const uint32_t *>(base + 0x441B0);
    int32_t x = static_cast<int32_t>(cursor & 0xFFFF);
    int32_t y = static_cast<int32_t>(cursor) >> 16;
    const int32_t steps = (size * size + 31) / 32;
    for (int32_t step = 0; step < steps; ++step) {
        if (x >= size) {
            x = 0;
            ++y;
        }
        if (y >= size)
            y = 0;
        uint32_t head = *reinterpret_cast<const uint16_t *>(base + 0x20B0 + (static_cast<uintptr_t>(y) * 64 + static_cast<uintptr_t>(x)) * 2);
        while (head != 0) {
            uint8_t *const entry = base + 0x41B0 + static_cast<uintptr_t>(head) * 60;
            const uint32_t next = *reinterpret_cast<const uint16_t *>(entry + 0x3A);
            const int32_t elapsed = static_cast<int32_t>(tick - *reinterpret_cast<const uint32_t *>(entry + 8));
            if (elapsed >= *reinterpret_cast<const int32_t *>(entry + 0xC)) {
                UnlinkEntry(static_cast<int32_t>(head));
                FreeEntry(static_cast<int32_t>(head));
            }
            head = next;
        }
        ++x;
    }
    *reinterpret_cast<uint32_t *>(base + 0x441B0) = (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
}

void CC_THISCALL S4R_CEffects_SweepCellsFromCursor(CEffects *self)
{
    self->SweepCellsFromCursor();
    S4R_NO_TAIL_JUMP();
}

/* 0x4A2DB0 (thiscall, one argument, ret 4): see the header for the fields */
void CEffects::Entry::CopyFrom(const Entry *src)
{
    uint8_t *const e = reinterpret_cast<uint8_t *>(this);
    const uint8_t *const s = reinterpret_cast<const uint8_t *>(src);
    if (e[4] > 1)
        e[5] = static_cast<uint8_t>(s[5] % e[4]);
    *reinterpret_cast<int32_t *>(e + 0x10) = *reinterpret_cast<const int32_t *>(s + 0x10);
    int32_t y = *reinterpret_cast<const int32_t *>(s + 0x14);
    if (y < 0x400)
        ++y;
    *reinterpret_cast<int32_t *>(e + 0x14) = y;
}

void CC_THISCALL S4R_CEffects_Entry_CopyFrom(CEffects::Entry *self, const CEffects::Entry *src)
{
    self->CopyFrom(src);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A2990 (fastcall: the entry in ecx, the output object in edx, one stack argument, ret 4): the remainder of the argument
   divided by the entry's byte +6 is the frame of GfxGetResourceImage (0x586770; the manager at 0xA32A1C; the entry's byte +1 is
   the resource id; direction 0) into the output. Then the output's byte +0x2C8 is 0x80 and its dwords +0x2B8 and +0x2BC are the
   entry's +0x18 and +0x1C. */
void CEffects::Entry::FillImageFrame(void *out, uint32_t arg) const
{
    const uint8_t *const e = reinterpret_cast<const uint8_t *>(this);
    uint8_t *const o = reinterpret_cast<uint8_t *>(out);
    const uint32_t frame = arg % e[6];
    S4R_GfxGetResourceImage(static_cast<resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C)),
        reinterpret_cast<uintptr_t *>(out), e[1], 0, frame);
    o[0x2C8] = 0x80;
    *reinterpret_cast<int32_t *>(o + 0x2B8) = *reinterpret_cast<const int32_t *>(e + 0x18);
    *reinterpret_cast<int32_t *>(o + 0x2BC) = *reinterpret_cast<const int32_t *>(e + 0x1C);
}

void CC_FASTCALL S4R_CEffects_Entry_FillImageFrame(CEffects::Entry *self, void *out, uint32_t arg)
{
    self->FillImageFrame(out, arg);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A2DF0 (thiscall, four stack arguments, ret 0x10): fills the entry from the source entry for the resource id (the first
   argument): +1 the id's low byte, +2 and +3 zero, +4 the source's byte +4 when the flag (the fourth argument's bit 0) is set,
   else 1, +5 zero, +6 the frame count of GfxResourceFrames for the id (0 becomes 1), +7 zero, +8 and +0xC copied from the
   source, +0x18 zero, +0x20 and +0x24 zero, +0x30 the second argument (the index); the kind byte (+0) becomes 0xB, +0x34 takes
   the dword at 0x65009C (no symbol yet), and CopyFrom (0x4A2DB0) then copies the source's +0x10 and +0x14. */
namespace {
const uint32_t kEffectsFillStampAddr = 0x0065009Cu; /* dword stored at +0x34 by Entry::FillFromSource; no symbol yet */
}

void CEffects::Entry::FillFromSource(uint32_t id, uint32_t index, const Entry *src, uint32_t flag)
{
    uint8_t *const e = reinterpret_cast<uint8_t *>(this);
    const uint8_t *const s = reinterpret_cast<const uint8_t *>(src);
    e[1] = static_cast<uint8_t>(id);
    e[2] = 0;
    e[3] = 0;
    e[4] = (flag & 1) != 0 ? s[4] : 1;
    e[5] = 0;
    uint32_t frames = S4R_GfxResourceFrames(static_cast<resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C)), id) & 0xFF;
    if (frames == 0)
        frames = 1;
    e[6] = static_cast<uint8_t>(frames);
    e[7] = 0;
    *reinterpret_cast<uint32_t *>(e + 8) = *reinterpret_cast<const uint32_t *>(s + 8);
    *reinterpret_cast<uint32_t *>(e + 0xC) = *reinterpret_cast<const uint32_t *>(s + 0xC);
    e[0x18] = 0;
    *reinterpret_cast<uint32_t *>(e + 0x20) = 0;
    *reinterpret_cast<uint32_t *>(e + 0x24) = 0;
    *reinterpret_cast<uint32_t *>(e + 0x30) = index;
    e[0] = 0xB;
    *reinterpret_cast<uint32_t *>(e + 0x34) = *reinterpret_cast<const uint32_t *>(kEffectsFillStampAddr);
    CopyFrom(src);
}

void CC_THISCALL S4R_CEffects_Entry_FillFromSource(CEffects::Entry *self, uint32_t id, uint32_t index, const CEffects::Entry *src, uint32_t flag)
{
    self->FillFromSource(id, index, src, flag);
    S4R_NO_TAIL_JUMP();
}

namespace {
const uint32_t kEffectsSetTargetStampAddr = 0x00650090u; /* dword stored at +0x34 by Entry::SetTarget; no symbol yet */

/* 0x4A2960 (fastcall: the value in ecx, result in eax, plain ret; the name is a guess): floor of the square root of a 32-bit
   value, by the bit-by-bit method, starting at bit 0x40000000 (value >= 0x10000) or 0x4000. The original also leaves the
   remainder in ecx; its only direct caller (0x4A28C9) overwrites ecx before reading it, so this version does not keep it. */
uint32_t IntegerSqrt(uint32_t value)
{
    uint32_t bit = value >= 0x10000u ? 0x40000000u : 0x4000u;
    uint32_t root = 0;
    while (bit != 0) {
        const uint32_t trial = root + bit;
        if (value >= trial) {
            value -= trial;
            root = (trial + bit) >> 1;
        } else {
            root >>= 1;
        }
        bit >>= 2;
    }
    return root;
}

/* the interpolation step of Entry::SetTarget: from + (to - from) * delta / threshold (signed, as imul and idiv) */
int32_t InterpolateStep(int32_t from, int32_t to, int32_t delta, int32_t threshold)
{
    const int32_t product = static_cast<int32_t>(static_cast<uint32_t>(to - from) * static_cast<uint32_t>(delta));
    return product / threshold + from;
}
}

/* 0x4A2070 (stdcall, two float arguments, ret 8; eax result; the name is a guess). With p = b - K1 * a and q = K2 * b - a
   (K1 at 0x5D6F54, K2 = -K1 at 0x5D6F50), the base is 0xC when q < 0 and p > 0, 8 when q < 0 otherwise, 4 when q >= 0 and
   p < 0, and 0 otherwise. The case's values s0 and s1 (see the code) then give +2 or +3 when s1 < s0 (s1 > K3 * s0 decides),
   and +0 or +1 otherwise (K3 * s1 > s0 decides). K3 is at 0x5D6F4C. The x87 code works in double precision and stores p and q
   as floats, which is what the code below does. */
uint32_t CEffects::Entry::DirectionCode(float a, float b)
{
    const double k1 = GAME_VAR(float, 0x005D6F54u);
    const double k2 = GAME_VAR(float, 0x005D6F50u);
    const double k3 = GAME_VAR(float, 0x005D6F4Cu);

    const float p = static_cast<float>(static_cast<double>(b) - k1 * static_cast<double>(a));
    const float q = static_cast<float>(k2 * static_cast<double>(b) - static_cast<double>(a));

    uint32_t base;
    float s0;
    float s1;
    if (q < 0.0f) {
        if (p > 0.0f) {
            base = 0xC;
            s0 = p;
            s1 = -q;
        } else {
            base = 8;
            s0 = -q;
            s1 = -p;
        }
    } else {
        if (p < 0.0f) {
            base = 4;
            s0 = -p;
            s1 = q;
        } else {
            base = 0;
            s0 = q;
            s1 = p;
        }
    }

    if (s1 < s0)
        return static_cast<double>(s1) > static_cast<double>(s0) * k3 ? base + 2 : base + 3;
    return static_cast<double>(s1) * k3 > static_cast<double>(s0) ? base : base + 1;
}

/* 0x4A27A0 (thiscall, three stack arguments, ret 0xC; eax result; the name is a guess). See the header for the fields. The
   tick is the dword at +0x20 of the clock object 0xA32A04. The divisor (byte +6) is never zero here. The division of the
   sum (byte +7 plus delta) gives the new byte +7 as the remainder. */
int32_t CEffects::Entry::SetTarget(int32_t x, int32_t y, uint32_t flag)
{
    uint8_t *const e = reinterpret_cast<uint8_t *>(this);
    int32_t *const d = reinterpret_cast<int32_t *>(this);
    const int32_t tick = *reinterpret_cast<const int32_t *>(GAME_VAR(uint8_t *, 0x00A32A04) + 0x20);

    int32_t delta = 0;
    if (static_cast<uint32_t>(tick) >= static_cast<uint32_t>(d[2]))
        delta = static_cast<int32_t>(static_cast<uint32_t>(tick) - static_cast<uint32_t>(d[2]));

    const uint32_t divisor = e[6];
    e[7] = static_cast<uint8_t>((static_cast<uint32_t>(e[7]) + static_cast<uint32_t>(delta)) % divisor);

    const int32_t threshold = e[3];
    if (delta < threshold) {
        if (delta > 0) {
            d[4] = InterpolateStep(d[4], d[6], delta, threshold);
            d[5] = InterpolateStep(d[5], d[7], delta, threshold);
            d[8] = InterpolateStep(d[8], d[10], delta, threshold);
            d[9] = InterpolateStep(d[9], d[11], delta, threshold);
        }
    } else {
        d[4] = d[6];
        d[5] = d[7];
        d[8] = d[10];
        d[9] = d[11];
    }

    int32_t result;
    if ((flag & 1) == 0) {
        d[6] = x;
        d[7] = y;
        float offsetX = 0.0f;
        float offsetY = 0.0f;
        engine::IGfxEngine::Current()->ConvertMapPositionToWorldScreenOffsets(x, y, offsetX, offsetY);
        const int32_t screenX = static_cast<int32_t>(offsetX);
        const int32_t screenY = static_cast<int32_t>(offsetY);
        d[10] = screenX;
        d[11] = screenY;

        const int32_t dx = screenX - d[8];
        const int32_t dy = screenY - d[9];
        const uint32_t distanceSquared = static_cast<uint32_t>(dx) * static_cast<uint32_t>(dx) + static_cast<uint32_t>(dy) * static_cast<uint32_t>(dy);
        const uint32_t distance = IntegerSqrt(distanceSquared);

        int32_t level = static_cast<int32_t>(static_cast<uint32_t>(d[12]) * distance) >> 9;
        if (level <= 0)
            level = 1;
        else if (level > 0xFF)
            level = 0xFF;

        e[4] = 0x10;
        const uint32_t direction = DirectionCode(static_cast<float>(dx), static_cast<float>(dy));
        e[5] = static_cast<uint8_t>(direction);
        e[3] = static_cast<uint8_t>(level);
        result = level;
    } else {
        d[6] = d[4];
        d[7] = d[5];
        d[10] = d[8];
        d[11] = d[9];
        e[3] = 1;
        result = static_cast<int32_t>(divisor);
    }

    d[2] = tick;
    d[3] = 0x7FFFFFFF;
    e[0] = 8;
    d[13] = *reinterpret_cast<const int32_t *>(kEffectsSetTargetStampAddr);
    return result;
}

int32_t CC_THISCALL S4R_CEffects_Entry_SetTarget(CEffects::Entry *self, int32_t x, int32_t y, uint32_t flag)
{
    const int32_t result = self->SetTarget(x, y, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_STDCALL S4R_CEffects_Entry_DirectionCode(float a, float b)
{
    const uint32_t result = CEffects::Entry::DirectionCode(a, b);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_FASTCALL S4R_IntegerSqrt(uint32_t value)
{
    const uint32_t result = IntegerSqrt(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4A2650 (thiscall, six arguments, ret 0x18): see the header for the entry fields */
void CEffects::Entry::Fill(int32_t a1, int32_t a2, int32_t x, int32_t y, int32_t a5, int32_t a6)
{
    uint8_t *const e = reinterpret_cast<uint8_t *>(this);
    *reinterpret_cast<int32_t *>(e + 0x10) = x;
    *reinterpret_cast<int32_t *>(e + 0x14) = y;
    e[1] = static_cast<uint8_t>(a1);
    e[2] = static_cast<uint8_t>(a2);
    const uint32_t frames = S4R_GfxAnimalFrames(static_cast<resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C)), static_cast<unsigned>(a1));
    e[4] = 6;
    e[5] = static_cast<uint8_t>(a5);
    e[6] = static_cast<uint8_t>(frames);
    e[7] = 0;
    *reinterpret_cast<uint32_t *>(e + 0xC) = frames;
    const int32_t tick = *reinterpret_cast<const int32_t *>(GAME_VAR(uint8_t *, 0x00A32A04) + 0x20);
    *reinterpret_cast<int32_t *>(e + 8) = tick + a6;
    engine::IGfxEngine::Current()->ConvertMapPositionToWorldScreenOffsets(x, y, *reinterpret_cast<float *>(e + 0x18), *reinterpret_cast<float *>(e + 0x1C));
    e[0] = 7;
    *reinterpret_cast<uint32_t *>(e + 0x34) = GAME_VAR(uint32_t, 0x0065008C);
}

void CC_THISCALL S4R_CEffects_Entry_Fill(CEffects::Entry *self, int32_t a1, int32_t a2, int32_t x, int32_t y, int32_t a5, int32_t a6)
{
    self->Fill(a1, a2, x, y, a5, a6);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A2160 (thiscall, seven arguments, ret 0x1C): see the header */
void CEffects::Entry::FillResource(int32_t resource, uint8_t a2, int32_t x, int32_t y, int32_t tickOffset, int32_t frameOverride, uint8_t flag)
{
    uint8_t *const e = reinterpret_cast<uint8_t *>(this);
    *reinterpret_cast<int32_t *>(e + 0x10) = x;
    *reinterpret_cast<int32_t *>(e + 0x14) = y;
    e[1] = static_cast<uint8_t>(resource);
    e[2] = a2;
    const uint32_t count = S4R_GfxResourceFrames(static_cast<resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C)), static_cast<unsigned>(resource)) & 0xFF;
    const uint32_t frames = count != 0 ? count : 1;
    e[4] = 1;
    e[5] = 0;
    e[6] = static_cast<uint8_t>(frames);
    e[7] = 0;
    *reinterpret_cast<uint32_t *>(e + 0xC) = frameOverride > 0 ? static_cast<uint32_t>(frameOverride) : frames;
    const int32_t tick = *reinterpret_cast<const int32_t *>(GAME_VAR(uint8_t *, 0x00A32A04) + 0x20);
    *reinterpret_cast<int32_t *>(e + 8) = tick + tickOffset;
    engine::IGfxEngine::Current()->ConvertMapPositionToWorldScreenOffsets(x, y, *reinterpret_cast<float *>(e + 0x18), *reinterpret_cast<float *>(e + 0x1C));
    if (flag != 0) {
        e[0] = 9;
        *reinterpret_cast<uint32_t *>(e + 0x34) = GAME_VAR(uint32_t, 0x00650094);
    } else {
        e[0] = 2;
        *reinterpret_cast<uint32_t *>(e + 0x34) = GAME_VAR(uint32_t, 0x00650078);
    }
}

void CC_THISCALL S4R_CEffects_Entry_FillResource(CEffects::Entry *self, int32_t resource, uint8_t a2, int32_t x, int32_t y, int32_t tickOffset, int32_t frameOverride, uint8_t flag)
{
    self->FillResource(resource, a2, x, y, tickOffset, frameOverride, flag);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A2210 (thiscall, six arguments, ret 0x18): see the header */
void CEffects::Entry::FillSettler(int32_t job, uint8_t a2, int32_t x, int32_t y, int32_t record, int32_t tickOffset)
{
    uint8_t *const e = reinterpret_cast<uint8_t *>(this);
    const uint32_t row = static_cast<uint32_t>(record) * 48;
    e[2] = a2;
    *reinterpret_cast<int32_t *>(e + 0x10) = x;
    *reinterpret_cast<int32_t *>(e + 0x14) = y;
    e[1] = static_cast<uint8_t>(job);
    const uint32_t race = GAME_VAR(uint32_t, 0x007D19B4 + row);
    e[4] = static_cast<uint8_t>(race);
    e[5] = static_cast<uint8_t>(GAME_VAR(uint32_t, 0x007D19C4 + row));
    const uint32_t jobId = GAME_VAR(uint32_t, 0x005D6E04 + 4u * static_cast<uint32_t>(job));
    const uint32_t raw = S4R_GfxSettlerFrames(static_cast<resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C)), static_cast<int>(race), jobId, 2);
    e[6] = static_cast<uint8_t>(raw != 0 ? raw : 1);
    e[7] = 0;
    *reinterpret_cast<uint32_t *>(e + 0xC) = raw;
    const int32_t tick = *reinterpret_cast<const int32_t *>(GAME_VAR(uint8_t *, 0x00A32A04) + 0x20);
    *reinterpret_cast<int32_t *>(e + 8) = tick + tickOffset;
    engine::IGfxEngine::Current()->ConvertMapPositionToWorldScreenOffsets(x, y, *reinterpret_cast<float *>(e + 0x18), *reinterpret_cast<float *>(e + 0x1C));
    e[0] = 3;
    *reinterpret_cast<uint32_t *>(e + 0x34) = GAME_VAR(uint32_t, 0x0065007C);
}

void CC_THISCALL S4R_CEffects_Entry_FillSettler(CEffects::Entry *self, int32_t job, uint8_t a2, int32_t x, int32_t y, int32_t record, int32_t tickOffset)
{
    self->FillSettler(job, a2, x, y, record, tickOffset);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A24D0 (thiscall, three stack arguments, ret 0xC): see the header. The fields are written in the original's order. */
void CEffects::Entry::FillMove(uint32_t from, uint32_t to, int32_t tickOffset)
{
    uint8_t *const e = reinterpret_cast<uint8_t *>(this);
    const int32_t px = static_cast<int32_t>(from & 0xFFFF);
    const int32_t py = static_cast<int32_t>(from) >> 16;
    const int32_t qx = static_cast<int32_t>(to & 0xFFFF);
    const int32_t qy = static_cast<int32_t>(to) >> 16;
    e[1] = 0x15;
    e[2] = 0;
    *reinterpret_cast<int32_t *>(e + 0x10) = px;
    *reinterpret_cast<int32_t *>(e + 0x14) = py;
    engine::IGfxEngine *const engine = engine::IGfxEngine::Current();
    float *const ox1 = reinterpret_cast<float *>(e + 0x18);
    float *const oy1 = reinterpret_cast<float *>(e + 0x1C);
    engine->ConvertMapPositionToWorldScreenOffsets(px, py, *ox1, *oy1);
    *ox1 = *ox1 + 0.0f;
    *oy1 = *oy1 - 18.0f;
    float ox2 = 0.0f, oy2 = 0.0f;
    engine->ConvertMapPositionToWorldScreenOffsets(qx, qy, ox2, oy2);
    const float tx = ox2 - 48.0f;
    const float ty = oy2 - 90.0f;
    const float dx = tx - *ox1;
    const float dy = ty - *oy1;
    const float distance = __builtin_sqrtf(dx * dx + dy * dy);
    const int32_t t = static_cast<int32_t>(distance * 0.2f);
    uint32_t result = 1;
    if (t > 0) {
        const float inv = 1.0f / static_cast<float>(t);
        *reinterpret_cast<float *>(e + 0x20) = inv * dx;
        *reinterpret_cast<float *>(e + 0x24) = inv * dy;
        *reinterpret_cast<float *>(e + 0x28) = static_cast<float>(qx - px) * inv;
        *reinterpret_cast<float *>(e + 0x2C) = static_cast<float>(qy - py) * inv;
        result = static_cast<uint32_t>(t);
    } else {
        *reinterpret_cast<int32_t *>(e + 0x20) = 0;
        *reinterpret_cast<int32_t *>(e + 0x24) = 0;
        *reinterpret_cast<int32_t *>(e + 0x28) = 0;
        *reinterpret_cast<int32_t *>(e + 0x2C) = 0;
    }
    e[5] = 0;
    e[7] = 0;
    *reinterpret_cast<uint32_t *>(e + 0xC) = result;
    e[4] = 1;
    const uint32_t count = S4R_GfxResourceFrames(static_cast<resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C)), 0x15) & 0xFF;
    e[6] = static_cast<uint8_t>(count != 0 ? count : 1);
    e[0] = 6;
    const int32_t tick = *reinterpret_cast<const int32_t *>(GAME_VAR(uint8_t *, 0x00A32A04) + 0x20);
    *reinterpret_cast<int32_t *>(e + 8) = tick + tickOffset;
    *reinterpret_cast<uint32_t *>(e + 0x34) = GAME_VAR(uint32_t, 0x00650088);
}

void CC_THISCALL S4R_CEffects_Entry_FillMove(CEffects::Entry *self, uint32_t from, uint32_t to, int32_t tickOffset)
{
    self->FillMove(from, to, tickOffset);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A38F0 (thiscall, six arguments, ret 0x18): see the header for the behaviour */
int32_t CEffects::PlaceEntry(int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6)
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    const uint16_t count = *reinterpret_cast<const uint16_t *>(base + 0x4226);
    if (count == 0) {
        return a6;
    }
    UnlinkEntry(count);
    CEffects::Entry *const entry = reinterpret_cast<CEffects::Entry *>(base + 0x41B0 + static_cast<uintptr_t>(count) * 60);
    entry->Fill(a1, a2, a3, a4, a5, a6);
    LinkEntry(count);
    return static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(entry) + 0xC)) + a6;
}

/* 0x4A3750 (see the header) */
int32_t CEffects::PlaceResourceEntry(int32_t resource, int32_t a2, int32_t x, int32_t y, int32_t tickOffset, int32_t frameOverride, int32_t flag)
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    const uint32_t bound = *reinterpret_cast<const uint32_t *>(0x6829A8);
    if (static_cast<uint32_t>(x) < bound && static_cast<uint32_t>(y) < bound) {
        const uint16_t count = *reinterpret_cast<const uint16_t *>(base + 0x4226);
        if (count != 0) {
            UnlinkEntry(count);
            CEffects::Entry *const entry = reinterpret_cast<CEffects::Entry *>(base + 0x41B0 + static_cast<uintptr_t>(count) * 60);
            entry->FillResource(resource, static_cast<uint8_t>(a2), x, y, tickOffset, frameOverride, static_cast<uint8_t>(flag));
            LinkEntry(count);
            return static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(entry) + 0xC)) + tickOffset;
        }
    }
    return tickOffset != 0 ? tickOffset : 1;
}

/* 0x4A3960 (see the header) */
int32_t CEffects::PlaceSettlerEntry(int32_t job, int32_t a2, int32_t x, int32_t y, int32_t record, int32_t tickOffset)
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    const uint16_t count = *reinterpret_cast<const uint16_t *>(base + 0x4226);
    if (job != 0 && count != 0) {
        UnlinkEntry(count);
        CEffects::Entry *const entry = reinterpret_cast<CEffects::Entry *>(base + 0x41B0 + static_cast<uintptr_t>(count) * 60);
        entry->FillSettler(job, static_cast<uint8_t>(a2), x, y, record, tickOffset);
        LinkEntry(count);
        return static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(entry) + 0xC)) + tickOffset;
    }
    return tickOffset;
}

/* 0x4A3870 (see the header) */
int32_t CEffects::PlaceMoveEntry(uint32_t from, uint32_t to, int32_t tickOffset)
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    const int32_t x = static_cast<int32_t>(from & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(from) >> 16;
    const int32_t result = PlaceResourceEntry(0x14, 0, x, y, tickOffset, 0, 0);
    const uint16_t count = *reinterpret_cast<const uint16_t *>(base + 0x4226);
    if (count == 0) {
        return result;
    }
    UnlinkEntry(count);
    CEffects::Entry *const entry = reinterpret_cast<CEffects::Entry *>(base + 0x41B0 + static_cast<uintptr_t>(count) * 60);
    entry->FillMove(from, to, result);
    LinkEntry(count);
    return static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(entry) + 0xC)) + result;
}

/* 0x4A30D0 (see the header) */
static int32_t ClampLimit(int32_t value)
{
    if (value < 0) {
        return 0;
    }
    if (value > 0x3FF) {
        return 0x3FF;
    }
    return value;
}

void CEffects::SetLimits(int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5)
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    *reinterpret_cast<int32_t *>(base + 0xC) = ClampLimit(a1);
    *reinterpret_cast<int32_t *>(base + 0x10) = ClampLimit(a2);
    *reinterpret_cast<int32_t *>(base + 0x14) = ClampLimit(a3);
    *reinterpret_cast<int32_t *>(base + 0x18) = ClampLimit(a4);
    *reinterpret_cast<int32_t *>(base + 0x1C) = ClampLimit(a5);
    const uint8_t *const global = *reinterpret_cast<uint8_t *const *>(0xA32A04);
    *reinterpret_cast<uint32_t *>(base + 0x20) = *reinterpret_cast<const uint32_t *>(global + 0x20);
    *reinterpret_cast<int32_t *>(base + 0x24) = -1;
    *reinterpret_cast<int32_t *>(base + 0x28) = -1;
    *reinterpret_cast<int32_t *>(base + 0x2C) = 0;
}

int32_t CC_THISCALL S4R_CEffects_PlaceEntry(CEffects *self, int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6)
{
    const int32_t result = self->PlaceEntry(a1, a2, a3, a4, a5, a6);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CEffects_PlaceResourceEntry(CEffects *self, int32_t resource, int32_t a2, int32_t x, int32_t y, int32_t tickOffset, int32_t frameOverride, int32_t flag)
{
    const int32_t result = self->PlaceResourceEntry(resource, a2, x, y, tickOffset, frameOverride, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CEffects_PlaceSettlerEntry(CEffects *self, int32_t job, int32_t a2, int32_t x, int32_t y, int32_t record, int32_t tickOffset)
{
    const int32_t result = self->PlaceSettlerEntry(job, a2, x, y, record, tickOffset);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CEffects_PlaceMoveEntry(CEffects *self, uint32_t from, uint32_t to, int32_t tickOffset)
{
    const int32_t result = self->PlaceMoveEntry(from, to, tickOffset);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CEffects_SetLimits(CEffects *self, int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5)
{
    self->SetLimits(a1, a2, a3, a4, a5);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A32D0 (see the header); the record functions at + 0x34 are fastcall-like: ecx = entry, edx = 0x789968, one stack argument */
typedef void(CC_FASTCALL *RecordFn)(void *, void *, int32_t);

uint32_t CEffects::PopRing()
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    const uint32_t group = *reinterpret_cast<const uint32_t *>(base + 0x24) & 0xFu;
    const int32_t limit = static_cast<int32_t>(*reinterpret_cast<const uint16_t *>(base + group * 2 + 0x30));
    const int32_t pos = *reinterpret_cast<const int32_t *>(base + 0x2C);
    if (pos >= limit) {
        return 0;
    }
    const uint32_t ringSlot = (group << 6) + static_cast<uint32_t>(pos);
    const uint32_t index = *reinterpret_cast<const uint16_t *>(base + ringSlot * 2 + 0xB0);
    *reinterpret_cast<int32_t *>(base + 0x2C) = pos + 1;
    GAME_VAR(uint8_t, 0x00789C32) = 1;
    GAME_VAR(uint8_t, 0x00789C31) = 0;

    uint8_t *const entry = base + 0x41B0 + static_cast<uintptr_t>(index) * 60;
    const uint32_t kEdx = 0x00789968u;
    if (*entry == 0x0B) {
        const uint32_t sub = *reinterpret_cast<const uint32_t *>(entry + 0x30);
        if (sub == 0 || sub >= 0x1000) {
            return 0;
        }
        uint8_t *const other = base + 0x41B0 + static_cast<uintptr_t>(sub) * 60;
        if (*other == 0 || *other == 0x0B) {
            return 0;
        }
        const int32_t arg1 = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(base + 0x20) -
                                                  *reinterpret_cast<const uint32_t *>(other + 8));
        reinterpret_cast<RecordFn>(*reinterpret_cast<const uint32_t *>(other + 0x34))(other, reinterpret_cast<void *>(kEdx), arg1);
        const int32_t arg2 = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(base + 0x20) -
                                                  *reinterpret_cast<const uint32_t *>(entry + 8));
        reinterpret_cast<RecordFn>(*reinterpret_cast<const uint32_t *>(entry + 0x34))(entry, reinterpret_cast<void *>(kEdx), arg2);
    } else {
        const int32_t arg = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(base + 0x20) -
                                                 *reinterpret_cast<const uint32_t *>(entry + 8));
        reinterpret_cast<RecordFn>(*reinterpret_cast<const uint32_t *>(entry + 0x34))(entry, reinterpret_cast<void *>(kEdx), arg);
    }
    GAME_VAR(uint32_t, 0x00789C28) = *reinterpret_cast<const uint32_t *>(entry + 0x10);
    GAME_VAR(uint32_t, 0x00789C2C) = *reinterpret_cast<const uint32_t *>(entry + 0x14);
    return 0x00789968u;
}

uint32_t CC_THISCALL S4R_CEffects_PopRing(CEffects *self)
{
    const uint32_t r = self->PopRing();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4A3B50 (see the header) */
void CEffects::SampleEntry(int32_t index, uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d)
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    uint8_t *const entry = base + 0x41B0 + static_cast<uintptr_t>(static_cast<uint32_t>(index)) * 60;
    const uint8_t *const clock = *reinterpret_cast<const uint8_t *const *>(0xA32A04);
    const uint32_t now = *reinterpret_cast<const uint32_t *>(clock + 0x20);
    const uint32_t start = *reinterpret_cast<const uint32_t *>(entry + 8);
    const int32_t elapsed = (now < start) ? 0 : static_cast<int32_t>(now - start);
    const int32_t span = static_cast<int32_t>(entry[3]);

    *a = entry[1];
    if (elapsed >= span) {
        *b = *reinterpret_cast<const uint32_t *>(entry + 0x18);
        *c = *reinterpret_cast<const uint32_t *>(entry + 0x1C);
    } else if (elapsed <= 0) {
        *b = *reinterpret_cast<const uint32_t *>(entry + 0x10);
        *c = *reinterpret_cast<const uint32_t *>(entry + 0x14);
    } else {
        const int32_t lo = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(entry + 0x10));
        const int32_t hi = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(entry + 0x18));
        const int32_t num = static_cast<int32_t>(static_cast<uint32_t>(hi - lo) * static_cast<uint32_t>(elapsed));
        *b = static_cast<uint32_t>(num / span + lo);
        const int32_t lo2 = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(entry + 0x14));
        const int32_t hi2 = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(entry + 0x1C));
        const int32_t num2 = static_cast<int32_t>(static_cast<uint32_t>(hi2 - lo2) * static_cast<uint32_t>(elapsed));
        *c = static_cast<uint32_t>(num2 / span + lo2);
    }
    *d = entry[5];
}

void CC_THISCALL S4R_CEffects_SampleEntry(CEffects *self, int32_t index, uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d)
{
    self->SampleEntry(index, a, b, c, d);
    /* not a tail call: a jump at the end would hide this slot's ret 0x14 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x4A3180 (see the header) */
void CEffects::UpdateCells(int32_t pos)
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    const int32_t row = pos >> 4;
    if (row != *reinterpret_cast<const int32_t *>(base + 0x28)) {
        int32_t colLo = *reinterpret_cast<const int32_t *>(base + 0xC) >> 4;
        int32_t colHi = *reinterpret_cast<const int32_t *>(base + 0x1C) >> 4;
        if (colLo > 0) {
            colLo -= 1;
        }
        if (colHi < 0x3F) {
            colHi += 1;
        }
        *reinterpret_cast<int32_t *>(base + 0x28) = row;
        for (uint32_t i = 0; i < 0x20; ++i) {
            reinterpret_cast<uint32_t *>(base + 0x30)[i] = 0;
        }
        if (colLo <= colHi) {
            const uint32_t cell = (static_cast<uint32_t>(row) << 6) + static_cast<uint32_t>(colLo);
            int32_t count = colHi - colLo + 1;
            uint16_t *cellWord = reinterpret_cast<uint16_t *>(base + 0x20B0 + static_cast<uintptr_t>(cell) * 2);
            const uint32_t now = *reinterpret_cast<const uint32_t *>(base + 0x20);
            do {
                uint32_t idx = *cellWord;
                while (idx != 0) {
                    uint8_t *const entry = base + 0x41B0 + static_cast<uintptr_t>(idx) * 60;
                    const uint32_t next = *reinterpret_cast<const uint16_t *>(entry + 0x3A);
                    const uint32_t start = *reinterpret_cast<const uint32_t *>(entry + 8);
                    const int32_t diff = static_cast<int32_t>(now - start);
                    if (diff >= 0) {
                        const int32_t span = *reinterpret_cast<const int32_t *>(entry + 0xC);
                        if (diff >= span) {
                            UnlinkEntry(static_cast<int32_t>(idx));
                            FreeEntry(static_cast<int32_t>(idx));
                        } else {
                            if (entry[2] != 0) {
                                const uint8_t flag = entry[2];
                                entry[2] = 0;
                                if (diff == 0) {
                                    resources::CSoundManager *const sound = *reinterpret_cast<resources::CSoundManager *const *>(0xA32A20);
                                    sound->PlaySoundFXAt(flag, static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(entry + 0x10)),
                                                         static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(entry + 0x14)), 0);
                                }
                            }
                            if (entry[1] == 0) {
                                UnlinkEntry(static_cast<int32_t>(idx));
                                FreeEntry(static_cast<int32_t>(idx));
                            } else {
                                const uint32_t group = *reinterpret_cast<const uint32_t *>(entry + 0x14) & 0xFu;
                                uint16_t *const countWord = reinterpret_cast<uint16_t *>(base + group * 2 + 0x30);
                                const uint32_t c = *countWord;
                                if (c < 0x40) {
                                    *countWord = static_cast<uint16_t>(c + 1);
                                    *reinterpret_cast<uint16_t *>(base + ((group << 6) + c) * 2 + 0xB0) = static_cast<uint16_t>(idx);
                                }
                            }
                        }
                    }
                    idx = next;
                }
                ++cellWord;
                count -= 1;
            } while (count != 0);
        }
    }

    *reinterpret_cast<int32_t *>(base + 0x24) = pos;
    *reinterpret_cast<int32_t *>(base + 0x2C) = 0;
    reinterpret_cast<uint32_t(CC_THISCALL *)(void *)>(VFUNC(this, 2))(this);
}

void CC_THISCALL S4R_CEffects_UpdateCells(CEffects *self, int32_t pos)
{
    self->UpdateCells(pos);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x4A3AB0 (see the header) */
void CEffects::SetEntryFrame(int32_t index, int32_t frame)
{
    if (index == 0 || static_cast<uint32_t>(frame) >= 0x56u) {
        return;
    }
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    uint8_t *const entry = base + 0x41B0 + static_cast<uintptr_t>(static_cast<uint32_t>(index)) * 60;
    if (entry[0] != 8) {
        return;
    }
    int32_t *const counters = reinterpret_cast<int32_t *>(base + 0x441B8);
    const uint32_t oldFrame = entry[1];
    if (oldFrame < 0x74) {
        counters[oldFrame] -= (counters[oldFrame] > 0) ? 1 : 0;
    }
    counters[frame] += 1;
    entry[1] = static_cast<uint8_t>(frame);
    const uint32_t frames = S4R_GfxResourceFrames(static_cast<resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C)), static_cast<unsigned>(frame)) & 0xFF;
    entry[7] = 0;
    entry[6] = static_cast<uint8_t>((frames == 0 ? 1u : 0u) + frames);
}

void CC_THISCALL S4R_CEffects_SetEntryFrame(CEffects *self, int32_t index, int32_t frame)
{
    self->SetEntryFrame(index, frame);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A26D0 (see the header) */
void CEffects::Entry::FillFrame(uint32_t frame, int32_t x, int32_t y)
{
    uint8_t *const e = reinterpret_cast<uint8_t *>(this);
    *reinterpret_cast<int32_t *>(e + 0x10) = x;
    *reinterpret_cast<int32_t *>(e + 0x14) = y;
    e[1] = static_cast<uint8_t>(frame);
    e[2] = 0;
    e[4] = 0x10;
    const uint32_t frames = S4R_GfxResourceFrames(static_cast<resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C)), static_cast<unsigned>(frame)) & 0xFF;
    e[6] = static_cast<uint8_t>((frames == 0 ? 1u : 0u) + frames);
    e[5] = 0;
    e[7] = 0;
    e[3] = 0;
    *reinterpret_cast<int32_t *>(e + 0x18) = x;
    *reinterpret_cast<int32_t *>(e + 0x1C) = y;
    const uint8_t *const clock = GAME_VAR(const uint8_t *, 0x00A32A04);
    *reinterpret_cast<uint32_t *>(e + 8) = *reinterpret_cast<const uint32_t *>(clock + 0x20);
    *reinterpret_cast<int32_t *>(e + 0xC) = 0x7FFFFFFF;
    float offsetX = 0.0f;
    float offsetY = 0.0f;
    engine::IGfxEngine::Current()->ConvertMapPositionToWorldScreenOffsets(x, y, offsetX, offsetY);
    const int32_t ix = static_cast<int32_t>(offsetX);
    const int32_t iy = static_cast<int32_t>(offsetY);
    *reinterpret_cast<int32_t *>(e + 0x20) = ix;
    *reinterpret_cast<int32_t *>(e + 0x24) = iy;
    *reinterpret_cast<int32_t *>(e + 0x28) = ix;
    *reinterpret_cast<int32_t *>(e + 0x2C) = iy;
    *reinterpret_cast<int32_t *>(e + 0x30) = 0x64;
    e[0] = 8;
    *reinterpret_cast<uint32_t *>(e + 0x34) = GAME_VAR(uint32_t, 0x00650090);
}

void CC_THISCALL S4R_CEffects_Entry_FillFrame(CEffects::Entry *self, uint32_t frame, int32_t x, int32_t y)
{
    self->FillFrame(frame, x, y);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A3A50 (see the header) */
uint32_t CEffects::AddEntry(uint32_t frame, int32_t x, int32_t y)
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    const uint32_t index = *reinterpret_cast<const uint16_t *>(base + 0x4226);
    if (index != 0) {
        UnlinkEntry(static_cast<int32_t>(index));
        reinterpret_cast<Entry *>(base + 0x41B0 + static_cast<uintptr_t>(index) * 60)->FillFrame(frame, x, y);
        LinkEntry(static_cast<int32_t>(index));
        if (frame < 0x74u) {
            reinterpret_cast<int32_t *>(base + 0x441B8)[frame] += 1;
        }
    }
    return index;
}

uint32_t CC_THISCALL S4R_CEffects_AddEntry(CEffects *self, uint32_t frame, int32_t x, int32_t y)
{
    const uint32_t r = self->AddEntry(frame, x, y);
    /* not a tail call: a jump at the end would hide this slot's ret 0xC from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
