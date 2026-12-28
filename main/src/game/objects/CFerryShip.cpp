/**
 * @file CFerryShip.cpp
 * @brief CFerryShip: virtual slot 5 (0x466E00), the ship step and the health frame of the ferry ship.
 *
 * The ship step 0x467600 is called at its original address (not rebuilt yet). The state word at +0x14 is read after
 * the step, as in the original. The frame byte goes to 0x732CAC; the returned address is 0x732C98.
 */
#include "engine/ExeImage.hpp"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/CGameClock.hpp"
#include "game/RttiTypes.hpp"
#include "game/objects/CFerryShip.hpp"
#include "util/BlockPool.hpp"
#include "game/objects/CShip.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/map/HexDistance.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/map/Landscape.hpp"
#include "game/objects/DrawRecord.hpp"
#include "engine/CellKind.hpp"
#include "CInputProcessor.hpp"
#include "game/EntityConstants.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/movement/CWalking.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/tasks/ReleaseObjectTasks.hpp"
#include "engine/IEventEngine.hpp"
#include "game/jobs/CJobGate.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

/* the state word at +0x14 and its bit that selects the frame store (test ah, 2 = mask 0x200) */
/* the frame byte of the ferry ship and the address of the returned result */

game::simulation::DrawRecord *CFerryShip::StepAndDraw()
{
    CShip::StepAndDraw();
    DrawRecord &record = DrawRecord::Instance();
    if (HasFlag(ObjectFlags::Selected))
        record.frame = static_cast<uint8_t>(HealthFrame());
    return &record;
}

}

CC_THISCALL game::simulation::DrawRecord *S4R_CFerryShip_StepAndDraw(game::simulation::CFerryShip *self)
{
    game::simulation::DrawRecord *record = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return record;
}

/* 0x464EE0 (slot 0): mov eax, [0x62C2B8]; ret. The global is the ferry's type id. */
namespace game::simulation {
uint32_t CFerryShip::TypeId()
{
    return *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(EXE_ADDRESS(0x0062C2B8u)));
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
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    *reinterpret_cast<uintptr_t *>(base) = static_cast<uintptr_t>(EXE_ADDRESS(0x005CA328u));
    reinterpret_cast<FreeFn>(static_cast<uintptr_t>(EXE_ADDRESS(0x005AFEF6u)))(entries.first);
    entries.first = nullptr;
    entries.last = nullptr;
    entries.end = nullptr;
    S4R_CShip_Dtor(this); /* 0x467500: the CShip destructor body */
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
        S4R_BlockPool_FreeShipPool_4653A0(this);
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
    FerryEntry *const begin = entries.first;
    FerryEntry *found = nullptr;
    if (begin != nullptr) {
        for (int32_t i = 0;; ++i) {
            FerryEntry *const end = entries.last;
            if (i >= static_cast<int32_t>(end - begin)) {
                break;
            }
            FerryEntry *const entry = begin + i;
            if (entry->objectId == key) {
                found = entry;
            }
        }
    }
    if (found == nullptr) {
        return 0u;
    }
    found->marked = 1;
    uint32_t result = pendingState;
    if (result == 2u || result == 0u || kindByte == 0x11) {
        result = ReleaseUnmarkedEntries();
        pendingState = 0u;
    }
    return result;
}

/* 0x466100 (thiscall, no arguments; ret 0): see the declaration. The predicate is ReleaseUnmarkedEntries (0x466140). Both
   branches end with al = 1 (the original's mov al, 1 before its ret). */
bool game::simulation::CFerryShip::UpdatePendingState()
{
    if (pendingState == 1u) {
        const bool done = ReleaseUnmarkedEntries();
        if (done) {
            pendingState = 0u;
        } else {
            pendingState = 2u;
            RegisterForLogicUpdate(0x10);
        }
    }
    return true;
}

/* 0x465990 (thiscall, one argument: the id; ret 4): see the declaration. Both exits of the original return with ret 4. */
void CFerryShip::NotifyUnflagged(uint32_t id)
{
    ObjectBase *const obj = CObjectList::Instance()[id];
    if (obj == nullptr) {
        return;
    }
    if (obj->HasFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25)) {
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
    FerryEntry *const begin0 = entries.first;
    int32_t count = 0;
    if (begin0 != nullptr) {
        const int32_t bytes = static_cast<int32_t>(reinterpret_cast<uint8_t *>(entries.last) - reinterpret_cast<uint8_t *>(begin0));
        count = bytes / 24;
    }
    for (int32_t i = 0; i < count; ++i) {
        FerryEntry *const entry = entries.first + i;
        const uint32_t key = entry->objectId;
        ObjectBase *const obj = CObjectList::Instance()[key];
        if (obj == nullptr) {
            continue;
        }
        if (obj->HasNoFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25)) {
            continue;
        }
        void *const *const vtable = *reinterpret_cast<void *const *const *>(target);
        reinterpret_cast<EntryFn>(vtable[0])(target, static_cast<uint32_t>(obj->kind), obj->type);
    }
}

namespace {

/* the neighbour table of the ferry's footprint: an entry of 4 bytes per index at 0x66E5BE (the count word), and the offset
   pairs 4 bytes apart from 0x66E6EC (x) and 0x66E6ED (y) (the index k of the pair; see the header) */
const uint16_t &NeighbourCountAt(uint32_t index) { return *reinterpret_cast<const uint16_t *>(EXE_ADDRESS(0x0066E5BEu) + 4u * index); }
const uint8_t &NeighbourOffsetXAt(uint32_t k) { return *reinterpret_cast<const uint8_t *>(EXE_ADDRESS(0x0066E6ECu) + 4u * k); }
const uint8_t &NeighbourOffsetYAt(uint32_t k) { return *reinterpret_cast<const uint8_t *>(EXE_ADDRESS(0x0066E6EDu) + 4u * k); }

} /* namespace */

/* 0x466030 (thiscall, two arguments: the out pointers; ret 8; see CFerryShip.hpp). The limit is the index + 1 and the
   count is the word at 0x66E5BE + 4 * index, both read once. The offset pairs are 4 bytes apart from 0x66E6ED (x at -1,
   y at 0). A candidate is in the map when both coordinates are below the width (unsigned compare). */
int32_t CFerryShip::SearchNeighbourCells(int32_t *outX, int32_t *outY)
{
    const uint32_t index = static_cast<uint32_t>(searchIndexA8);
    int32_t best = static_cast<int32_t>(index + 1u);
    const uint16_t count = NeighbourCountAt(index);
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const int32_t packed = static_cast<int>(pos);
    const int32_t x0 = static_cast<int32_t>(static_cast<uint32_t>(packed) & 0xFFFFu);
    const int32_t y0 = packed >> 16;
    for (uint32_t k = 0; k <= count; ++k) {
        const int8_t dx = static_cast<int8_t>(NeighbourOffsetXAt(k));
        const int8_t dy = static_cast<int8_t>(NeighbourOffsetYAt(k));
        const int32_t sx = x0 + dx;
        const int32_t sy = y0 + dy;
        if (static_cast<uint32_t>(sx) >= width || static_cast<uint32_t>(sy) >= width)
            continue;
        const uint32_t cell = static_cast<uint32_t>(sy) * width + static_cast<uint32_t>(sx);
        if (!engine::IsLandKind(game::map::Landscape::Get().KindAt(cell)))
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
    int32_t x = 0;
    int32_t y = 0;
    const int32_t best = SearchNeighbourCells(&x, &y);
    if (best > searchIndexA8) {
        return 0;
    }
    ObjectBase *const obj = CObjectList::Instance()[id];
    if (obj == nullptr) {
        return 0;
    }
    const uint32_t own = static_cast<uint32_t>(static_cast<int>(pos));
    const uint32_t objPos = static_cast<uint32_t>(static_cast<int>(obj->pos));
    const int32_t dx = static_cast<int32_t>(objPos & 0xFFFFu) - static_cast<int32_t>(own & 0xFFFFu);
    const int32_t dy = (static_cast<int32_t>(objPos) >> 16) - (static_cast<int32_t>(own) >> 16);
    const int32_t distance = game::map::HexDistance(dx, dy);
    if (distance >= limitAC) {
        return 0;
    }
    if (FindPathToFreeNeighbourCell(id, &x, &y) == 0) {
        return 0;
    }
    return (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
}

}

bool CC_THISCALL S4R_CFerryShip_UpdatePendingState(game::simulation::CFerryShip *self)
{
    const bool result = self->UpdatePendingState();
    S4R_NO_TAIL_JUMP();
    return result;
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

/* the stdcall helper of KindCheck for a kind other than 1 (0x46C1F0: x, y, kind; ret 0xC; not rebuilt, called by address) */
using KindRuleFn = uint8_t(CC_STDCALL *)(int32_t, int32_t, uint32_t);
const uintptr_t kKindRule = EXE_ADDRESS(0x0046C1F0);
/* the six layer offsets of the cell index (dwords at 0x681E20 + 4 * n, shared with the map code) */
const uintptr_t kLayerOffsetTable = EXE_ADDRESS(0x00681E20);

int32_t LayerOffset(uint32_t n)
{
    return *reinterpret_cast<const int32_t *>(kLayerOffsetTable + 4u * n);
}

} /* namespace */

/* 0x465E30 (thiscall, three stack arguments: the kind, the pointers to x and y; ret 0xC; bool in al): KindCheck (see the header).
   The base cell is read from the two pointers as the original does; they are written only on success. */
bool game::simulation::CFerryShip::KindCheck(uint32_t kind, int32_t *x, int32_t *y)
{
    const uint32_t index = static_cast<uint32_t>(searchIndexA8);
    const uint32_t count = NeighbourCountAt(index);
    const int32_t width = game::map::Landscape::Get().Size();
    const int32_t baseX = *x;
    const int32_t baseY = *y;
    for (uint32_t k = 0; k <= count; ++k) {
        const int32_t dx = static_cast<int8_t>(NeighbourOffsetXAt(k));
        const int32_t dy = static_cast<int8_t>(NeighbourOffsetYAt(k));
        const int32_t sx = baseX + dx;
        const int32_t sy = baseY + dy;
        if (static_cast<uint32_t>(sx) >= static_cast<uint32_t>(width) || static_cast<uint32_t>(sy) >= static_cast<uint32_t>(width))
            continue;
        const int32_t cell = sy * width + sx;

        if (kind == 1) {
            if ((game::map::Landscape::Get().CellFlags()[cell] & 1u) != 0)
                continue;
            if (game::map::Landscape::Get().CellWords()[cell] != 0)
                continue;
        } else if (reinterpret_cast<KindRuleFn>(kKindRule)(sx, sy, kind) == 0) {
            continue;
        }

        /* no entry may occupy the cell: the entry's cell plus a layer offset must equal the cell plus another one */
        bool occupied = false;
        FerryEntry *const first = entries.first;
        if (first != nullptr) {
            for (uint32_t i = 0;; ++i) {
                const int32_t entryCount =
                    static_cast<int32_t>(reinterpret_cast<uint8_t *>(entries.last) - reinterpret_cast<uint8_t *>(first)) / 24;
                if (i >= static_cast<uint32_t>(entryCount))
                    break;
                const int32_t packed = static_cast<int32_t>(first[i].packed);
                const int32_t entryCell = (packed >> 16) * width + (packed & 0xFFFF);
                for (uint32_t a = 0; a < 6 && !occupied; ++a) {
                    const int32_t shifted = entryCell + LayerOffset(a);
                    for (uint32_t b = 0; b < 6; ++b) {
                        if (shifted == cell + LayerOffset(b)) {
                            occupied = true;
                            break;
                        }
                    }
                }
                if (occupied)
                    break;
            }
        }
        if (occupied)
            continue;
        if (game::map::Landscape::Get().CellWords()[cell] != 0)
            continue;
        *x = sx;
        *y = sy;
        return true;
    }
    return false;
}

bool CC_THISCALL S4R_CFerryShip_KindCheck(game::simulation::CFerryShip *self, uint32_t kind, int32_t *x, int32_t *y)
{
    const bool result = self->KindCheck(kind, x, y);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0xC of this function */
    return result;
}

/* 0x466C70 (thiscall, no arguments; ret 0): the cursor starts at the first entry. A null table, a table with fewer than one
   entry, or a cursor at the end ends the loop. An entry whose count is above zero is passed over; any other entry is removed
   by moving the entries after it down one (CopyDown), and the end goes down by one entry, the cursor stays. */
void game::simulation::CFerryShip::CompactEntries()
{
    FerryEntry *cursor = entries.first;
    for (;;) {
        if (entries.first == nullptr || entries.Size() == 0 || cursor == entries.last)
            break;
        if (cursor->count > 0) {
            ++cursor;
            continue;
        }
        entries.CopyDown(cursor, cursor + 1);
    }
}

void CC_THISCALL S4R_CFerryShip_CompactEntries(game::simulation::CFerryShip *self)
{
    self->CompactEntries();
    S4R_NO_TAIL_JUMP();
}

/* 0x4659C0 (thiscall, no arguments; ret 0): ProcessEntries (see CFerryShip.hpp). */
void game::simulation::CFerryShip::ProcessEntries()
{
    char *self = reinterpret_cast<char *>(this);
    if (this->HasFlag(ObjectFlags::OutOfAction))
        return;
    int32_t cellA = 0;
    int32_t cellB = 0;
    const int32_t best = SearchNeighbourCells(&cellA, &cellB);
    if (best <= searchIndexA8) {
        FerryEntry *begin = entries.first;
        if (begin != nullptr) {
            FerryEntry *end = entries.last;
            const int32_t n = static_cast<int32_t>(end - begin);
            for (int32_t i = 0; i < n; ++i) {
                FerryEntry &e = begin[i];
                if (e.count <= 0 || e.flag == 0)
                    continue;
                int32_t l1 = cellA;
                int32_t l2 = cellB;
                if (!KindCheck(e.kind, &l1, &l2))
                    continue;
                if (!ObjectCheck(e.objectId, l1, l2))
                    continue;
                const int32_t amount = (e.kind == 4 && (e.subkind == 4 || e.subkind == 5)) ? 5 : 1;
                const int32_t take = e.count * amount;
                markedWeight -= take;
                entryWeight -= take;
                e.count = 0;
                e.flag = 0;
                e.packed = static_cast<uint32_t>((l1 << 16) + l2);
            }
        }
        CompactEntries();
    }
    CallNoOpSlot37(1u);
}

void CC_THISCALL S4R_CFerryShip_ProcessEntries(game::simulation::CFerryShip *self)
{
    self->ProcessEntries();
    S4R_NO_TAIL_JUMP();
}

/* 0x465110 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump (see CFerryShip.hpp). The count is the
   low byte of (last - first) / 24 in the original, so a vector of 256 or more entries writes only the low byte; that is kept. */
void game::simulation::CFerryShip::Dump(msvc6::OStream &os)
{
    CShip::Write(os);
    os << ' ' << 1u << ' ' << ' ' << static_cast<int>(markedWeight) << ' ' << ' ' << static_cast<int>(entryWeight) << ' '
       << ' ' << static_cast<int>(pendingState) << ' ' << ' ' << static_cast<int>(lastKindByte) << ' ';

    const int32_t span = static_cast<int32_t>(reinterpret_cast<uintptr_t>(entries.last) - reinterpret_cast<uintptr_t>(entries.first));
    const uint8_t count = entries.first ? static_cast<uint8_t>(span / 24) : 0;
    os << ' ' << static_cast<int>(count) << ' ';

    for (uint32_t i = 0; i < count; ++i) {
        const FerryEntry &e = entries.first[i];
        os << ' ' << static_cast<int>(e.subkind) << ' ' << ' ' << e.count << ' ' << ' ' << static_cast<int>(e.objectId) << ' '
           << ' ' << static_cast<int>(e.packed) << ' ';
        os << ' ';
        os.OutBoolByte(e.marked) << ' ';
        os << ' ' << static_cast<int>(e.kind) << ' ';
        os << ' ';
        os.OutBoolByte(e.flag) << ' ';
    }
}

void CC_THISCALL S4R_CFerryShip_Dump(game::simulation::CFerryShip *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

namespace {

/* the original's RTTI cast (__RTDynamicCast, cdecl, 0x5B03B0): the object, the offset 0, the source type (IEntity, 0x626AD8),
   the target type (IMovingEntity, 0x626D00) and isReference 0 */
using RtDynamicCastFn = void *(CC_CDECL *)(void *, long, const void *, const void *, int);
const uintptr_t kRtDynamicCast = EXE_ADDRESS(0x005B03B0);
/* the type descriptors of ReleaseUnmarkedEntries (0x466140): the vehicle cast from CVehicle to CWheeler, the settler cast from
   CSettler to CSettler */
const uintptr_t kTypeCWheeler = EXE_ADDRESS(0x0062C1B0);
const uintptr_t kTypeCSettler = EXE_ADDRESS(0x0062A048);
/* the dword per object key (indexed by the key itself, 4 bytes each) that ApplyEntries reads */
/* ReportSubkindCounts: the report word (CFerryShip::ReportWord, index 0 to 11) that gets the count of an entry, by subkind - 4
   (subkinds 4 to 63); -1 = none. The table is the original's: the byte index table at 0x466770 and the jump table at 0x46673C,
   both mapped case by case. */
constexpr int8_t kReportWordOfSubkind[0x3C] = {
    10, 11, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1,
    -1, 5, 5, 5, 6, 6,
    6, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 8, 9,
    4, 3, 2, 1, 0, -1,
    -1, -1, -1, -1, -1, -1,
    -1, -1, -1, 7, 7, 7,
};

} /* namespace */

/* 0x465B50 (thiscall, three stack arguments: the object id, cellA, cellB; ret 0xC; bool in al): ObjectCheck (see the header). The
   SEH frame of the original is not reproduced: its body has no destructor and no catch block. The event's data1 of a settler is
   the packed cell (cellB << 16) + cellA; a vehicle gets this's id in data0 and the two cells in data1 and data2. */
bool game::simulation::CFerryShip::ObjectCheck(uint32_t id, int32_t cellA, int32_t cellB)
{
    const auto rtDynamicCast = reinterpret_cast<RtDynamicCastFn>(kRtDynamicCast);
    ObjectBase *const vehicleIn = CObjectList::Instance()[id];
    ObjectBase *const vehicleCandidate =
        (vehicleIn != nullptr && (vehicleIn->kind == ObjectKind::Vehicle || vehicleIn->kind == ObjectKind::VehicleAlt)) ? vehicleIn : nullptr;
    void *const wheeler = rtDynamicCast(vehicleCandidate, 0, game::RttiTypes::CVehicle(),
                                        reinterpret_cast<const void *>(kTypeCWheeler), 0);
    if (wheeler != nullptr) {
        game::tasks::CEntityEvent ev;
        ev.vtbl = ENTITY_EVENT_VTBL;
        ev.event = 0x19;
        ev.type = 0;
        ev.data0 = static_cast<int>(this->id);
        ev.data1 = cellA;
        ev.data2 = cellB;
        reinterpret_cast<ObjectBase *>(wheeler)->CallPostEvent(&ev);
        return true;
    }

    ObjectBase *const settlerIn = CObjectList::Instance()[id];
    ObjectBase *const settlerCandidate = (settlerIn != nullptr && settlerIn->kind == ObjectKind::Settler) ? settlerIn : nullptr;
    void *const settler = rtDynamicCast(settlerCandidate, 0, reinterpret_cast<const void *>(kTypeCSettler),
                                        reinterpret_cast<const void *>(kTypeCSettler), 0);
    if (settler == nullptr)
        return false;
    game::tasks::CEntityEvent ev;
    ev.vtbl = ENTITY_EVENT_VTBL;
    ev.event = 0x19;
    ev.type = 0;
    ev.data0 = 0;
    ev.data1 = static_cast<int>((static_cast<uint32_t>(cellB) << 16) + static_cast<uint32_t>(cellA));
    ev.data2 = 0;
    reinterpret_cast<ObjectBase *>(settler)->CallPostEvent(&ev);
    return true;
}

bool CC_THISCALL S4R_CFerryShip_ObjectCheck(game::simulation::CFerryShip *self, uint32_t id, int32_t cellA, int32_t cellB)
{
    const bool result = self->ObjectCheck(id, cellA, cellB);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0xC of this function */
    return result;
}

/* 0x466140 (thiscall, no arguments; ret 0; bool in al): ReleaseUnmarkedEntries (the name is a guess; see the declaration). The
   entries are walked with the count re-read on each step. Only an entry that MarkEntry marked (byte +0x14 set) and that is not
   flagged yet (byte +0x15 clear) is handled. Its object is looked up in the table at 0x738A4C by the entry's key:
   - a vehicle (kind 2 or 4) is cast to CWheeler (__RTDynamicCast, source CVehicle 0x62C198, target CWheeler 0x62C1B0). The
     wheeler's virtual slot 50 gets its position; the position is then cleared, its logic update is released by the object
     manager (0xA32A2C, 0x476940) with its slot (+0x30) and key (word +8), its bit 15 (Held) is set, and this's slot 16 gets the key;
   - a settler (kind 1) is cast to CSettler (__RTDynamicCast, the same type twice, 0x62A048). It leaves the walker lists
     (0x526040), its cell word is cleared, bit 15 is set, it leaves the selection (CInputProcessor::RemoveId) when bit 9 is set,
     and this's slot 16 gets the key.
   When neither cast gives an object the function returns false at once. Otherwise the counter at +0xC0 gets 5 for a kind 4
   object of type 4 or 5 and 1 for any other, and the entry's flag byte is set. After the walk, when bit 9 (Selected) of the
   state word is set, this's slot 37 gets 1. The SEH frame is not reproduced: the original has no catch block. The original's
   eax on the true path is the loop counter with its low byte set to 1; the bool gives 1 for fewer than 256 entries. */
bool game::simulation::CFerryShip::ReleaseUnmarkedEntries()
{
    using Slot37Fn = void(CC_THISCALL *)(void *, uint32_t);
    using Slot50Fn = void(CC_THISCALL *)(void *, int);
    const auto rtDynamicCast = reinterpret_cast<RtDynamicCastFn>(kRtDynamicCast);
    for (uint32_t i = 0;; ++i) {
        FerryEntry *const begin = entries.first;
        if (begin == nullptr)
            break;
        const int32_t count = static_cast<int32_t>(reinterpret_cast<uint8_t *>(entries.last) - reinterpret_cast<uint8_t *>(begin)) / 24;
        if (i >= static_cast<uint32_t>(count))
            break;
        FerryEntry *const entry = begin + i;
        if (entry->marked == 0 || entry->flag != 0)
            continue;

        ObjectBase *const vehicleIn = CObjectList::Instance()[entry->objectId];
        ObjectBase *const vehicleCandidate =
            (vehicleIn != nullptr && (vehicleIn->kind == ObjectKind::Vehicle || vehicleIn->kind == ObjectKind::VehicleAlt)) ? vehicleIn : nullptr;
        void *const wheeler = rtDynamicCast(vehicleCandidate, 0, game::RttiTypes::CVehicle(),
                                            reinterpret_cast<const void *>(kTypeCWheeler), 0);

        ObjectBase *const settlerIn = CObjectList::Instance()[entry->objectId];
        ObjectBase *const settlerCandidate =
            (settlerIn != nullptr && settlerIn->kind == ObjectKind::Settler) ? settlerIn : nullptr;
        void *const settler = rtDynamicCast(settlerCandidate, 0, reinterpret_cast<const void *>(kTypeCSettler),
                                            reinterpret_cast<const void *>(kTypeCSettler), 0);

        if (wheeler == nullptr && settler == nullptr)
            return false;

        if (wheeler != nullptr) {
            ObjectBase *const w = reinterpret_cast<ObjectBase *>(wheeler);
            reinterpret_cast<Slot50Fn>(VFUNC(wheeler, 50))(wheeler, static_cast<int>(w->pos));
            const int slot = w->LogicUpdateSlot();
            const uint32_t wheelerId = w->id;
            w->pos = game::map::MapPosition(0);
            CMapObjectMgr::Current()->UnregisterFromLogicUpdate(slot, static_cast<int>(wheelerId));
            w->AddFlag(ObjectFlags::Held);
            CallNotifyObjectReleased(wheelerId);
        }

        if (settler != nullptr) {
            S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(settler));
            ObjectBase *const s = reinterpret_cast<ObjectBase *>(settler);
            game::map::Landscape::Get().CellWords()[s->CellIndex()] = 0;
            s->AddFlag(ObjectFlags::Held);
            if (s->HasFlag(ObjectFlags::Selected))
                game::CInputProcessor::Instance().RemoveId(static_cast<int>(s->id));
            CallNotifyObjectReleased(s->id);
        }

        /* the object that is counted: the settler when there is one (the original's esi), else the wheeler */
        const ObjectBase *const counted = reinterpret_cast<const ObjectBase *>(settler != nullptr ? settler : wheeler);
        const bool heavy = counted->kind == ObjectKind::VehicleAlt && (counted->type == 4 || counted->type == 5);
        markedWeight += heavy ? 5u : 1u;
        entry->flag = 1;
    }
    if (HasFlag(ObjectFlags::Selected))
        CallNoOpSlot37(1u);
    return true;
}

bool CC_THISCALL S4R_CFerryShip_ReleaseUnmarkedEntries(game::simulation::CFerryShip *self)
{
    const bool result = self->ReleaseUnmarkedEntries();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x466E30 (thiscall, one argument: the object id; ret 4; bool in al): AddFlaggedEntry (the name is a guess). MovingEntity's
   event 3 calls it on the vehicle that the event names (null when that object is not a vehicle; the original then faults on
   this, and so does this port). When the table has no object for the id the result is false. Otherwise a new entry is pushed
   at the end: kind = the object's kind byte, subkind = its type word, count 1, key = its word at +8, packed 0, marked 0, flag 0.
   The first entry whose key is the id gets its marked and flag bytes set (the search stops at the first hit). The object gets
   bit 15 (Held); the counter at +0xC0 takes 5 or 1 as in ReleaseUnmarkedEntries; when bit 9 is set, slot 37 gets 1. The SEH
   frame is not used here. The pushed entry is always found, since the table holds the object under its own id. */
bool game::simulation::CFerryShip::AddFlaggedEntry(uint32_t id)
{
    using Slot37Fn = void(CC_THISCALL *)(void *, uint32_t);
    ObjectBase *const obj = CObjectList::Instance()[id];
    if (obj == nullptr)
        return false;
    FerryEntry record{};
    record.kind = static_cast<uint32_t>(obj->kind);
    record.subkind = obj->type;
    record.count = 1;
    record.objectId = obj->id;
    entries.PushBack(record);

    FerryEntry *found = nullptr;
    for (uint32_t i = 0;; ++i) {
        FerryEntry *const begin = entries.first;
        if (begin == nullptr)
            break;
        const int32_t count = static_cast<int32_t>(reinterpret_cast<uint8_t *>(entries.last) - reinterpret_cast<uint8_t *>(begin)) / 24;
        if (i >= static_cast<uint32_t>(count))
            break;
        FerryEntry *const entry = begin + i;
        if (entry->objectId == id)
            found = entry;
        if (found != nullptr)
            break;
    }
    if (found == nullptr)
        return false;
    found->marked = 1;
    found->flag = 1;

    obj->AddFlag(ObjectFlags::Held);
    const bool heavy = obj->kind == ObjectKind::VehicleAlt && (obj->type == 4 || obj->type == 5);
    markedWeight += heavy ? 5u : 1u;
    if (HasFlag(ObjectFlags::Selected))
        CallNoOpSlot37(1u);
    return true;
}

bool CC_THISCALL S4R_CFerryShip_AddFlaggedEntry(game::simulation::CFerryShip *self, uint32_t id)
{
    const bool result = self->AddFlaggedEntry(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x465680 (thiscall, no arguments; ret 0; virtual slot 4): ApplyEntries, see CFerryShip.hpp. The SEH frame of the original is not
   reproduced: it has no catch block, and the normal path destroys nothing (the CEntityEvent temporary has no destructor call). The
   event is built field by field, as the original stores it. */
void game::simulation::CFerryShip::ApplyEntries()
{
    using Slot20Fn = void(CC_THISCALL *)(void *, void *);
    for (uint32_t i = 0;; ++i) {
        FerryEntry *const first = entries.first;
        if (first == nullptr)
            break;
        const int32_t count = static_cast<int32_t>(reinterpret_cast<uint8_t *>(entries.last) - reinterpret_cast<uint8_t *>(first)) / 24;
        if (i >= static_cast<uint32_t>(count))
            break;
        FerryEntry *const entry = first + i;
        if (entry->count <= 0)
            continue;
        if (entry->kind != 1) {
            S4R_CInputProcessor_RemoveAndKill46C350(entry->objectId);
            continue;
        }
        if (entry->flag != 0) {
            game::simulation::CMapObjectMgr::ReleaseId(static_cast<int>(entry->objectId));
            continue;
        }
        const uint32_t handle = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(game::simulation::CObjectList::Instance()[entry->objectId]));
        if (handle == 0)
            continue;
        void *const object = reinterpret_cast<RtDynamicCastFn>(kRtDynamicCast)(
            reinterpret_cast<void *>(static_cast<uintptr_t>(handle)), 0, game::RttiTypes::IEntity(),
            game::RttiTypes::IMovingEntity(), 0);
        if (object == nullptr)
            continue;

        game::tasks::CEntityEvent ev;
        ev.vtbl = ENTITY_EVENT_VTBL;
        ev.event = 7;
        ev.type = 0;
        ev.data0 = static_cast<int>(this->id);
        ev.data1 = 0;
        ev.data2 = 0;
        static_cast<ObjectBase *>(object)->CallPostEvent(&ev);
        /* the original stores the event vtable value at +4 again after the call (kept) */
        const uint32_t objectWord = *reinterpret_cast<const uint16_t *>(static_cast<const uint8_t *>(object) + 8);
        CallNotifyObjectReleased(objectWord);
    }
    /* the original's copy loop never runs (its compare is always equal), so the table is only emptied */
    entries.last = entries.first;
    game::tasks::ReleaseObjectTasks(this);
}

void CC_THISCALL S4R_CFerryShip_ApplyEntries(game::simulation::CFerryShip *self)
{
    self->ApplyEntries();
    S4R_NO_TAIL_JUMP();
}

/* 0x465820 (thiscall, one argument: the key; ret 4; virtual slot 31): EraseEntry, see CFerryShip.hpp. The SEH frame is not
   reproduced (no catch block in the original). The CEntityEvent frame is 0x24 bytes: the event (0x18) and the word the original
   writes at +0x20 (kept). The other words of the frame are not written by the original, and they are zero here. */
void game::simulation::CFerryShip::EraseEntry(uint32_t key)
{
    using Slot20Fn = void(CC_THISCALL *)(void *, void *);
    FerryEntry *found = nullptr;
    if (entries.first != nullptr) {
        const int32_t count = static_cast<int32_t>(reinterpret_cast<uint8_t *>(entries.last) - reinterpret_cast<uint8_t *>(entries.first)) / 24;
        for (uint32_t i = 0; i < static_cast<uint32_t>(count); ++i) {
            FerryEntry *const entry = entries.first + i;
            if (entry->objectId == key)
                found = entry;
        }
    }
    if (found == nullptr)
        return;
    pendingState = 0;

    struct {
        game::tasks::CEntityEvent event;
        uint32_t beyondEvent[3];
    } frame{};
    frame.event.vtbl = ENTITY_EVENT_VTBL;
    frame.event.event = 0x11;
    frame.event.type = 0xD;
    frame.event.data0 = 0;
    frame.event.data1 = static_cast<int>(pos);
    frame.event.data2 = 0;
    frame.beyondEvent[2] = 0;
    CallPostEvent(&frame.event);

    const int32_t amount = (found->kind == 4 && (found->subkind == 4 || found->subkind == 5)) ? 5 : 1;
    entryWeight -= static_cast<uint32_t>(found->count) * static_cast<uint32_t>(amount);

    if (reinterpret_cast<uintptr_t>(entries.first) > reinterpret_cast<uintptr_t>(entries.last))
        return;
    const uint32_t wanted = found->objectId;
    FerryEntry *const end = entries.last;
    FerryEntry *match = nullptr;
    for (FerryEntry *p = entries.first; reinterpret_cast<uintptr_t>(p) <= reinterpret_cast<uintptr_t>(end); ++p) {
        if (p->objectId == wanted) {
            match = p;
            break;
        }
    }
    if (match == nullptr)
        return;
    /* the original's shift: when the match is the last entry, the loop runs on past the table (kept; a bug of the original) */
    for (FerryEntry *q = match + 1; q != end; ++q)
        q[-1] = *q;
    entries.last = reinterpret_cast<FerryEntry *>(reinterpret_cast<uint8_t *>(end) - 24);
}

void CC_THISCALL S4R_CFerryShip_EraseEntry(game::simulation::CFerryShip *self, uint32_t key)
{
    self->EraseEntry(key);
    S4R_NO_TAIL_JUMP();
}

int game::simulation::CFerryShip::PanelCounterOfType(uint32_t type)
{
    const uint32_t index = type - 4u;
    return index < 0x3Cu ? kReportWordOfSubkind[index] : -1;
}

/* 0x466500 (thiscall, one stack argument: the flag; ret 4; virtual slot 37): ReportSubkindCounts, see CFerryShip.hpp. The SEH frame
   is not reproduced (no catch block in the original). The event is built the way the constructor of CEvn_Event expands. */
void game::simulation::CFerryShip::ReportSubkindCounts(uint32_t flag)
{
    ReportKind() = 0x17;
    ReportWord(10) = 0;
    ReportWord(11) = 0;
    ReportWord(0) = 0;
    ReportWord(1) = 0;
    ReportWord(2) = 0;
    ReportWord(3) = 0;
    ReportWord(4) = 0;
    ReportWord(5) = 0;
    ReportWord(6) = 0;
    ReportWord(7) = 0;
    ReportWord(8) = 0;
    ReportWord(9) = 0;

    for (uint32_t i = 0;; ++i) {
        FerryEntry *const first = entries.first;
        if (first == nullptr)
            break;
        const int32_t count = static_cast<int32_t>(reinterpret_cast<uint8_t *>(entries.last) - reinterpret_cast<uint8_t *>(first)) / 24;
        if (i >= static_cast<uint32_t>(count))
            break;
        const FerryEntry *const entry = first + i;
        if (entry->flag == 0)
            continue;
        const int reportWord = PanelCounterOfType(entry->subkind);
        if (reportWord >= 0)
            ReportWord(static_cast<unsigned>(reportWord)) += static_cast<uint32_t>(entry->count);
    }

    const unsigned eventType = static_cast<uint8_t>(flag) != 0 ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    engine::CEvn_Event ev(eventType, 0, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&game::info::CFerryLoadInfo::Instance())));
    engine::IEventEngine::Current()->SendAMessage(ev);
}

void CC_THISCALL S4R_CFerryShip_ReportSubkindCounts(game::simulation::CFerryShip *self, uint32_t flag)
{
    self->ReportSubkindCounts(flag);
    S4R_NO_TAIL_JUMP();
}

/* 0x4653E0 (thiscall, no arguments; ret 0; CFerryShip vtable slot 36): StepWalkerAndEntries (the name is a guess). The head is
   CShip's timer step (0x467730): when the timer plus 20 is below the clock, FindNearbyMarkedObject runs, a found id goes to
   AddHealthStep, and the timer becomes the clock. When the flag SelectedAux (0x400) is set, virtual slot 37 runs with 1. The kind
   byte then picks the walker work: 6 calls the walker's slot 3 with the position and AdvanceWalkResult(result, 1); 0x11 and 0x1B
   (0x1B first runs StepRecordRing) call the walker's slot 4 with the position and 0, then AdvanceWalkResult(result, 0). The
   original pushes one more value for these walker calls: slot 3 pops only its position, slot 4 pops two of its three values, so
   the extra value stays on the stack and is the flag that AdvanceWalkResult reads. It is passed here as that flag.
   Then, when OutOfAction (0x4000000) is clear, the kind byte is compared with the dword at +0xD0: equal stores it; with +0xD0 = 6
   UpdatePendingState (0x466100) runs; a kind other than 6 then stores the kind. Kind 6 walks the entries (24 bytes each, the
   count re-read each step): a live entry (count above zero, flag clear) gets its handle from the table at 0x738A4C (by its object
   id) and its object by RTTI (IMovingEntity). Without an object the entry's id goes to virtual slot 16 and the entry is spent and
   the function ends without the store. With an object, a CEntityEvent (event 7, data0 = this's word at +8) goes to its slot 20
   and this's slot 16 gets the object's word at +8; the entry is then spent (count and the marked byte cleared) and the counter
   at +0xC4 goes down by its count times 5 (kind 4 with subkind 4 or 5) or 1. The end runs 0x466C70 (the compact) and stores the
   kind into +0xD0. The SEH frame of the original (no catch block) is not reproduced. */
void game::simulation::CFerryShip::StepWalkerAndEntries()
{
    const uint32_t clock = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    const uint32_t timer = timerA4;
    if (timer + 0x14u < clock) {
        const uint32_t id = FindNearbyMarkedObject();
        if (id != 0)
            AddHealthStep(id);
        timerA4 = clock;
    }
    if (HasFlag(ObjectFlags::SelectedAux))
        CallNoOpSlot37(1u);

    const uint8_t kind = kindByte;
    if (kind == 6) {
        const uint32_t pos = static_cast<uint32_t>(static_cast<int>(this->pos));
        const uint32_t result = static_cast<uint32_t>(walker->CallWalk(static_cast<int>(pos)));
        AdvanceWalkResult(result, 1u);
    } else if (kind == 0x11 || kind == 0x1B) {
        if (kind == 0x1B)
            StepRecordRing();
        const uint32_t pos = static_cast<uint32_t>(static_cast<int>(this->pos));
        const uint32_t result = static_cast<uint32_t>(walker->CallScan(static_cast<int>(pos), 0));
        AdvanceWalkResult(result, 0u);
    }

    if (HasFlag(ObjectFlags::OutOfAction))
        return;
    const uint32_t previous = lastKindByte;
    if (static_cast<uint32_t>(kindByte) == previous) {
        lastKindByte = kindByte;
        return;
    }
    if (previous == 6)
        UpdatePendingState();
    if (kindByte != 6) {
        lastKindByte = kindByte;
        return;
    }

    using Slot20Fn = void(CC_THISCALL *)(void *, void *);
    for (uint32_t i = 0;; ++i) {
        FerryEntry *const first = entries.first;
        if (first == nullptr)
            break;
        const int32_t count = static_cast<int32_t>(reinterpret_cast<uint8_t *>(entries.last) - reinterpret_cast<uint8_t *>(first)) / 24;
        if (i >= static_cast<uint32_t>(count))
            break;
        FerryEntry *const entry = first + i;
        if (entry->count <= 0 || entry->flag != 0)
            continue;
        const uint32_t handle = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(game::simulation::CObjectList::Instance()[entry->objectId]));
        if (handle == 0)
            return;
        void *const object = reinterpret_cast<RtDynamicCastFn>(kRtDynamicCast)(
            reinterpret_cast<void *>(static_cast<uintptr_t>(handle)), 0, game::RttiTypes::IEntity(),
            game::RttiTypes::IMovingEntity(), 0);
        if (object == nullptr) {
            CallNotifyObjectReleased(entry->objectId);
        } else {
            game::tasks::CEntityEvent ev;
            ev.vtbl = ENTITY_EVENT_VTBL;
            ev.event = 7;
            ev.type = 0;
            ev.data0 = static_cast<int>(this->id);
            ev.data1 = 0;
            ev.data2 = 0;
            static_cast<ObjectBase *>(object)->CallPostEvent(&ev);
            const uint32_t objectWord = *reinterpret_cast<const uint16_t *>(static_cast<const uint8_t *>(object) + 8);
            CallNotifyObjectReleased(objectWord);
        }
        /* the entry is spent: its counter goes down (kind 4 with subkind 4 or 5 counts five times) */
        const uint32_t factor = (entry->kind == 4 && (entry->subkind == 4 || entry->subkind == 5)) ? 5u : 1u;
        entryWeight -= static_cast<uint32_t>(entry->count) * factor;
        entry->count = 0;
        entry->marked = 0;
        if (object == nullptr)
            return;
    }
    CompactEntries();
    lastKindByte = kindByte;
}

void CC_THISCALL S4R_CFerryShip_StepWalkerAndEntries(game::simulation::CFerryShip *self)
{
    self->StepWalkerAndEntries();
    S4R_NO_TAIL_JUMP();
}

namespace game::simulation {

/* 0x466840 (thiscall, one argument: the object id; ret 4; returns a code in eax): TryTakeObject, see CFerryShip.hpp. The
   SEH frame of the original (handler 0x5B3FB0, state -1 for the whole body, no unwind action and no catch block) is not
   reproduced. The event 0x18 goes to the object before the cell search and the event 0x11 to the ferry after it; that order
   is kept. The guard is CJobGate::CanAdd (0x466C10): the ferry's counters +0xC0, +0xC4 and +0xC8 have the same offsets there. */
int32_t CFerryShip::TryTakeObject(uint32_t id)
{
    if (!HasFlag(ObjectFlags::Bit25))
        return 2;

    const auto rtDynamicCast = reinterpret_cast<RtDynamicCastFn>(kRtDynamicCast);
    ObjectBase *const listed = CObjectList::Instance()[id];
    ObjectBase *const vehicleCandidate =
        (listed != nullptr && (listed->kind == ObjectKind::Vehicle || listed->kind == ObjectKind::VehicleAlt)) ? listed : nullptr;
    void *const vehicle = rtDynamicCast(vehicleCandidate, 0, game::RttiTypes::CVehicle(),
                                        reinterpret_cast<const void *>(kTypeCWheeler), 0);
    ObjectBase *const settlerCandidate = (listed != nullptr && listed->kind == ObjectKind::Settler) ? listed : nullptr;
    void *const settler = rtDynamicCast(settlerCandidate, 0, reinterpret_cast<const void *>(kTypeCSettler),
                                        reinterpret_cast<const void *>(kTypeCSettler), 0);

    /* a settler is preferred over a vehicle; neither gives the refusal code 2 */
    void *target = nullptr;
    if (settler != nullptr)
        target = settler;
    else if (vehicle != nullptr)
        target = vehicle;
    else
        return 2;
    ObjectBase *const object = reinterpret_cast<ObjectBase *>(target);

    if (!reinterpret_cast<game::jobs::CJobGate *>(this)->CanAdd(static_cast<unsigned>(object->kind), object->type))
        return 3;
    /* the owner is the high nibble of the byte at +0x20 */
    if (((object->playerAndRace ^ playerAndRace) & 0xF0u) != 0)
        return 4;
    using Slot18Fn = unsigned(CC_THISCALL *)(ObjectBase *, int);
    if (reinterpret_cast<Slot18Fn>(VFUNC(object, 18))(object, 0) != 0)
        return 4;
    if (HasEntryWithKey(static_cast<uint32_t>(object->id)))
        return 4;

    const uint32_t pickedPacked = CallPickNearbyCell(static_cast<uint32_t>(object->kind), id);
    if (pickedPacked == 0)
        return 2;
    int32_t x = static_cast<int32_t>(pickedPacked & 0xFFFFu);
    int32_t y = static_cast<int32_t>(pickedPacked) >> 16;

    game::tasks::CEntityEvent ev;
    ev.vtbl = ENTITY_EVENT_VTBL;
    ev.event = 0x18;
    ev.type = 0;
    ev.data0 = static_cast<int>(this->id);
    ev.data1 = x;
    ev.data2 = y;
    object->CallPostEvent(&ev);

    /* the first neighbour offset (count + 1 of them; the count is the word at 0x66E5E6, the entry of index 10, not
       searchIndexA8) whose cell lies in the map and whose kind byte is 8 or less takes the cell */
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint32_t neighbourCount = NeighbourCountAt(10u);
    bool cellFound = false;
    for (uint32_t k = 0; k <= neighbourCount && !cellFound; ++k) {
        const int32_t sx = x + static_cast<int8_t>(NeighbourOffsetXAt(k));
        const int32_t sy = y + static_cast<int8_t>(NeighbourOffsetYAt(k));
        if (static_cast<uint32_t>(sx) >= width || static_cast<uint32_t>(sy) >= width)
            continue;
        const uint32_t cell = static_cast<uint32_t>(sy) * width + static_cast<uint32_t>(sx);
        if (static_cast<uint8_t>(game::map::Landscape::Get().KindAt(cell)) > 8u)
            continue;
        x = sx;
        y = sy;
        cellFound = true;
    }

    const uint32_t packedCell = (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
    game::tasks::CEntityEvent frame;
    frame.vtbl = ENTITY_EVENT_VTBL;
    frame.event = 0x11;
    frame.type = 0xD;
    frame.data0 = 0;
    frame.data1 = static_cast<int>(packedCell);
    frame.data2 = 0;
    CallPostEvent(&frame);

    /* the pending state is 2 when the ferry stands on the cell, else 1 */
    const int32_t positionPacked = static_cast<int32_t>(pos);
    const bool atCell = (static_cast<uint32_t>(positionPacked) & 0xFFFFu) == static_cast<uint32_t>(x) && (positionPacked >> 16) == y;
    pendingState = atCell ? 2u : 1u;

    FerryEntry record{};
    record.kind = static_cast<uint32_t>(object->kind);
    record.subkind = object->type;
    record.count = 1;
    record.objectId = object->id;
    entries.PushBack(record);

    const bool heavy = object->kind == ObjectKind::VehicleAlt && (object->type == 4 || object->type == 5);
    entryWeight += heavy ? 5u : 1u;
    return 0;
}

} /* namespace game::simulation */

int32_t CC_THISCALL S4R_CFerryShip_TryTakeObject(game::simulation::CFerryShip *self, uint32_t id)
{
    const int32_t result = self->TryTakeObject(id);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

namespace game::simulation {

/* 0x464E40 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct, see CFerryShip.hpp */
CFerryShip *CFerryShip::Construct(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading,
                                  uint32_t finished)
{
    CShip::Construct(x, y, player, id, type, heading, finished);
    searchIndexA8 = 10;
    limitAC = 50;
    entries.alloc = static_cast<uint8_t>(finished);
    entries.first = nullptr;
    entries.last = nullptr;
    entries.end = nullptr;
    markedWeight = 0;
    entryWeight = 0;
    dwordC8 = 0xF;
    pendingState = 0;
    lastKindByte = kindByte;
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005CA328));
    return this;
}

namespace {

/* the low byte of a 16-bit stream value (the original reads a short and keeps its low byte) */
uint8_t ReadLowByteOfShort(msvc6::IStream &stream)
{
    int16_t value = 0;
    stream >> &value;
    return static_cast<uint8_t>(value);
}

}

/* 0x464F50 (thiscall, one argument: the stream; ret 4; returns this): the load constructor, see CFerryShip.hpp. The entry
   records are 24 bytes and are read in the order of FerryEntry's dump: subkind, count, object id, packed, marked, kind, flag. */
CFerryShip *CFerryShip::ConstructForLoad(msvc6::IStream &stream)
{
    CShip::ConstructForLoad(stream);
    msvc6::UnwindGuard onShip([this] { S4R_CShip_Dtor(this); }); /* state 0: the ship destructor body */
    searchIndexA8 = 10;
    limitAC = 50;
    const uint8_t allocByte = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(&stream));
    entries.Construct(&allocByte);
    msvc6::UnwindGuard onEntries([this] {                       /* state 1: the entry block is freed, the vector cleared */
        msvc6::OperatorDelete(entries.first);
        entries.first = nullptr;
        entries.last = nullptr;
        entries.end = nullptr;
    });
    dwordC8 = 0xF;
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005CA328));

    unsigned version = 0;
    stream >> &version;
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();

    /* the ints are read into the fields themselves, as the original does (a failed read keeps the field's value) */
    stream >> reinterpret_cast<int32_t *>(&markedWeight);
    stream >> reinterpret_cast<int32_t *>(&entryWeight);
    pendingState = ReadLowByteOfShort(stream);
    stream >> reinterpret_cast<int32_t *>(&lastKindByte);

    const unsigned count = ReadLowByteOfShort(stream);
    for (unsigned i = 0; i < count; ++i) {
        int32_t subkind = 0;
        int32_t entryCount = 0;
        int32_t objectId = 0;
        int32_t packed = 0;
        bool marked = false;
        int32_t kind = 0;
        bool flag = false;
        stream >> &subkind;
        stream >> &entryCount;
        stream >> &objectId;
        stream >> &packed;
        stream >> &marked;
        stream >> &kind;
        stream >> &flag;
        FerryEntry record{};
        record.kind = static_cast<uint32_t>(kind);
        record.subkind = static_cast<uint32_t>(subkind);
        record.count = entryCount;
        record.objectId = static_cast<uint32_t>(objectId);
        record.packed = static_cast<uint32_t>(packed);
        record.marked = marked ? 1 : 0;
        record.flag = flag ? 1 : 0;
        entries.PushBack(record);
    }
    onEntries.Dismiss();
    onShip.Dismiss();
    return this;
}

/* 0x466D10 (thiscall, one argument: the key; ret 4; returns bool): HasEntryWithKey */
bool CFerryShip::HasEntryWithKey(uint32_t key)
{
    const unsigned count = entries.Size();
    for (unsigned i = 0; i < count; ++i) {
        if (entries.first[i].objectId == key)
            return true;
    }
    return false;
}

} /* namespace game::simulation */

game::simulation::CFerryShip *CC_THISCALL S4R_CFerryShip_Construct(game::simulation::CFerryShip *self, int32_t x, uint32_t y,
                                                                   uint32_t player, uint32_t id, uint32_t type, uint32_t heading,
                                                                   uint32_t finished)
{
    self->Construct(x, y, player, id, type, heading, finished);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x1C of this function */
    return self;
}

game::simulation::CFerryShip *CC_THISCALL S4R_CFerryShip_ConstructForLoad(game::simulation::CFerryShip *self, void *stream)
{
    game::simulation::CFerryShip *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

bool CC_THISCALL S4R_CFerryShip_HasEntryWithKey(game::simulation::CFerryShip *self, uint32_t key)
{
    const bool found = self->HasEntryWithKey(key);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return found;
}
