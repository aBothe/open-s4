/**
 * @file CSettlerProductionInfo.cpp
 * @brief CSettlerProductionInfo (namespace game::info; info record at 0x00794108, vtable 0x005D745C, size 0xA0)
 * @details
 *   `src/game/info/CSettlerProductionInfo.cpp` (with `CSettlerProductionInfo.hpp`)
 *   the constructor 0x004A9160 (`Construct`, hooked) and the slot-1 size function 0x004A9180 (`GetSize`, hooked); the readers (CInputProcessor::RegisterSettlerProductionInfo) are rebuilt.
 */

/* game/info/CSettlerProductionInfo.cpp - the constructor and the slot-1 size function of the info record CSettlerProductionInfo (vtable 0x005D745C,
   object 0x00794108). Both are rebuilt from the original code: the constructor 0x004A9160, the size function
   0x004A9180. */
#include "game/info/CSettlerProductionInfo.hpp"
#include "game/info/CSettlerProductionInfo.hpp"
#include "engine/IEventEngine.hpp"
#include "game/CPlayerManager.hpp"
#include "game/roles/SettlerTypeEntry.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/CEcoManager.hpp"
#include "CInputProcessor.hpp"

alignas(4) uint8_t game::info::CSettlerProductionInfo::s_storage[game::info::CSettlerProductionInfo::kSize];

namespace game::info {

/* 0x004A9160 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
CSettlerProductionInfo::CSettlerProductionInfo() {
    firstDword = 0;
}

void CSettlerProductionInfo::ConstructInstance() {
    new (&Instance()) CSettlerProductionInfo();
}


/* 0x457620 (see the header). The getters are the rebuilt S4R_CEcoSector_Word24 (0x49A900), S4R_EntryLookup49BEB0 (0x49BEB0) and
   S4R_EntryChainSum49A960 (0x49A960). */
uint32_t CSettlerProductionInfo::Command(CSettlerProductionInfo *record, uint32_t flag)
{
    static const uint32_t kKeys[5] = {0x30u, 0x32u, 0x31u, 0x2Eu, 0x2Fu};
    record->Reset();

    const uint32_t index = S4R_FindOwnedObjectAtCursor458000();
    bool owned = false;
    game::ecosector::CEcoSector *object = nullptr;
    if (index != 0) {
        object = reinterpret_cast<game::ecosector::CEcoSector *>(game::ecosector::CEcoSectorManager::Instance().slots[index]);
        owned = static_cast<uint32_t>(object->owner) == static_cast<uint32_t>(game::CPlayerManager::LocalPlayer());
    }

    if (owned) {
        const uint32_t player = game::CPlayerManager::LocalPlayer();
        const uint32_t word20 = object->word20;
        const int32_t diff = static_cast<int32_t>(
            static_cast<uint32_t>(S4R_CEcoSector_Word24(object, 1)) - word20);
        record->total = diff > 0 ? diff : 0;

        const uint32_t c = static_cast<uint32_t>(game::CPlayerManager::Info(player).race);
        for (uint32_t i = 0; i < 5; ++i) {
            CSettlerProductionInfo::Record &row = record->records[i];
            const uint32_t key = kKeys[i];
            row.kind = static_cast<int32_t>(key);
            row.value1 = static_cast<int32_t>(game::simulation::CSettlers::Instance().grids[1][67u * player + key]);
            row.value2 = static_cast<int32_t>(S4R_EntryLookup49BEB0(reinterpret_cast<uint8_t *>(object), key));
            const uint32_t kind = game::roles::SettlerTypeEntry::At(key + 70u * c).sectorGoal;
            const int32_t sum = static_cast<int32_t>(S4R_EntryChainSum49A960(reinterpret_cast<uint8_t *>(object), kind));
            row.flag = sum > 0 ? 1 : 0;
            row.value3 = sum;
        }
        record->buttonsEnabled = 1;
    } else {
        record->total = 0;
        for (uint32_t i = 0; i < 5; ++i) {
            record->records[i].flag = 0;
            record->records[i].pad0D[0] = 0;
        }
        record->buttonsEnabled = 0;
    }
    record->firstDword = 0x1E;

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

/* 0x004A9180 (virtual slot 1 of CSettlerProductionInfo, thiscall with no arguments; ret): the record size, 0xA0. The object
   (ECX) is not used. */
uint32_t CC_CDECL S4R_CSettlerProductionInfo_Command457620(game::info::CSettlerProductionInfo *record, uint32_t flag)
{
    const uint32_t result = game::info::CSettlerProductionInfo::Command(record, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}
