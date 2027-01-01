/**
 * @file CSoldierInfo.cpp
 * @brief CSoldierInfo (namespace game::info; info record at 0x00794A20, vtable 0x005D7408, size 0x98)
 * @details
 *   `src/game/info/CSoldierInfo.cpp` (with `CSoldierInfo.hpp`)
 *   the constructor 0x004A8FA0 (`Construct`, hooked) and the slot-1 size function 0x004A8FC0 (`GetSize`, hooked); the readers (CInputProcessor::DispatchSelectedKind) are rebuilt.
 */

/* game/info/CSoldierInfo.cpp - the constructor and the slot-1 size function of the info record CSoldierInfo (vtable 0x005D7408,
   object 0x00794A20). Both are rebuilt from the original code: the constructor 0x004A8FA0, the size function
   0x004A8FC0. */
#include "game/objects/ObjectKind.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/SettlerTypeEntry.hpp"
#include "game/info/CSoldierInfo.hpp"
#include "game/info/CSoldierInfo.hpp"
#include "engine/IEventEngine.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/CPlayerManager.hpp"
#include "CInputProcessor.hpp"
#include "game/objects/CSettler.hpp"

alignas(4) uint8_t game::info::CSoldierInfo::s_storage[game::info::CSoldierInfo::kSize];

using game::simulation::SettlerKind;

namespace {

/* which row of the military panel a settler type from Swordsman_01 on counts in; 7: none (0x457B94, a table inside the code of the original) */
constexpr uint8_t kRowKindBySoldierType[35] = {
    0, 0, 0, 1, 1, 1, 0, 0, 0, 2, 2, 2, 3, 3, 3, 4,
    5, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    6, 6, 6,
};

} /* namespace */

namespace game::info {

/* 0x004A8FA0 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
CSoldierInfo::CSoldierInfo() {
    firstDword = 0;
}

void CSoldierInfo::ConstructInstance() {
    new (&Instance()) CSoldierInfo();
}


/* 0x457970 (see the header). The row (RowAt) per map value of the type table 0x457B94 (the original's jump table at 0x457B74):
   0 and 1: type - 29; 2: type - 32; 3: type - 35; 4: 9; 5: 10; 6: type - 55; 7: no row. */
uint32_t CSoldierInfo::Command(CSoldierInfo *record, uint32_t flag)
{
    record->Reset();

    const msvc6::Vector<uint16_t> &selection = game::CInputProcessor::Instance().selectedIds;
    const uint16_t *const ids = selection.first;
    uint32_t selectedCount = 0;
    if (ids != nullptr) {
        selectedCount = static_cast<uint32_t>(selection.last - ids);
    }
    for (uint32_t i = 0; i < selectedCount; ++i) {
        const uint32_t id = ids[i];
        const game::simulation::CSettler *const object = game::simulation::CObjectList::Instance().Get<game::simulation::CSettler>(id);
        if (object == nullptr) {
            continue;
        }
        const uint32_t type = object->type;
        const uint32_t cls = type - static_cast<uint32_t>(SettlerKind::Swordsman_01);
        if (cls > 0x22u) {
            continue;
        }
        const uint8_t map = kRowKindBySoldierType[cls];
        uint32_t index = 0;
        switch (map) {
        case 0:
        case 1: index = type - 29u; break;
        case 2: index = type - 32u; break;
        case 3: index = type - 35u; break;
        case 4: index = 9u; break;
        case 5: index = 10u; break;
        case 6: index = type - 55u; break;
        default: continue;
        }
        game::GuiPercentRow &row = record->RowAt(index);
        const game::RaceKind edi = object->Race();
        const uint32_t cap = game::roles::SettlerTypeEntry::At(type + 70u * static_cast<unsigned>(edi)).maxHealth;
        uint32_t amount = object->health;
        if (amount > cap) {
            amount = cap;
        }
        row.part = static_cast<int32_t>(static_cast<uint32_t>(row.part) + amount);
        row.rest = static_cast<int32_t>(static_cast<uint32_t>(row.rest) + (cap - amount));
        row.count = static_cast<int32_t>(static_cast<uint32_t>(row.count) + 1u);
    }

    const uint32_t player = game::CPlayerManager::LocalPlayer();
    const uint32_t a = game::statistics::CStatistic::Instance().DamageScale(player, true);
    const uint32_t b = game::statistics::CStatistic::Instance().DamageScale(player, false);
    record->value8C = static_cast<int32_t>((25u * a) << 2) >> 8;
    record->value90 = static_cast<int32_t>((25u * b) << 2) >> 8;
    record->value94 = static_cast<int32_t>(game::statistics::CStatistic::Instance().PlayerWord1064(player));
    record->firstDword = 0x12;

    /* the flag is 0 when the input processor opens the panel and 1 in the periodic refresh of CLogic::Update */
    const unsigned type = static_cast<uint8_t>(flag) != 0 ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    engine::CEvn_Event ev(type, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(record)));
    uint32_t result = 0;
    if (events != nullptr) {
        result = events->SendAMessage(ev) ? 1u : 0u;
    }
    return result;
}

} /* namespace game::info */

/* 0x004A8FC0 (virtual slot 1 of CSoldierInfo, thiscall with no arguments; ret): the record size, 0x98. The object
   (ECX) is not used. */
uint32_t CC_CDECL S4R_CSoldierInfo_Command457970(game::info::CSoldierInfo *record, uint32_t flag)
{
    const uint32_t result = game::info::CSoldierInfo::Command(record, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}
