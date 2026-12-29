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
#include "game/RttiTypes.hpp"
#include "game/CGameType.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/CEcoSectorIterator.hpp"
#include "CInputProcessor.hpp"
#include "game/info/CAddToolSideBarInfo.hpp"
#include "game/info/CEconomyGameInfo.hpp"
#include "game/info/CExtendedMenuInfo.hpp"
#include "game/CPlayerManager.hpp"

game::info::CGoodsStatisticInfo game::info::CGoodsStatisticInfo::s_instance;

namespace game::info {

/* 0x004a91e0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7474 at +0. */
void CGoodsStatisticInfo::Construct() {
    kind = 0;  /* +0x04: mov [0x007946c4], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a9200 (virtual slot 1 of CGoodsStatisticInfo, thiscall, ret 0): mov eax, 0x164; ret. */
uint32_t CC_THISCALL S4R_CGoodsStatisticInfo_GetSize(game::info::CGoodsStatisticInfo *self) {
    (void)self;
    return game::info::CGoodsStatisticInfo::kSize;
}

void S4R_CGoodsStatisticInfo_Construct(void) { game::info::CGoodsStatisticInfo::Instance().Construct(); }

/* 0x4A1760: the goods statistic logic command (cdecl; ret 0). See the declaration in CGoodsStatisticInfo.hpp. */
void CC_CDECL S4R_GoodsStatisticCommand4A1760(void *source, uint32_t refresh, uint32_t detailFlag)
{
    uint8_t *const rec = static_cast<uint8_t *>(
        msvc6::RTDynamicCast(
            source, 0, game::RttiTypes::InfoExchange(), reinterpret_cast<const void *>(uintptr_t(0x00650048u)), 0));
    if (rec == nullptr) {
        S4R_NO_TAIL_JUMP();
        return;
    }
    rec[0x08] = static_cast<uint8_t>(detailFlag);
    if (static_cast<uint8_t>(detailFlag) == 0) {
        const uint32_t player = game::CPlayerManager::LocalPlayer();
        for (uint32_t k = 1; k < 0x2Bu; ++k) {
            uint8_t *const entry = rec + 0x0Cu + 8u * (k - 1u);
            *reinterpret_cast<uint32_t *>(entry) = k;
            const uint32_t value = game::statistics::CStatistic::Instance().KindCount(player, k);
            *reinterpret_cast<uint32_t *>(entry + 4) = value;
        }
    } else {
        void *const cursor = S4R_CursorObject4A1E10();
        if (cursor != nullptr) {
            for (uint32_t k = 1; k < 0x2Bu; ++k) {
                uint8_t *const entry = rec + 0x0Cu + 8u * (k - 1u);
                *reinterpret_cast<uint32_t *>(entry) = k;
                const uint32_t value = static_cast<game::ecosector::CEcoSector *>(cursor)->KindWordSum(static_cast<int>(k), 2u);
                *reinterpret_cast<uint32_t *>(entry + 4) = value;
            }
        } else {
            for (uint32_t k = 1; k < 0x2Bu; ++k) {
                uint8_t *const entry = rec + 0x0Cu + 8u * (k - 1u);
                *reinterpret_cast<uint32_t *>(entry) = k;
                *reinterpret_cast<uint32_t *>(entry + 4) = 0u;
            }
        }
    }
    *reinterpret_cast<uint32_t *>(rec + 0x04u) = 0x20u;
    const unsigned type = static_cast<uint8_t>(refresh) != 0 ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    if (events != nullptr) {
        engine::CEvn_Event ev(type, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(rec)));
        events->SendAMessage(ev);
    }
    S4R_NO_TAIL_JUMP();
}

/* 0x4BA690: the refresh of the seven-entry statistic at 0x7949B0 (cdecl, no arguments; ret 0). See the declaration in this header. */
void CC_CDECL S4R_GoodsStatisticRefresh4BA690(void)
{
    S4R_CInfoRecord_Reset(&game::info::CEconomyGameInfo::Instance());
    *reinterpret_cast<uint32_t *>(uintptr_t((reinterpret_cast<uintptr_t>(&::game::info::CEconomyGameInfo::s_instance) + 0x4u))) = 0x24u;
    uint32_t *entry = reinterpret_cast<uint32_t *>(uintptr_t((reinterpret_cast<uintptr_t>(&::game::info::CEconomyGameInfo::s_instance) + 0xCu)));
    for (uint32_t i = 0; entry < reinterpret_cast<uint32_t *>(uintptr_t(reinterpret_cast<uintptr_t>(&::game::info::CAddToolSideBarInfo::s_instance))); ++i, entry += 3) {
        const uint8_t *const kinds = reinterpret_cast<const uint8_t *>(game::CGameType::Current());
        const uint32_t kind = kinds[0x68u + i];
        entry[-1] = kind;
        const uint32_t count = game::CPlayerManager::NumPlayers();
        const uint32_t *flags = reinterpret_cast<const uint32_t *>(::game::PlayerTeams::State().team + 1);
        for (uint32_t player = 1; player <= count; ++player) {
            const uint32_t value = game::statistics::CStatistic::Instance().StartKindCount(player, kind);
            if (flags[player - 1] == 1u) {
                entry[0] += value;
            } else {
                entry[1] += value;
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
    void *const vtable = *reinterpret_cast<void *const *>(&game::info::CExtendedMenuInfo::Instance());
    const uintptr_t slot0 = reinterpret_cast<uintptr_t>(reinterpret_cast<void *const *>(vtable)[0]);
    ((void(CC_THISCALL *)(void *))slot0)(&game::info::CExtendedMenuInfo::Instance());
    const uint32_t player = game::CPlayerManager::LocalPlayer();
    uint8_t *const iterator = reinterpret_cast<uint8_t *>(&game::CPlayerManager::GameData(static_cast<int>(player)));
    uint32_t sum = 0;
    reinterpret_cast<game::ecosector::CEcoSectorIterator *>(iterator)->Reset(); /* 0x4B8B70 */
    for (;;) {
        const uint32_t id = static_cast<uint32_t>(reinterpret_cast<game::ecosector::CEcoSectorIterator *>(iterator)->Next());
        if (id == 0u) {
            break;
        }
        uint8_t *const owner = reinterpret_cast<uint8_t *>(game::ecosector::CEcoSectorManager::Instance().slots[id]);
        if (owner != nullptr && static_cast<uint32_t>(owner[0x12]) == player) {
            const int32_t value = static_cast<int32_t>(reinterpret_cast<game::ecosector::CEcoSector *>(owner)->Word24(1));
            const int32_t diff = value - static_cast<int32_t>(*reinterpret_cast<const uint16_t *>(owner + 0x20u));
            if (diff > 0) {
                sum += static_cast<uint32_t>(diff);
            }
        }
    }
    *reinterpret_cast<uint32_t *>(uintptr_t((reinterpret_cast<uintptr_t>(&::game::info::CExtendedMenuInfo::s_instance) + 0x8u))) = sum;
    /* CEcoSectorManager::Value (0x4A1620): the player's eco value */
    const uint32_t playerEcoValue = static_cast<uint32_t>(game::ecosector::CEcoSectorManager::Instance().Value(static_cast<int>(player)));
    auto kindSum = [self, player](uint32_t kind) {
        return static_cast<game::statistics::CStatistic *>(self)->KindCount(player, kind);
    };
    *reinterpret_cast<uint32_t *>(uintptr_t((reinterpret_cast<uintptr_t>(&::game::info::CExtendedMenuInfo::s_instance) + 0xCu))) = playerEcoValue;
    const uint32_t kind07Sum = kindSum(7u);
    *reinterpret_cast<uint32_t *>(uintptr_t((reinterpret_cast<uintptr_t>(&::game::info::CExtendedMenuInfo::s_instance) + 0x10u))) = kind07Sum;
    const uint32_t kind20Sum = kindSum(0x20u);
    *reinterpret_cast<uint32_t *>(uintptr_t((reinterpret_cast<uintptr_t>(&::game::info::CExtendedMenuInfo::s_instance) + 0x14u))) = kind20Sum;
    const uint32_t kind0ESum = kindSum(0xEu);
    *reinterpret_cast<uint32_t *>(uintptr_t((reinterpret_cast<uintptr_t>(&::game::info::CExtendedMenuInfo::s_instance) + 0x18u))) = kind0ESum;
    const uint32_t kind26Sum = kindSum(0x26u);
    const uint32_t kind22Sum = kindSum(0x22u);
    const uint32_t kind08Sum = kindSum(8u);
    const uint32_t kind06Sum = kindSum(6u);
    const uint32_t kind05Sum = kindSum(5u);
    *reinterpret_cast<uint32_t *>(uintptr_t((reinterpret_cast<uintptr_t>(&::game::info::CExtendedMenuInfo::s_instance) + 0x1Cu))) = kind26Sum + kind22Sum + kind08Sum + kind06Sum + kind05Sum;
    const uint32_t kind18Sum = kindSum(0x18u);
    const uint32_t kind0BSum = kindSum(0xBu);
    const uint32_t kind09Sum = kindSum(9u);
    *reinterpret_cast<uint32_t *>(uintptr_t((reinterpret_cast<uintptr_t>(&::game::info::CExtendedMenuInfo::s_instance) + 0x20u))) = kind18Sum + kind0BSum + kind09Sum;
    /* the table sums at base + 4 * 67 player */
    const uint32_t k = player * 67u;
    auto at = [k](uint32_t base) { return *reinterpret_cast<const uint32_t *>(uintptr_t(base) + 4u * k); };
    const uint32_t total = at(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA38))) + at(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA84))) + at(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA7C))) + at(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA1C))) + at(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA18))) +
                           at(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA14))) + at(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA34))) + at(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA30))) + at(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA2C))) + at(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA28))) +
                           at(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA24))) + at(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA20))) + at(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA10))) + at(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA0C))) + at(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA08))) +
                           at(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA04))) + at(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0x9FC))) + at(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA00)));
    *reinterpret_cast<uint32_t *>(uintptr_t((reinterpret_cast<uintptr_t>(&::game::info::CExtendedMenuInfo::s_instance) + 0x24u))) = total;
    uint8_t *const row = static_cast<uint8_t *>(self) + 4392u * player;
    const int32_t x = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(row + 0xBC4u));
    const int32_t y = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(row + 0xBC0u));
    *reinterpret_cast<int32_t *>(uintptr_t((reinterpret_cast<uintptr_t>(&::game::info::CExtendedMenuInfo::s_instance) + 0x28u))) = static_cast<int32_t>(static_cast<uint32_t>(x) * 100u) >> 8;
    *reinterpret_cast<int32_t *>(uintptr_t((reinterpret_cast<uintptr_t>(&::game::info::CExtendedMenuInfo::s_instance) + 0x2Cu))) = static_cast<int32_t>(static_cast<uint32_t>(y) * 100u) >> 8;
    const uint32_t lastValue = static_cast<game::statistics::CStatistic *>(self)->PlayerWord1064(player);
    *reinterpret_cast<uint32_t *>(uintptr_t((reinterpret_cast<uintptr_t>(&::game::info::CExtendedMenuInfo::s_instance) + 0x30u))) = lastValue;
    *reinterpret_cast<uint32_t *>(uintptr_t((reinterpret_cast<uintptr_t>(&::game::info::CExtendedMenuInfo::s_instance) + 0x4u))) = 0x25u;
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    if (events != nullptr) {
        engine::CEvn_Event ev(engine::EvnEventType::kInfoPanelRefresh, 0u, reinterpret_cast<uintptr_t>(&game::info::CExtendedMenuInfo::Instance()));
        events->SendAMessage(ev);
    }
    S4R_NO_TAIL_JUMP();
}
