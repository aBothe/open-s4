/**
 * @file CFerryShip.cpp
 * @brief CFerryShip: virtual slot 5 (0x466E00), the ship step and the health frame of the ferry ship.
 *
 * The ship step 0x467600 is called at its original address (not rebuilt yet). The state word at +0x14 is read after
 * the step, as in the original. The frame byte goes to 0x732CAC; the returned address is 0x732C98.
 */
#include "game/objects/CFerryShip.hpp"
#include "game/objects/DrawRecordConstants.hpp"
#include "game/CObjectList.hpp"
#include "game/objects/DrawRecordConstants.hpp"
#include "game/map/HexDistance.hpp"
#include "game/objects/DrawRecordConstants.hpp"
#include "game/map/Landscape.hpp"
#include "game/objects/DrawRecordConstants.hpp"

namespace game::simulation {

/* the state word at +0x14 and its bit that selects the frame store (test ah, 2 = mask 0x200) */
#define FERRY_STATE_OFFSET        0x14u
#define FERRY_FRAME_FLAG          0x00000200u
/* the frame byte of the ferry ship and the address of the returned result */

void *CFerryShip::StepAndDraw()
{
    Step();
    const uint32_t state = *(const uint32_t *)((const uint8_t *)this + FERRY_STATE_OFFSET);
    if (state & FERRY_FRAME_FLAG) {
        GAME_VAR(uint8_t, draw::kFrameByte) = (uint8_t)HealthFrame();
    }
    return (void *)(uintptr_t)draw::kRecordBlock;
}

}

void *CC_THISCALL S4R_CFerryShip_StepAndDraw(game::simulation::CFerryShip *self)
{
    void *result = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x464EE0 (slot 0): mov eax, [0x62C2B8]; ret. The global is the ferry's type id. */
namespace game::simulation {
uint32_t CFerryShip::TypeId()
{
    return *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(0x0062C2B8u));
}
}

uint32_t CC_THISCALL S4R_CFerryShip_TypeId(game::simulation::CFerryShip *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x464F10 (thiscall, no arguments; ret): the ferry vtable is stored, the block at +0xB4 is freed (0x5AFEF6, cdecl), the dwords at
   +0xB4, +0xB8 and +0xBC are cleared, and the ship base destructor 0x467500 runs at the end. The offsets are used raw because the
   ship's own fields are not decoded yet. */
namespace game::simulation {
void CFerryShip::BaseDestructor()
{
    using FreeFn = void(CC_CDECL *)(void *);
    using ShipBaseDtorFn = void(CC_THISCALL *)(void *);
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    *reinterpret_cast<uintptr_t *>(base) = static_cast<uintptr_t>(0x005CA328u);
    void *const block = *reinterpret_cast<void *const *>(base + 0xB4);
    reinterpret_cast<FreeFn>(static_cast<uintptr_t>(0x005AFEF6u))(block);
    *reinterpret_cast<uint32_t *>(base + 0xB4) = 0;
    *reinterpret_cast<uint32_t *>(base + 0xB8) = 0;
    *reinterpret_cast<uint32_t *>(base + 0xBC) = 0;
    reinterpret_cast<ShipBaseDtorFn>(static_cast<uintptr_t>(0x00467500u))(this);
}
}

void CC_THISCALL S4R_CFerryShip_BaseDestructor(game::simulation::CFerryShip *self)
{
    self->BaseDestructor();
    S4R_NO_TAIL_JUMP();
}

/* 0x464EF0 (thiscall, one argument: the flags; ret 4): BaseDestructor, then the object goes to 0x4653A0 when bit 0 is set. */
namespace game::simulation {
CFerryShip *CFerryShip::DeletingDestructor(uint32_t flags)
{
    BaseDestructor();
    if (flags & 1u) {
        using FreeListPushFn = void(CC_CDECL *)(void *);
        reinterpret_cast<FreeListPushFn>(static_cast<uintptr_t>(0x004653A0u))(this);
    }
    return this;
}
}

game::simulation::CFerryShip *CC_THISCALL S4R_CFerryShip_DeletingDestructor(game::simulation::CFerryShip *self, uint32_t flags)
{
    auto result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4667B0 (thiscall, one argument: the key; ret 4; slot 32): see the header. The entries are 24 bytes, and the count is the byte
   distance between the two pointers divided by 24, read again on each step as the original does. */
namespace game::simulation {
uint32_t CFerryShip::MarkEntry(uint32_t key)
{
    using CallFn = uint32_t(CC_THISCALL *)(void *);
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    uint8_t *const begin = *reinterpret_cast<uint8_t *const *>(base + 0xB4);
    uint8_t *found = nullptr;
    if (begin != nullptr) {
        for (int32_t i = 0;; ++i) {
            uint8_t *const end = *reinterpret_cast<uint8_t *const *>(base + 0xB8);
            if (i >= static_cast<int32_t>(end - begin) / 24) {
                break;
            }
            uint8_t *const entry = begin + static_cast<uint32_t>(i) * 24u;
            if (*reinterpret_cast<const uint32_t *>(entry + 0xC) == key) {
                found = entry;
            }
        }
    }
    if (found == nullptr) {
        return 0u;
    }
    found[0x14] = 1;
    uint32_t result = *reinterpret_cast<const uint32_t *>(base + 0xCC);
    if (result == 2u || result == 0u || base[0x67] == 0x11) {
        result = reinterpret_cast<CallFn>(static_cast<uintptr_t>(0x00466140u))(this);
        *reinterpret_cast<uint32_t *>(base + 0xCC) = 0u;
    }
    return result;
}

/* 0x465990 (thiscall, one argument: the id; ret 4): see the declaration. Both exits of the original return with ret 4. */
void CFerryShip::NotifyUnflagged(uint32_t id)
{
    ObjectBase *const obj = CObjectList::Instance()[id];
    if (obj == nullptr) {
        return;
    }
    if (*reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(obj) + 0x14) & 0x3000000u) {
        return;
    }
    void *const *const vtable = *reinterpret_cast<void *const *const *>(this);
    using IdFn = void(CC_THISCALL *)(void *, uint32_t);
    reinterpret_cast<IdFn>(vtable[31])(this, id);
}

/* 0x466F70 (thiscall, one argument: the target; ret 4): see the declaration. The count is read once, as the byte distance of the
   two pointers divided by 24; the begin pointer and the entry are read again on each step, as the original does. */
void CFerryShip::ReportFlaggedEntries(void *target)
{
    using EntryFn = void(CC_THISCALL *)(void *, uint32_t, uint32_t);
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    uint8_t *const begin0 = *reinterpret_cast<uint8_t *const *>(base + 0xB4);
    int32_t count = 0;
    if (begin0 != nullptr) {
        const int32_t bytes = static_cast<int32_t>(*reinterpret_cast<uint8_t *const *>(base + 0xB8) - begin0);
        count = bytes / 24;
    }
    for (int32_t i = 0; i < count; ++i) {
        uint8_t *const entry = *reinterpret_cast<uint8_t *const *>(base + 0xB4) + static_cast<uint32_t>(i) * 24u;
        const uint32_t key = *reinterpret_cast<const uint32_t *>(entry + 0xC);
        uint8_t *const obj = reinterpret_cast<uint8_t *>(CObjectList::Instance()[key]);
        if (obj == nullptr) {
            continue;
        }
        if ((*reinterpret_cast<const uint32_t *>(obj + 0x14) & 0x3000000u) == 0u) {
            continue;
        }
        void *const *const vtable = *reinterpret_cast<void *const *const *>(target);
        reinterpret_cast<EntryFn>(vtable[0])(target, obj[0xA], *reinterpret_cast<const uint16_t *>(obj + 0xC));
    }
}

/* 0x466030 (thiscall, two arguments: the out pointers; ret 8; see CFerryShip.hpp). The limit is the index + 1 and the
   count is the word at 0x66E5BE + 4 * index, both read once. The offset pairs are 4 bytes apart from 0x66E6ED (x at -1,
   y at 0). A candidate is in the map when both coordinates are below the width (unsigned compare). */
int32_t CFerryShip::SearchNeighbourCells(int32_t *outX, int32_t *outY)
{
    const uint8_t *const base = reinterpret_cast<const uint8_t *>(this);
    const uint32_t index = *reinterpret_cast<const uint32_t *>(base + 0xA8);
    int32_t best = static_cast<int32_t>(index + 1u);
    const uint16_t count = *reinterpret_cast<const uint16_t *>(0x0066E5BEu + 4u * index);
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint8_t *const cells = game::map::Landscape::Get().Bytes();
    const int32_t pos = *reinterpret_cast<const int32_t *>(base + 0x18);
    const int32_t x0 = static_cast<int32_t>(static_cast<uint32_t>(pos) & 0xFFFFu);
    const int32_t y0 = pos >> 16;
    for (uint32_t k = 0; k <= count; ++k) {
        const int8_t dx = static_cast<int8_t>(*reinterpret_cast<const uint8_t *>(0x0066E6ECu + 4u * k));
        const int8_t dy = static_cast<int8_t>(*reinterpret_cast<const uint8_t *>(0x0066E6EDu + 4u * k));
        const int32_t sx = x0 + dx;
        const int32_t sy = y0 + dy;
        if (static_cast<uint32_t>(sx) >= width || static_cast<uint32_t>(sy) >= width)
            continue;
        const uint32_t cell = static_cast<uint32_t>(sy) * width + static_cast<uint32_t>(sx);
        if (cells[cell * 4u + 1u] <= 8)
            continue;
        const int32_t d = game::map::HexDistance(sx - x0, sy - y0);
        if (d < best) {
            best = d;
            *outX = sx;
            *outY = sy;
        }
    }
    return best;
}

/* 0x466B70 (thiscall, two stack arguments; ret 8; see CFerryShip.hpp). The helper 0x465C90 takes the id and pointers to the
   x and the y of the cell found by SearchNeighbourCells; it is called at its original address. */
uint32_t CFerryShip::PickNearbyCell(uint32_t unused, uint32_t id)
{
    (void)unused;
    using FindFn = uint8_t(CC_THISCALL *)(void *, uint32_t, int32_t *, int32_t *);
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    int32_t x = 0;
    int32_t y = 0;
    const int32_t best = SearchNeighbourCells(&x, &y);
    if (best > *reinterpret_cast<const int32_t *>(base + 0xA8)) {
        return 0;
    }
    uint8_t *const obj = reinterpret_cast<uint8_t *>(CObjectList::Instance()[id]);
    if (obj == nullptr) {
        return 0;
    }
    const uint32_t pos = *reinterpret_cast<const uint32_t *>(base + 0x18);
    const uint32_t objPos = *reinterpret_cast<const uint32_t *>(obj + 0x18);
    const int32_t dx = static_cast<int32_t>(objPos & 0xFFFFu) - static_cast<int32_t>(pos & 0xFFFFu);
    const int32_t dy = (static_cast<int32_t>(objPos) >> 16) - (static_cast<int32_t>(pos) >> 16);
    const int32_t distance = game::map::HexDistance(dx, dy);
    if (distance >= *reinterpret_cast<const int32_t *>(base + 0xAC)) {
        return 0;
    }
    if (reinterpret_cast<FindFn>(static_cast<uintptr_t>(0x00465C90u))(this, id, &x, &y) == 0) {
        return 0;
    }
    return (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
}

}

uint32_t CC_THISCALL S4R_CFerryShip_MarkEntry(game::simulation::CFerryShip *self, uint32_t key)
{
    auto result = self->MarkEntry(key);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CFerryShip_NotifyUnflagged(game::simulation::CFerryShip *self, uint32_t id)
{
    self->NotifyUnflagged(id);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CFerryShip_ReportFlaggedEntries(game::simulation::CFerryShip *self, void *target)
{
    self->ReportFlaggedEntries(target);
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_CFerryShip_SearchNeighbourCells(game::simulation::CFerryShip *self, int32_t *outX, int32_t *outY)
{
    auto r = self->SearchNeighbourCells(outX, outY);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_THISCALL S4R_CFerryShip_PickNearbyCell(game::simulation::CFerryShip *self, uint32_t unused, uint32_t id)
{
    auto r = self->PickNearbyCell(unused, id);
    S4R_NO_TAIL_JUMP();
    return r;
}

namespace {

/* the callees of ProcessEntries, all called by address with the original conventions */
constexpr uintptr_t kFerryKindCheck = 0x00465E30;    /* thiscall: kind, &cellA, &cellB; ret 0xC; returns al */
constexpr uintptr_t kFerryObjectCheck = 0x00465B50;  /* thiscall: object id, cellA, cellB; ret 0xC; returns al */
constexpr uintptr_t kFerryCompact = 0x00466C70;      /* thiscall; ret 0 */

/* the 24-byte entries of the ferry's table (+0xB4 .. +0xB8); the flag byte is at +0x15 */
struct FerryEntry {
    uint32_t kind;       /* +0x00 */
    uint32_t subkind;    /* +0x04 */
    int32_t count;       /* +0x08: live while above zero */
    uint32_t objectId;   /* +0x0C */
    uint32_t packed;     /* +0x10: (cellB << 16) + cellA */
    uint8_t pad14;       /* +0x14 */
    uint8_t flag;        /* +0x15 */
    uint8_t pad16[2];    /* +0x16 */
};
static_assert(sizeof(FerryEntry) == 0x18, "a ferry entry is 24 bytes");

} /* namespace */

/* 0x4659C0 (thiscall, no arguments; ret 0): ProcessEntries (see CFerryShip.hpp). */
void game::simulation::CFerryShip::ProcessEntries()
{
    char *self = reinterpret_cast<char *>(this);
    if (*reinterpret_cast<const uint32_t *>(self + 0x14) & 0x4000000u)
        return;
    int32_t cellA = 0;
    int32_t cellB = 0;
    const int32_t best = SearchNeighbourCells(&cellA, &cellB);
    if (best <= *reinterpret_cast<const int32_t *>(self + 0xA8)) {
        FerryEntry *begin = *reinterpret_cast<FerryEntry *const *>(self + 0xB4);
        if (begin != nullptr) {
            FerryEntry *end = *reinterpret_cast<FerryEntry *const *>(self + 0xB8);
            const int32_t n = static_cast<int32_t>(end - begin);
            for (int32_t i = 0; i < n; ++i) {
                FerryEntry &e = begin[i];
                if (e.count <= 0 || e.flag == 0)
                    continue;
                int32_t l1 = cellA;
                int32_t l2 = cellB;
                if (!((uint8_t(CC_THISCALL *)(void *, uint32_t, int32_t *, int32_t *))kFerryKindCheck)(this, e.kind, &l1, &l2))
                    continue;
                if (!((uint8_t(CC_THISCALL *)(void *, uint32_t, int32_t, int32_t))kFerryObjectCheck)(this, e.objectId, l1, l2))
                    continue;
                const int32_t amount = (e.kind == 4 && (e.subkind == 4 || e.subkind == 5)) ? 5 : 1;
                const int32_t take = e.count * amount;
                *reinterpret_cast<int32_t *>(self + 0xC0) -= take;
                *reinterpret_cast<int32_t *>(self + 0xC4) -= take;
                e.count = 0;
                e.flag = 0;
                e.packed = static_cast<uint32_t>((l1 << 16) + l2);
            }
        }
        ((void(CC_THISCALL *)(void *))kFerryCompact)(this);
    }
    ((void(CC_THISCALL *)(void *, uint32_t))VFUNC(this, 37))(this, 1u);
}

void CC_THISCALL S4R_CFerryShip_ProcessEntries(game::simulation::CFerryShip *self)
{
    self->ProcessEntries();
    S4R_NO_TAIL_JUMP();
}
