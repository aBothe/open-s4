/* game/ecosector/CEcoManager_SiteSearch.cpp - 0x4FAEF0: one step of the site search for one kind (used by slot 3), and the
   table getter 0x4F7160 it uses. */
#include "s4.h"
#include "game/ecosector/CEcoManager.hpp"
#include "game/ecosector/CEcoBlockQueue.hpp"
#include "game/ecosector/CEcoListItemList.hpp"
#include "game/ecosector/CEcoPlayerTables.hpp"
#include "game/ecosector/CEcoSiteCandidateList.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/map/CTiling.hpp"

using game::ecosector::CEcoManager;

namespace {

/* the object's vtable slots 11, 32, 34, 59 and 61 are called as the original calls them: the object is a stack argument */
using SearchFindObjectFn = uint32_t(CC_STDCALL *)(void *, uint32_t, int32_t);
using SearchPlayerFn     = int32_t(CC_STDCALL *)(void *);
using SearchRowFn        = uint32_t(CC_STDCALL *)(void *);
using SearchCellTestFn   = uint32_t(CC_STDCALL *)(void *, int32_t, uint32_t, uint32_t);
/* not rebuilt: CEcoPointerList 0x4FE1D0 (thiscall on the list: kind, x, y, the candidates; ret 0x10) */
using SearchAddSitesFn = uint8_t(CC_THISCALL *)(game::ecosector::CEcoPointerList *, uint32_t, uint32_t, uint32_t,
                                                game::ecosector::CEcoSiteCandidateList *);

template <class Fn> Fn Slot(const void *object, int index)
{
    return reinterpret_cast<Fn>((*static_cast<void *const *const *>(object))[index]);
}

} /* namespace */

/* 0x4F7160 (thiscall on the singleton: row, column; ret 8): the word of the table at +0x81C, 0 for a row of 5 or more (the row
   is compared as signed) */
uint32_t CEcoManager::TableWord81C(int32_t row, uint32_t column) const
{
    if (row >= 5)
        return 0;
    const uint8_t *base = reinterpret_cast<const uint8_t *>(this) + 0x81C;
    return reinterpret_cast<const uint16_t *>(base)[column + 83 * row];
}

/* 0x4FAEF0 (thiscall on the object: the kind (slot 3 calls it "player"), the address of the kind's dword, which holds a
   CEcoPointerList; ret 8). Returns 1 without a sector, 0 when all entries of the kind are done, else 2 (more to do). The first
   calls walk the blocks of the map and collect up to two of them per call; the calls after that take one collected block per
   round and search its 16 by 16 cells, a part per call. */
uint32_t CEcoManager::StepSiteSearch(uint32_t kind, uint32_t *kindDword)
{
    CEcoPlayerTables *const tables = reinterpret_cast<CEcoPlayerTables *>(this);
    if (IndexedEntry() == nullptr)
        return 1;
    CEcoPointerList *&list = *reinterpret_cast<CEcoPointerList **>(kindDword);
    if (list == nullptr) {
        void *memory = game_new(sizeof(CEcoPointerList));
        if (memory)
            memset(memory, 0, sizeof(CEcoPointerList)); /* the constructor 0x4FE0C0 zeroes the object */
        list = static_cast<CEcoPointerList *>(memory);
    }
    const int32_t player = Slot<SearchPlayerFn>(this, 32)(this);

    if (tables->cleared1AF[kind] == 0) {
        if (tables->cleared2A8[kind] == 0) {
            tables->cleared2A8[kind] = 1;
            tables->cleared202[kind] = 0;
            tables->Queue(kind).Init(tables->owner);
            tables->cleared3FBBC[kind] = 0;
            tables->cleared3FD08[kind] = 0;
            tables->cleared3F68C[kind] = 0;
            return 2;
        }
        CEcoBlockQueue &queue = tables->Queue(kind);
        int found = 0;
        while (!queue.IsEmpty()) {
            const int32_t  packed = queue.NextCell();
            const uint32_t x = static_cast<uint32_t>(packed) & 0xFF;
            const uint32_t y = (static_cast<uint32_t>(packed) >> 8) & 0xFF;
            const uint32_t byte = (x >> 3) + y * 8;
            const uint8_t  bit = static_cast<uint8_t>(1u << (x & 7));
            if (byte >= 0x200 || (tables->sectorBits[kind][byte] & bit) != 0)
                continue;
            if (!RecordChainHasOwner(game::map::CTiling::BlockTileHead((y << 6) + x)))
                continue;
            if (CellSuitsKind(kind, x, y, *kindDword)) {
                CEcoListItemList &entries = tables->Entries(kind);
                CEcoListItem item = {};
                item.key = static_cast<uint16_t>(packed);
                /* the two bytes the original leaves from its argument slot */
                item.flag = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(kindDword));
                item.tag = item.flag;
                entries.Insert(entries.end, 1, &item);
                tables->sectorBits[kind][byte] |= bit;
            }
            if (++found == 2)
                return 2;
        }
        tables->cleared1AF[kind] = 1;
        return 2;
    }

    const CEcoListItemList &entries = tables->Entries(kind);
    const uint32_t count = entries.begin == nullptr ? 0 : static_cast<uint32_t>(entries.end - entries.begin);
    if (tables->cleared3F68C[kind] >= count)
        return 0;
    const uint32_t key = entries.begin[tables->cleared3F68C[kind]].key;
    const uint32_t x = key & 0xFF;
    const uint32_t y = key >> 8;
    CEcoSiteCandidateList &sites = tables->Sites(kind);

    if (tables->cleared202[kind] == 0) {
        sites.end = sites.begin;
        tables->cleared202[kind] = 1;
        tables->cleared255[kind] = 0;
        int32_t mode = ObjectKindIsNotThree();
        if (kind >= 0xE && kind <= 0x12)
            mode = 4;
        const int32_t value = static_cast<int32_t>(Slot<SearchCellTestFn>(this, 61)(this, mode, x, y));
        const int32_t row = static_cast<int32_t>(Slot<SearchRowFn>(this, 34)(this));
        const int32_t steps = value / static_cast<int32_t>(Singleton()->TableWord81C(row, kind));
        if (steps < 1) {
            tables->cleared3F7D8[kind] = 0x100;
            tables->cleared3F924[kind] = 1;
        } else {
            tables->cleared3F924[kind] = static_cast<uint32_t>(steps);
            tables->cleared3F7D8[kind] = static_cast<uint32_t>(0x100 / steps);
        }
        tables->cleared3FA70[kind] = 0;
    }

    if (tables->cleared255[kind] == 0) {
        /* the original also sums the table entry's bytes per cell into a local that nothing reads; not rebuilt */
        const int32_t first = static_cast<int32_t>(tables->cleared3F7D8[kind] * tables->cleared3FA70[kind]);
        for (int32_t i = 0; i < static_cast<int32_t>(tables->cleared3F7D8[kind]); i++) {
            const int32_t  cell = first + i;
            const uint32_t px = static_cast<uint32_t>(cell % 16) + x * 16;
            const uint32_t py = static_cast<uint32_t>(cell >> 4) + y * 16;
            const uint32_t position = (py << 16) + px;
            if (Slot<SearchCellTestFn>(this, 59)(this, static_cast<int32_t>(px), py, 0x70) != 0)
                continue;
            if (Slot<SearchCellTestFn>(this, 59)(this, static_cast<int32_t>(px), py, 0x60) != 0)
                continue;
            if (Slot<SearchFindObjectFn>(this, 11)(this, kind, static_cast<int32_t>(position)) != 0)
                continue;
            const int32_t score = game::buildings::CBuildingLists::Instance().FindSite427610(
                static_cast<int>(px), static_cast<int>(py), player, static_cast<int>(kind), 0);
            if (score > 0) {
                CEcoSiteCandidate candidate = {position, static_cast<uint8_t>(score), {0, 0, 0}};
                sites.Insert(sites.end, 1, &candidate);
            }
        }
        tables->cleared3FA70[kind]++;
        if (static_cast<int32_t>(tables->cleared3FA70[kind]) >= static_cast<int32_t>(tables->cleared3F924[kind]))
            tables->cleared255[kind] = 1;
    } else {
        if (sites.begin != nullptr && sites.end - sites.begin != 0) {
            reinterpret_cast<SearchAddSitesFn>(0x004FE1D0)(list, kind, x, y, &sites);
            tables->cleared3FBBC[kind]++;
        }
        tables->cleared202[kind] = 0;
        tables->cleared3FD08[kind]++;
        tables->cleared3F68C[kind]++;
    }
    return 2;
}

uint32_t CC_THISCALL S4R_CEcoManager_StepSiteSearch(CEcoManager *self, uint32_t kind, uint32_t *kindDword)
{
    return self->StepSiteSearch(kind, kindDword);
}

uint32_t CC_THISCALL S4R_CEcoManager_TableWord81C(CEcoManager *self, int32_t row, uint32_t column)
{
    return self->TableWord81C(row, column);
}
