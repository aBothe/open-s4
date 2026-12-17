/**
 * @file CEffects.cpp
 * @brief CEffects (RTTI, vtable 0x5D6F74): the table accessors at 0x4A3B40 and the other entries not yet rebuilt
 */

#include "s4.h"
#include "game/CEffects.hpp"
#include "engine/IGfxEngine.hpp"
#include "resources/CGfxManager.hpp"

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
