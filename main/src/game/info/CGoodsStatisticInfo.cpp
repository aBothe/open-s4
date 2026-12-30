/**
 * @file CGoodsStatisticInfo.cpp
 * @brief CGoodsStatisticInfo
 * @details
 *   goods statistic info (0x7946C0, 0x164 bytes): constructor 0x4A91E0, size 0x4A9200 rebuilt. Registered by 0x4AB5A0 (command function 0x4A1760, not rebuilt). NOT RUN.
 */

/* game/info/CGoodsStatisticInfo.cpp - the constructor and the slot 1 size function of CGoodsStatisticInfo (RTTI); the vtable and the object are in the header. */
#include "game/PlayerTeams.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/info/CGoodsStatisticInfo.hpp"
#include "engine/IEventEngine.hpp"
#include "game/CGameType.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/CEcoSectorIterator.hpp"
#include "CInputProcessor.hpp"
#include "game/info/CEconomyGameInfo.hpp"
#include "game/info/CExtendedMenuInfo.hpp"
#include "game/CPlayerManager.hpp"

alignas(4) uint8_t game::info::CGoodsStatisticInfo::s_storage[game::info::CGoodsStatisticInfo::kSize];

namespace game::info {

/* 0x004a91e0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7474 at +0. */
CGoodsStatisticInfo::CGoodsStatisticInfo() {
    kind = 0;  /* +0x04: mov [0x007946c4], 0 */
}

void CGoodsStatisticInfo::ConstructInstance() {
    new (&Instance()) CGoodsStatisticInfo();
}

} /* namespace game::info */

/* 0x4A1760: the goods statistic logic command (cdecl; ret 0). See the declaration in CGoodsStatisticInfo.hpp. */
void CC_CDECL S4R_GoodsStatisticCommand4A1760(void *source, uint32_t refresh, uint32_t detailFlag)
{
    game::info::CGoodsStatisticInfo *const record = game::info::CGoodsStatisticInfo::FromExchange(source);
    if (record == nullptr) {
        S4R_NO_TAIL_JUMP();
        return;
    }
    record->flag08 = static_cast<uint8_t>(detailFlag);
    if (static_cast<uint8_t>(detailFlag) == 0) {
        const uint32_t player = game::CPlayerManager::LocalPlayer();
        for (uint32_t k = 1; k < 0x2Bu; ++k) {
            game::info::CGoodsStatisticInfo::Pair &entry = record->pairs[k - 1u];
            entry.key = static_cast<int32_t>(k);
            const uint32_t value = game::statistics::CStatistic::Instance().KindCount(player, k);
            entry.value = static_cast<int32_t>(value);
        }
    } else {
        void *const cursor = S4R_CursorObject4A1E10();
        if (cursor != nullptr) {
            for (uint32_t k = 1; k < 0x2Bu; ++k) {
                game::info::CGoodsStatisticInfo::Pair &entry = record->pairs[k - 1u];
                entry.key = static_cast<int32_t>(k);
                const uint32_t value = static_cast<game::ecosector::CEcoSector *>(cursor)->KindWordSum(static_cast<int>(k), 2u);
                entry.value = static_cast<int32_t>(value);
            }
        } else {
            for (uint32_t k = 1; k < 0x2Bu; ++k) {
                game::info::CGoodsStatisticInfo::Pair &entry = record->pairs[k - 1u];
                entry.key = static_cast<int32_t>(k);
                entry.value = 0;
            }
        }
    }
    record->kind = 0x20u;
    const unsigned type = static_cast<uint8_t>(refresh) != 0 ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    if (events != nullptr) {
        engine::CEvn_Event ev(type, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(record)));
        events->SendAMessage(ev);
    }
    S4R_NO_TAIL_JUMP();
}

/* 0x4BA690: the refresh of the seven-entry statistic at 0x7949B0 (cdecl, no arguments; ret 0). See the declaration in this header. */
void CC_CDECL S4R_GoodsStatisticRefresh4BA690(void)
{
    game::info::CEconomyGameInfo &record = game::info::CEconomyGameInfo::Instance();
    record.Reset();
    record.kind = 0x24u;
    /* the original runs to the address of the object behind this one (CAddToolSideBarInfo), which is after the seventh row */
    for (uint32_t i = 0; i < 7u; ++i) {
        game::info::CEconomyGameInfo::Row &row = record.rows[i];
        const uint32_t kind = game::CGameType::Current()->settings2D4[i];
        row.key = kind;
        const uint32_t count = game::CPlayerManager::NumPlayers();
        for (uint32_t player = 1; player <= count; ++player) {
            const uint32_t value = game::statistics::CStatistic::Instance().StartKindCount(player, kind);
            if (::game::PlayerTeams::State().team[player] == 1u) {
                row.sumA += value;
            } else {
                row.sumB += value;
            }
        }
    }
    const unsigned type = engine::EvnEventType::kInfoPanelOpen;
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    if (events != nullptr) {
        engine::CEvn_Event ev(type, 0u, reinterpret_cast<uintptr_t>(&game::info::CEconomyGameInfo::Instance()));
        events->SendAMessage(ev);
    }
    S4R_NO_TAIL_JUMP();
}

/* 0x4BA360: the per-player statistic sums (thiscall on self; no stack arguments; ret 0). See the declaration in this header. */
void CC_THISCALL S4R_PlayerStatSums4BA360(void *self)
{
    game::info::CExtendedMenuInfo &record = game::info::CExtendedMenuInfo::Instance();
    record.Reset();
    const uint32_t player = game::CPlayerManager::LocalPlayer();
    game::ecosector::CEcoSectorIterator *const iterator =
        reinterpret_cast<game::ecosector::CEcoSectorIterator *>(&game::CPlayerManager::GameData(static_cast<int>(player)));
    uint32_t sum = 0;
    iterator->Reset(); /* 0x4B8B70 */
    for (;;) {
        const uint32_t id = static_cast<uint32_t>(iterator->Next());
        if (id == 0u) {
            break;
        }
        game::ecosector::CEcoSector *const sector = reinterpret_cast<game::ecosector::CEcoSector *>(game::ecosector::CEcoSectorManager::Instance().slots[id]);
        if (sector != nullptr && static_cast<uint32_t>(sector->owner) == player) {
            const int32_t value = static_cast<int32_t>(sector->Word24(1));
            const int32_t diff = value - static_cast<int32_t>(sector->word20);
            if (diff > 0) {
                sum += static_cast<uint32_t>(diff);
            }
        }
    }
    record.stat08 = sum;
    /* CEcoSectorManager::Value (0x4A1620): the player's eco value */
    const uint32_t playerEcoValue = static_cast<uint32_t>(game::ecosector::CEcoSectorManager::Instance().Value(static_cast<int>(player)));
    game::statistics::CStatistic *const statistic = static_cast<game::statistics::CStatistic *>(self);
    auto kindSum = [statistic, player](uint32_t kind) {
        return statistic->KindCount(player, kind);
    };
    record.stat0C = playerEcoValue;
    const uint32_t kind07Sum = kindSum(7u);
    record.stat10 = kind07Sum;
    const uint32_t kind20Sum = kindSum(0x20u);
    record.stat14 = kind20Sum;
    const uint32_t kind0ESum = kindSum(0xEu);
    record.stat18 = kind0ESum;
    const uint32_t kind26Sum = kindSum(0x26u);
    const uint32_t kind22Sum = kindSum(0x22u);
    const uint32_t kind08Sum = kindSum(8u);
    const uint32_t kind06Sum = kindSum(6u);
    const uint32_t kind05Sum = kindSum(5u);
    record.stat1C = kind26Sum + kind22Sum + kind08Sum + kind06Sum + kind05Sum;
    const uint32_t kind18Sum = kindSum(0x18u);
    const uint32_t kind0BSum = kindSum(0xBu);
    const uint32_t kind09Sum = kindSum(9u);
    record.stat20 = kind18Sum + kind0BSum + kind09Sum;
    /* the player's counts (CSettlers::grids[1]) of 18 settler types */
    static constexpr uint32_t kTypes[18] = {0x2C, 0x3F, 0x3D, 0x25, 0x24, 0x23, 0x2B, 0x2A, 0x29, 0x28, 0x27, 0x26, 0x22, 0x21, 0x20, 0x1F, 0x1D, 0x1E};
    const uint32_t *const counts = game::simulation::CSettlers::Instance().grids[1];
    uint32_t total = 0;
    for (const uint32_t type : kTypes) {
        total += counts[player * 67u + type];
    }
    record.stat24 = total;
    const int32_t x = static_cast<int32_t>(statistic->players[player].fightingStrength);
    const int32_t y = static_cast<int32_t>(statistic->players[player].displayStrength);
    record.stat28 = static_cast<uint32_t>(static_cast<int32_t>(static_cast<uint32_t>(x) * 100u) >> 8);
    record.stat2C = static_cast<uint32_t>(static_cast<int32_t>(static_cast<uint32_t>(y) * 100u) >> 8);
    const uint32_t lastValue = statistic->PlayerWord1064(player);
    record.stat30 = lastValue;
    record.kind = 0x25u;
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    if (events != nullptr) {
        engine::CEvn_Event ev(engine::EvnEventType::kInfoPanelRefresh, 0u, reinterpret_cast<uintptr_t>(&record));
        events->SendAMessage(ev);
    }
    S4R_NO_TAIL_JUMP();
}
