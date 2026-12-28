/* game/CGroupMgr.cpp - the indexing slots 3 and 4 of CGroupMgr (0x474650, 0x474680), see game/CGroupMgr.hpp */
#include "engine/ExeImage.hpp"
#include "game/map/TileRecord.hpp"
#include "game/movement/WalkTables.hpp"
#include "s4.h"
#include "game/RttiTypes.hpp"
#include "game/CGroupMgr.hpp"
#include "io/stream/CMemStream.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/CPlayerManager.hpp"
#include "game/info/CGroupSideBarInfo.hpp"
#include "game/info/CMagicSpellSideBarInfo.hpp"
#include "game/statistics/CStatistic.hpp"
#include "engine/IEventEngine.hpp"
#include "game/map/Landscape.hpp"
#include "game/movement/CWalkingCatapult.hpp"
#include "game/roles/settlers/CCarrierRole.hpp"

using game::simulation::SettlerKind;

static_assert(offsetof(CGroupMgr::DispatchRecord, flags) == 0x0C, "DispatchRecord::flags");
static_assert(offsetof(CGroupMgr::DispatchRecord, pos) == 0x10, "DispatchRecord::pos");
static_assert(offsetof(CGroupMgr::DispatchRecord, target) == 0x14, "DispatchRecord::target");
static_assert(offsetof(CGroupMgr::CellList, count) == 0x00, "CellList::count");
static_assert(offsetof(CGroupMgr::CellList, index) == 0x04, "CellList::index");
static_assert(offsetof(CGroupMgr::CellList, cells) == 0x08, "CellList::cells");

namespace {

/* an object of the dispatch: it exists, its flags (+0x14) have bit 0x2000000 set (Bit25) and bit 0x8000 clear (Held) */
bool IsUsableForDispatch(game::simulation::ObjectBase *obj)
{
    return obj != nullptr && obj->HasFlag(game::simulation::ObjectFlags::Bit25) && obj->HasNoFlag(game::simulation::ObjectFlags::Held);
}

/* the object's virtual slot 20 with the record (the task handler of the object) */
void SendDispatchRecord(game::simulation::ObjectBase *obj, CGroupMgr::DispatchRecord *record)
{
    static_cast<game::simulation::ObjectBase *>(obj)->CallPostEvent(record);
}

/* the type descriptors of the two targets of the side bar commands (the source is game::RttiTypes::InfoExchange) */
const uintptr_t kTdCGroupSideBarInfo = EXE_ADDRESS(0x0062C8E0u);
const uintptr_t kTdCMagicSpellSideBarInfo = EXE_ADDRESS(0x0062C900u);

/* __RTDynamicCast (0x5B03B0, cdecl; no virtual base offset): the object as the target type, or null */
void *RttiCast(void *object, uintptr_t target)
{
    return msvc6::RTDynamicCast(
        object, 0, game::RttiTypes::InfoExchange(), reinterpret_cast<const void *>(target), 0);
}

/* the end of 0x4749F0 and 0x474B50: the event 0x25E (flag set) or 0x25F goes to the event engine when there is one, with the info
   record as its lParam. The original's stack copy has a dword more at +0x20 that the event does not use; it is not reproduced. */
void SendSideBarEvent(void *info, uint8_t flag)
{
    engine::IEventEngine *events = engine::IEventEngine::Current();
    if (events == nullptr) {
        return;
    }
    const unsigned type = flag != 0 ? engine::EvnEventType::kInfoSubPanelRefresh : engine::EvnEventType::kInfoSubPanelOpen;
    engine::CEvn_Event ev(type, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(info)));
    events->SendAMessage(ev);
}

} /* namespace */

/* 0x4743D0 (fastcall: x in ecx, y in edx; ret 0): the low word of the dword at 0x9040FC + 20 * id, id = the word of the cell (x, y)
   in the cell map at 0x681DFC (row width: the int at 0x6829A8). No bounds check: the caller checks the cell. */
uint32_t CGroupMgr::CellList::CellValue(int32_t x, int32_t y)
{
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint16_t *const cellWords = game::map::Landscape::Get().TileIds();
    const uint32_t id = cellWords[static_cast<uint32_t>(y) * width + static_cast<uint32_t>(x)];
    return game::map::TileRecord::At(id).SectorKey();
}

/* 0x474400 (fastcall: x in ecx, y in edx; ret 0): as CellValue, with the cell map at 0x9A4128; a word of 0x8000 or more is id 0. */
uint32_t CGroupMgr::CellList::MaskedCellValue(int32_t x, int32_t y)
{
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint16_t *const cellWords = game::movement::CWalkingCatapult::CatapultIndex();
    uint32_t id = cellWords[static_cast<uint32_t>(y) * width + static_cast<uint32_t>(x)];
    if (id >= 0x8000u) {
        id = 0u;
    }
    return game::map::TileRecord::At(id).SectorKey();
}

/* 0x474440 (thiscall on the list, ecx; x, y, count, mode and target as stack arguments; ret 0x14; eax is the list, which no caller
   reads). The list gets the start cell (x, y) at cells[0]. Let value be CellValue (mode bit 1 clear) or MaskedCellValue, and
   targetValue = value(target) when target > 0, else 0 (target = (y << 16) + x). When value(x, y) > 0 and equals targetValue, the cells are
   those around (x, y) (the second loop). Otherwise, targetValue > 0 and mode bit 0 set: the first search takes the first cell
   (x + dx, y + dy) of the spiral table at 0x66E6EC (k = 0 to the word at 0x66E5FA) whose value is targetValue (inside the map, both
   coordinates unsigned below the width); it becomes cells[0] and the anchor of the second loop; none found: the list stays
   with its start cell and count 0. The second loop (when count > 1, count clamped to 100): the cells 1.. are
   the anchor + 2 * (dx, dy) of the table entries 1 to 99 (4 bytes each at 0x66E6F0), inside the map and with value targetValue;
   the loop ends when the list holds count cells or the table ends. The count written is the number of cells less one (the
   cells are not written when count is 1 or less). The original's exception frame is not used by the body (no catch). */
CGroupMgr::CellList *CGroupMgr::CellList::Fill(int32_t x, int32_t y, int32_t cellCount, uint32_t mode, int32_t target)
{
    using ValueFn = uint32_t (*)(int32_t, int32_t);
    const ValueFn value = (mode & 2u) != 0u ? &MaskedCellValue : &CellValue;
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());

    count = 0;
    index = 0;
    cells[0] = (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);

    const int32_t startValue = static_cast<int32_t>(value(x, y));
    const int32_t targetValue = target > 0 ? static_cast<int32_t>(value(target & 0xFFFF, target >> 16)) : 0;

    int32_t anchorX = x;
    int32_t anchorY = y;
    if (!(startValue > 0 && startValue == targetValue)) {
        if (targetValue <= 0 || (mode & 1u) == 0u) {
            return this;
        }
        const uint32_t searchCount = game::roles::settlers::CCarrierRole::SearchCount();
        bool found = false;
        for (uint32_t k = 0; k <= searchCount && !found; ++k) {
            const int8_t *const offsets = game::movement::WalkTables::Spiral() + 4u * k;
            const int32_t candX = x + offsets[0];
            const int32_t candY = y + offsets[1];
            if (static_cast<uint32_t>(candX) < width && static_cast<uint32_t>(candY) < width &&
                static_cast<int32_t>(value(candX, candY)) == targetValue) {
                cells[0] = (static_cast<uint32_t>(candY) << 16) + static_cast<uint32_t>(candX);
                anchorX = candX;
                anchorY = candY;
                found = true;
            }
        }
        if (!found) {
            return this;
        }
    }

    if (cellCount <= 1) {
        return this;
    }
    const int32_t limit = cellCount > 100 ? 100 : cellCount;
    int32_t n = 1;
    for (uint32_t j = 0; j < 99u; ++j) {
        const int8_t *const offsets = game::movement::WalkTables::Spiral() + 4u * (j + 1u);
        const int32_t candX = anchorX + 2 * static_cast<int32_t>(offsets[0]);
        const int32_t candY = anchorY + 2 * static_cast<int32_t>(offsets[1]);
        if (static_cast<uint32_t>(candX) < width && static_cast<uint32_t>(candY) < width &&
            static_cast<int32_t>(value(candX, candY)) == targetValue) {
            cells[n] = (static_cast<uint32_t>(candY) << 16) + static_cast<uint32_t>(candX);
            ++n;
        }
        if (n >= limit) {
            break;
        }
    }
    count = n - 1;
    return this;
}

/* 0x474440 hook entry (thiscall on the list; five stack arguments; ret 0x14; returns the list) */
CGroupMgr::CellList *CC_THISCALL S4R_CGroupMgr_FillCells(CGroupMgr::CellList *self, int32_t x, int32_t y, int32_t count, uint32_t mode, int32_t target)
{
    CGroupMgr::CellList *const result = self->Fill(x, y, count, mode, target);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4743D0 hook entry (fastcall; ret 0) */
uint32_t CC_FASTCALL S4R_CGroupMgr_CellValue(int32_t x, int32_t y)
{
    const uint32_t result = CGroupMgr::CellList::CellValue(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x474400 hook entry (fastcall; ret 0) */
uint32_t CC_FASTCALL S4R_CGroupMgr_MaskedCellValue(int32_t x, int32_t y)
{
    const uint32_t result = CGroupMgr::CellList::MaskedCellValue(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the entries are 204 bytes (0xCC) apart from +0x68 */
int32_t CGroupMgr::ValueAt68(uint32_t a, uint32_t b)
{
    return *reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(this) + 0x68 + EntryIndex(a, b) * 0xCC);
}

uint8_t *CGroupMgr::AddressAt6C(uint32_t a, uint32_t b)
{
    return reinterpret_cast<uint8_t *>(this) + 0x6C + EntryIndex(a, b) * 0xCC;
}

int32_t CC_THISCALL S4R_CGroupMgr_ValueAt68(CGroupMgr *self, uint32_t a, uint32_t b)
{
    int32_t value = self->ValueAt68(a, b);
    S4R_NO_TAIL_JUMP();
    return value;
}

/* 0x4749F0 (thiscall on the manager at 0x733B00, ecx; three stack arguments; ret 0xC). The original's eax at the return is not
   reproduced: the callers (the CLogic callback of the side bar, typed void, and the register handler) do not read it. The original's
   EH frame is not reproduced: its only unwind action is the frame's own removal, no local object needs destroying. */
void CGroupMgr::FillGroupSideBar(void *exchange, uint8_t flag, uint32_t unused)
{
    (void)unused;
    auto *info = static_cast<game::info::CGroupSideBarInfo *>(RttiCast(exchange, kTdCGroupSideBarInfo));
    if (info == nullptr) {
        return;
    }
    info->Reset();  /* the original's virtual slot 0 (Reset) on the info */
    const uint32_t player = static_cast<uint32_t>(game::CPlayerManager::LocalPlayer());
    /* the ten states follow the info's +8 dword by dword (zero from Reset when not set); the tenth lies past the record's 0x2C
       bytes (the original writes there too: bug of the original kept) */
    uint32_t *state = reinterpret_cast<uint32_t *>(info->bytes08);
    for (uint32_t b = 1; b <= 10; ++b, ++state) {
        if (ValueAt68(player, b) <= 0) {
            continue;
        }
        const uint16_t id = *reinterpret_cast<const uint16_t *>(AddressAt6C(player, b));
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
        if (obj == nullptr) {
            continue;
        }
        switch (obj->FlagClass()) {
        case game::simulation::ObjectClass::Swordsman: case game::simulation::ObjectClass::Bowman: case game::simulation::ObjectClass::SpecialUnit: case game::simulation::ObjectClass::SquadLeader: case game::simulation::ObjectClass::Priest:
            *state = 1;
            break;
        case game::simulation::ObjectClass::Specialist:
            *state = 2;
            break;
        case game::simulation::ObjectClass::Warship: case game::simulation::ObjectClass::TransportShip:
            *state = 3;
            break;
        default: /* war machines, carts and the others: the state stays */
            break;
        }
    }
    info->kind = 0x19;
    SendSideBarEvent(info, flag);
}

/* 0x474B50 (three stack arguments, ret 0xC; ecx is not read, so static; the original's EH frame is not reproduced, see
   FillGroupSideBar). The three cdecl helpers are called by address in the original's order: 0x4B7540 (player, i, 0), 0x4B7310
   (player, i), 0x4B72F0 (player). */
void CGroupMgr::FillMagicSpellSideBar(void *exchange, uint8_t flag, uint32_t unused)
{
    (void)unused;
    auto *info = static_cast<game::info::CMagicSpellSideBarInfo *>(RttiCast(exchange, kTdCMagicSpellSideBarInfo));
    if (info == nullptr) {
        return;
    }
    info->Reset();
    const int32_t player = game::CPlayerManager::LocalPlayer();
    for (uint32_t i = 0; i < 8; ++i) {
        game::info::CMagicSpellSideBarInfo::Entry &entry = info->entries[i];
        entry.index = i;
        entry.first = static_cast<uint32_t>(game::statistics::CStatistic::SlotCount(static_cast<uint32_t>(player), i, 0u));
        const uint32_t second = static_cast<uint32_t>(game::statistics::CStatistic::SlotWordOrOne(static_cast<uint32_t>(player), i));
        const int32_t divisor = S4R_PlayerMana(player); /* 0x4B72F0 */
        entry.second = second;
        /* imul by 100 with no shift, then a signed division; a divisor that is not positive gives 0 */
        entry.quotient = divisor > 0 ? static_cast<int32_t>(second * 100u) / divisor : 0;
    }
    info->kind = 0x1A;
    SendSideBarEvent(info, flag);
}

uint8_t *CC_THISCALL S4R_CGroupMgr_AddressAt6C(CGroupMgr *self, uint32_t a, uint32_t b)
{
    uint8_t *address = self->AddressAt6C(a, b);
    S4R_NO_TAIL_JUMP();
    return address;
}

/* the flags are one byte each at +4 (99 of them); the entries follow from +0x68 */
void CGroupMgr::DrainEntry(uint32_t a, uint32_t b)
{
    uint8_t *entry = reinterpret_cast<uint8_t *>(this) + 0x68 + EntryIndex(a, b) * 0xCC;
    int32_t *count = reinterpret_cast<int32_t *>(entry);
    while (*count > 0) {
        int32_t old = *count;
        uint16_t word = *reinterpret_cast<uint16_t *>(entry + 2 + 2 * old);
        CallRemoveWord(a, b, word);
        if (*count >= old)
            --*count;
        if (*count <= 0)
            break;
    }
}

void CGroupMgr::Load(CGroupMgr *group, io::stream::CMemStream *ar)
{
    group->CallClearEntries();
    ar->ReadDwordExpect(0x3257F159);
    ar->ReadIndex(1, 1);
    ar->ReadIndex(10, 10);
    ar->ReadIndex(100, 100);
    uint8_t *base = reinterpret_cast<uint8_t *>(group);
    for (uint32_t g = 0; g < 9; ++g) {
        for (uint32_t i = 0; i < 11; ++i) {
            uint32_t idx = EntryIndex(g, i);
            base[4 + idx] = static_cast<uint8_t>(ar->ReadIndex(0, 0xFF));
            uint8_t *entry = base + 0x68 + idx * 0xCC;
            int32_t *count = reinterpret_cast<int32_t *>(entry);
            uint32_t words = ar->ReadIndex(0, 0x64);
            for (uint32_t k = 0; k < words; ++k) {
                uint16_t word = static_cast<uint16_t>(ar->ReadIndex(0, 0xFFFF));
                *reinterpret_cast<uint16_t *>(entry + 4 + 2 * *count) = word;
                *count += 1;
            }
        }
    }
    ar->ReadDwordExpect(0x3257F151);
}

void CGroupMgr::Save(CGroupMgr *group, io::stream::CMemStream *ar)
{
    ar->WriteTag(0x3257F159);
    ar->WriteDword(1);
    ar->WriteDword(10);
    ar->WriteDword(100);
    uint8_t *base = reinterpret_cast<uint8_t *>(group);
    for (uint32_t g = 0; g < 9; ++g) {
        for (uint32_t i = 0; i < 11; ++i) {
            uint32_t idx = EntryIndex(g, i);
            ar->WriteDword(base[4 + idx]);
            uint8_t *entry = base + 0x68 + idx * 0xCC;
            int32_t count = *reinterpret_cast<int32_t *>(entry);
            ar->WriteDword(static_cast<uint32_t>(count));
            for (int32_t k = 0; k < count; ++k)
                ar->WriteDword(*reinterpret_cast<uint16_t *>(entry + 4 + 2 * k));
        }
    }
    ar->WriteTag(0x3257F151);
}

/* 0x474C70 (vtable slot 10; see CGroupMgr.hpp). The original's EH frame (handler 0x5B47A6) has no try block; its two cleanups only
   store the vtable 0x5C2524 into the record (0x41A220, no other effect), so the rebuild has no frame. Each record is written fresh
   for each object, as the original rewrites its fields per object. */
void CGroupMgr::DispatchTasks(int32_t count, const uint16_t *ids, uint32_t x, uint32_t y, uint32_t flags)
{
    static void *const kTaskVtable = reinterpret_cast<void *>(static_cast<uintptr_t>(EXE_ADDRESS(0x005C2524)));
    if (count <= 0 || ids == nullptr)
        return;

    game::simulation::CObjectList &objects = game::simulation::CObjectList::Instance();
    int32_t first = 0;
    game::simulation::ObjectBase *firstObj = objects[ids[0]];
    while (!IsUsableForDispatch(firstObj)) {
        ++first;
        if (first >= count)
            return;
        firstObj = objects[ids[first]];
    }

    if ((flags & 8u) != 0) {
        /* the flags path: every usable object from the first one on gets the record with no walk */
        for (int32_t i = first; i < count; ++i) {
            game::simulation::ObjectBase *obj = objects[ids[i]];
            if (!IsUsableForDispatch(obj))
                continue;
            CGroupMgr::DispatchRecord record = {kTaskVtable, 0x11, 0xD, flags, 0u, 0u};
            SendDispatchRecord(obj, &record);
        }
        return;
    }

    /* the walk path: the cell list fills from (x, y); the mode is 3 for kind 4, else 1 (the byte at +0xA) */
    const uint32_t mode = static_cast<uint8_t>(firstObj->kind) == 4 ? 3u : 1u;
    CGroupMgr::CellList list;
    list.Fill(static_cast<int32_t>(x), static_cast<int32_t>(y), count, mode, static_cast<int32_t>(firstObj->pos));

    const uint32_t target = (y << 16) + x;
    int32_t remaining = count - first;
    const uint16_t *cell = ids + first;
    do {
        game::simulation::ObjectBase *obj = objects[*cell];
        if (IsUsableForDispatch(obj)) {
            const int32_t index = list.index;
            const uint32_t pos = list.cells[index];
            list.index = index < list.count ? index + 1 : 0;
            CGroupMgr::DispatchRecord record = {kTaskVtable, 0x11, 0xD, flags, pos, target};
            SendDispatchRecord(obj, &record);
        }
        ++cell;
    } while (--remaining != 0);
}

bool CGroupMgr::AddWord(uint32_t group, uint32_t index, uint32_t kind)
{
    game::simulation::CObjectList &objects = game::simulation::CObjectList::Instance();
    game::simulation::ObjectBase *table = objects[kind];
    if (table == nullptr)
        return false;
    if (table->Player() != group)
        return false;
    uint32_t bit = 1u << index;
    typedef uint32_t(CC_THISCALL * MaskFn)(void *);
    typedef uint32_t(CC_THISCALL * ResultFn)(void *, uint32_t);
    typedef void(CC_THISCALL * VoidFn)(void *, uint32_t);
    uint32_t mask = reinterpret_cast<MaskFn>(VFUNC(table, 21))(table);
    if ((bit & mask) != 0)
        return false;

    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    uint32_t idx = EntryIndex(group, index);
    uint8_t *entry = self + 0x68 + idx * 0xCC;
    int32_t *count = reinterpret_cast<int32_t *>(entry);
    if (*count >= 0x64)
        return false;

    bool special = table->settlerKind == SettlerKind::Squadleader && (static_cast<uint8_t>(table->kind) & 1) != 0;
    if (!special) {
        uint32_t result = reinterpret_cast<ResultFn>(VFUNC(table, 23))(table, bit);
        if ((bit & result) == 0)
            return false;
    } else {
        uint8_t *flag = self + 4 + idx;
        if ((*flag & 1) != 0)
            return false;
        if (mask != 0)
            return false;
        reinterpret_cast<VoidFn>(VFUNC(table, 22))(table, (index << 12) | bit);
        int32_t words = *count;
        for (int32_t i = 0; i < words; ++i) {
            uint16_t word = *reinterpret_cast<uint16_t *>(entry + 4 + 2 * i);
            void *other = objects[word];
            if (other != nullptr)
                reinterpret_cast<VoidFn>(VFUNC(other, 23))(other, 0x800);
        }
        *flag = static_cast<uint8_t>(*flag | 1);
    }

    int32_t n = *count;
    *reinterpret_cast<uint16_t *>(entry + 4 + 2 * n) = static_cast<uint16_t>(kind);
    *count = n + 1;
    return true;
}

bool CGroupMgr::RemoveWord(uint32_t group, uint32_t index, uint32_t kind)
{
    game::simulation::CObjectList &objects = game::simulation::CObjectList::Instance();
    game::simulation::ObjectBase *table = objects[kind];
    if (table == nullptr)
        return false;
    if (table->Player() != group)
        return false;
    uint32_t bit = 1u << index;
    typedef uint32_t(CC_THISCALL * MaskFn)(void *);
    if ((bit & reinterpret_cast<MaskFn>(VFUNC(table, 21))(table)) == 0)
        return false;

    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    uint32_t idx = EntryIndex(group, index);
    uint8_t *entry = self + 0x68 + idx * 0xCC;
    int32_t *count = reinterpret_cast<int32_t *>(entry);
    uint16_t want = static_cast<uint16_t>(kind);
    if (*count > 0) {
        int32_t i = 0;
        bool found = false;
        for (; i < *count; ++i) {
            if (*reinterpret_cast<uint16_t *>(entry + 4 + 2 * i) == want) {
                found = true;
                break;
            }
        }
        if (found) {
            int32_t last = *count - 1;
            *count = last;
            if (i < last)
                *reinterpret_cast<uint16_t *>(entry + 4 + 2 * i) = *reinterpret_cast<uint16_t *>(entry + 4 + 2 * last);
        }
    }

    bool special = table->settlerKind == SettlerKind::Squadleader && (static_cast<uint8_t>(table->kind) & 1) != 0;
    if (!special) {
        typedef void(CC_THISCALL * SlotFn)(void *, uint32_t);
        reinterpret_cast<SlotFn>(VFUNC(table, 24))(table, bit);
        return true;
    }
    typedef void(CC_THISCALL * EndFn)(void *, uint32_t);
    reinterpret_cast<EndFn>(VFUNC(table, 22))(table, 0);
    self[4 + idx] = static_cast<uint8_t>(self[4 + idx] & 0xFE);
    int32_t n = *count;
    for (int32_t i = 0; i < n; ++i) {
        uint16_t word = *reinterpret_cast<uint16_t *>(entry + 4 + 2 * i);
        void *other = objects[word];
        if (other != nullptr)
            reinterpret_cast<EndFn>(VFUNC(other, 24))(other, 0x800);
    }
    return true;
}

void CGroupMgr::ProcessTable(uint32_t kind)
{
    game::simulation::CObjectList &objects = game::simulation::CObjectList::Instance();
    game::simulation::ObjectBase *table = objects[kind];
    if (table == nullptr)
        return;
    uint32_t group = table->Player();
    typedef uint32_t(CC_THISCALL * MaskFn)(void *);
    uint32_t mask = reinterpret_cast<MaskFn>(VFUNC(table, 21))(table);
    for (uint32_t i = 1; i <= 10; ++i) {
        if (mask & (1u << i))
            CallRemoveWord(group, i, kind);
    }
    typedef void(CC_THISCALL * EndFn)(void *, uint32_t);
    reinterpret_cast<EndFn>(VFUNC(table, 22))(table, 0);
}

void CGroupMgr::ClearEntries()
{
    uint8_t *base = reinterpret_cast<uint8_t *>(this);
    for (uint32_t k = 0; k < 0x63; ++k)
        base[4 + k] = 0;
    for (uint32_t k = 0; k < 99; ++k)
        *reinterpret_cast<int32_t *>(base + 0x68 + k * 0xCC) = 0;
}

int32_t CGroupMgr::FlagBit0(uint32_t a, uint32_t b)
{
    return reinterpret_cast<uint8_t *>(this)[4 + EntryIndex(a, b)] & 1;
}

void CC_THISCALL S4R_CGroupMgr_ClearEntries(CGroupMgr *self)
{
    self->ClearEntries();
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_CGroupMgr_FlagBit0(CGroupMgr *self, uint32_t a, uint32_t b)
{
    int32_t bit = self->FlagBit0(a, b);
    S4R_NO_TAIL_JUMP();
    return bit;
}

void CC_THISCALL S4R_CGroupMgr_DrainEntry(CGroupMgr *self, uint32_t a, uint32_t b)
{
    self->DrainEntry(a, b);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CGroupMgr_ProcessTable(CGroupMgr *self, uint32_t kind)
{
    self->ProcessTable(kind);
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_CGroupMgr_RemoveWord(CGroupMgr *self, uint32_t group, uint32_t index, uint32_t kind)
{
    bool removed = self->RemoveWord(group, index, kind);
    S4R_NO_TAIL_JUMP();
    return removed;
}

bool CC_THISCALL S4R_CGroupMgr_AddWord(CGroupMgr *self, uint32_t group, uint32_t index, uint32_t kind)
{
    bool added = self->AddWord(group, index, kind);
    S4R_NO_TAIL_JUMP();
    return added;
}

void CC_STDCALL S4R_CGroupMgr_Load(CGroupMgr *group, io::stream::CMemStream *ar)
{
    CGroupMgr::Load(group, ar);
    S4R_NO_TAIL_JUMP();
}

void CC_STDCALL S4R_CGroupMgr_Save(CGroupMgr *group, io::stream::CMemStream *ar)
{
    CGroupMgr::Save(group, ar);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CGroupMgr_FillGroupSideBar(CGroupMgr *self, void *exchange, uint32_t flag, uint32_t unused)
{
    self->FillGroupSideBar(exchange, static_cast<uint8_t>(flag), unused);
    S4R_NO_TAIL_JUMP();
}

void CC_STDCALL S4R_CGroupMgr_FillMagicSpellSideBar(void *exchange, uint32_t flag, uint32_t unused)
{
    CGroupMgr::FillMagicSpellSideBar(exchange, static_cast<uint8_t>(flag), unused);
    S4R_NO_TAIL_JUMP();
}

void CC_STDCALL S4R_CGroupMgr_DispatchTasks(int32_t count, const uint16_t *ids, uint32_t x, uint32_t y, uint32_t flags)
{
    CGroupMgr::DispatchTasks(count, ids, x, y, flags);
    S4R_NO_TAIL_JUMP();
}
