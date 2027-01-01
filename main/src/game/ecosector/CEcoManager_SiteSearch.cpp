/* game/ecosector/CEcoManager_SiteSearch.cpp - 0x4FAEF0: one step of the site search for one kind (used by slot 3), and the
   hook thunk of the table getter 0x4F7160 it uses (EcoBuildingTable::TableWord81C). */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/ecosector/CEcoManager.hpp"
#include "game/ecosector/CEcoBlockQueue.hpp"
#include "game/ecosector/CEcoListItemList.hpp"
#include "game/ecosector/CEcoSiteCandidateList.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/map/CTiling.hpp"

using game::ecosector::CEcoManager;

/* 0x4FAEF0 (thiscall on the object: the kind (slot 3 calls it "player"), the address of the kind's dword, which holds a
   CEcoPointerList; ret 8). Returns 1 without a sector, 0 when all entries of the kind are done, else 2 (more to do). The first
   calls walk the blocks of the map and collect up to two of them per call; the calls after that take one collected block per
   round and search its 16 by 16 cells, a part per call. */
uint32_t CEcoManager::StepSiteSearch(uint32_t kind, uint32_t *kindDword)
{
    if (IndexedEntry() == nullptr)
        return 1;
    CEcoPointerList *&list = *reinterpret_cast<CEcoPointerList **>(kindDword);
    if (list == nullptr) {
        void *memory = game_new(sizeof(CEcoPointerList));
        if (memory)
            memset(memory, 0, sizeof(CEcoPointerList)); /* the constructor 0x4FE0C0 zeroes the object */
        list = static_cast<CEcoPointerList *>(memory);
    }
    const int32_t player = Slot32();

    if (cleared1AF_[kind] == 0) {
        if (cleared2A8_[kind] == 0) {
            cleared2A8_[kind] = 1;
            cleared202_[kind] = 0;
            Queue(kind).Init(sectorId_);
            cleared3FBBC_[kind] = 0;
            cleared3FD08_[kind] = 0;
            cleared3F68C_[kind] = 0;
            return 2;
        }
        CEcoBlockQueue &queue = Queue(kind);
        int found = 0;
        while (!queue.IsEmpty()) {
            const int32_t  packed = queue.NextCell();
            const uint32_t x = static_cast<uint32_t>(packed) & 0xFF;
            const uint32_t y = (static_cast<uint32_t>(packed) >> 8) & 0xFF;
            const uint32_t byte = (x >> 3) + y * 8;
            const uint8_t  bit = static_cast<uint8_t>(1u << (x & 7));
            if (byte >= 0x200 || (sectorBits_[kind][byte] & bit) != 0)
                continue;
            if (!RecordChainHasOwner(game::map::CTiling::BlockTileHead((y << 6) + x)))
                continue;
            if (CellSuitsKind(kind, x, y, *kindDword)) {
                CEcoListItemList &entries = Entries(kind);
                CEcoListItem item = {};
                item.key = static_cast<uint16_t>(packed);
                /* the two bytes the original leaves from its argument slot */
                item.flag = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(kindDword));
                item.tag = item.flag;
                entries.Insert(entries.end, 1, &item);
                sectorBits_[kind][byte] |= bit;
            }
            if (++found == 2)
                return 2;
        }
        cleared1AF_[kind] = 1;
        return 2;
    }

    const CEcoListItemList &entries = Entries(kind);
    const uint32_t count = entries.begin == nullptr ? 0 : static_cast<uint32_t>(entries.end - entries.begin);
    if (cleared3F68C_[kind] >= count)
        return 0;
    const uint32_t key = entries.begin[cleared3F68C_[kind]].key;
    const uint32_t x = key & 0xFF;
    const uint32_t y = key >> 8;
    CEcoSiteCandidateList &sites = Sites(kind);

    if (cleared202_[kind] == 0) {
        sites.end = sites.begin;
        cleared202_[kind] = 1;
        cleared255_[kind] = 0;
        int32_t mode = ObjectKindIsNotThree();
        if (kind >= 0xE && kind <= 0x12)
            mode = 4;
        const int32_t value = static_cast<int32_t>(Slot61(static_cast<int32_t>(mode), x, y));
        const int32_t row = static_cast<int32_t>(Slot34());
        const int32_t steps = value / static_cast<int32_t>(EcoBuildingTable::Singleton()->TableWord81C(row, kind));
        if (steps < 1) {
            cleared3F7D8_[kind] = 0x100;
            cleared3F924_[kind] = 1;
        } else {
            cleared3F924_[kind] = static_cast<uint32_t>(steps);
            cleared3F7D8_[kind] = static_cast<uint32_t>(0x100 / steps);
        }
        cleared3FA70_[kind] = 0;
    }

    if (cleared255_[kind] == 0) {
        /* the original also sums the table entry's bytes per cell into a local that nothing reads; not rebuilt */
        const int32_t first = static_cast<int32_t>(cleared3F7D8_[kind] * cleared3FA70_[kind]);
        for (int32_t i = 0; i < static_cast<int32_t>(cleared3F7D8_[kind]); i++) {
            const int32_t  cell = first + i;
            const uint32_t px = static_cast<uint32_t>(cell % 16) + x * 16;
            const uint32_t py = static_cast<uint32_t>(cell >> 4) + y * 16;
            const uint32_t position = (py << 16) + px;
            if (Slot59(static_cast<int32_t>(px), py, 0x70) != 0)
                continue;
            if (Slot59(static_cast<int32_t>(px), py, 0x60) != 0)
                continue;
            if (Slot11(static_cast<int32_t>(kind), static_cast<int32_t>(position)) != 0)
                continue;
            const game::buildings::LevellingRating score = game::buildings::CBuildingLists::Instance().FindSite427610(
                static_cast<int>(px), static_cast<int>(py), player, static_cast<int>(kind), 0);
            if (score > game::buildings::LevellingRating::None) {
                CEcoSiteCandidate candidate = {position, score, {0, 0, 0}};
                sites.Insert(sites.end, 1, &candidate);
            }
        }
        cleared3FA70_[kind]++;
        if (static_cast<int32_t>(cleared3FA70_[kind]) >= static_cast<int32_t>(cleared3F924_[kind]))
            cleared255_[kind] = 1;
    } else {
        if (sites.begin != nullptr && sites.end - sites.begin != 0) {
            list->AddSite(kind, x, y, &sites);
            cleared3FBBC_[kind]++;
        }
        cleared202_[kind] = 0;
        cleared3FD08_[kind]++;
        cleared3F68C_[kind]++;
    }
    return 2;
}

uint32_t CC_THISCALL S4R_CEcoManager_StepSiteSearch(CEcoManager *self, uint32_t kind, uint32_t *kindDword)
{
    return self->StepSiteSearch(kind, kindDword);
}

uint32_t CC_THISCALL S4R_CEcoManager_TableWord81C(game::ecosector::EcoBuildingTable *self, int32_t row, uint32_t column)
{
    return self->TableWord81C(row, column);
}
