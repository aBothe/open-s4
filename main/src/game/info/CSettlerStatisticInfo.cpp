/**
 * @file CSettlerStatisticInfo.cpp
 * @brief CSettlerStatisticInfo (namespace game::info; info record at 0x00794868, vtable 0x005D7450, size 0x148)
 * @details
 *   `src/game/info/CSettlerStatisticInfo.cpp` (with `CSettlerStatisticInfo.hpp`)
 *   the constructor 0x004A9120 (`Construct`, hooked) and the slot-1 size function 0x004A9140 (`GetSize`, hooked); the readers (CInputProcessor::RegisterSettlerStatisticInfo, 0x5530C0); of these, the ones written as symbols are rebuilt.
 */

/* game/info/CSettlerStatisticInfo.cpp - the constructor and the slot-1 size function of the info record CSettlerStatisticInfo (vtable 0x005D7450,
   object 0x00794868). Both are rebuilt from the original code: the constructor 0x004A9120, the size function
   0x004A9140. */
#include "game/simulation/CSettlers.hpp"
#include "game/info/CSettlerStatisticInfo.hpp"
#include "game/info/CSettlerStatisticInfo.hpp"
#include "game/ai/CAIMain.hpp"
#include "engine/IEventEngine.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "CInputProcessor.hpp"
#include "game/CPlayerManager.hpp"

alignas(4) uint8_t game::info::CSettlerStatisticInfo::s_storage[game::info::CSettlerStatisticInfo::kSize];

namespace {

/* how the statistic of a settler type from 0x1D on is summed; 6: not from the tables (0x4575FC, a table inside the code of the original) */
constexpr uint8_t kCaseBySettlerType[35] = {
    0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    5, 5, 5,
};

} /* namespace */

namespace game::info {

/* 0x004A9120 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
CSettlerStatisticInfo::CSettlerStatisticInfo() {
    firstDword = 0;
}

void CSettlerStatisticInfo::ConstructInstance() {
    new (&Instance()) CSettlerStatisticInfo();
}


namespace {

/* The helper object of the original's getters (0x779890) and the owner table (0x7798A4) and the player's per-type tables. */
game::ecosector::CEcoSectorManager *const kStatisticHelper = &game::ecosector::CEcoSectorManager::Instance();

/* The sum of three consecutive values of the original's per-player tables. */
uint32_t SumThree(const uint32_t *at)
{
    return at[0] + at[1] + at[2];
}

} /* namespace */

/* 0x4572E0 (see the header). The case of a key (type 0x1D..0x3F) comes from the byte table 0x4575FC; cases 0..5 sum three dwords of the
   per-player tables at 0x72CE4C, 0x72CE58, 0x72CE64, 0x72CE70, 0x72CE7C, 0x72CECC (index 67 * player); the other keys read 0x72CDD8
   (index key + 67 * player), or with the flag set the getter 0x49A900 of the owner object (zero when there is none). */
uint32_t CSettlerStatisticInfo::Command(void *source, uint32_t refresh, uint32_t detailFlag)
{
    /* the first settler type of each case's three entries of CSettlers::grids[1] */
    static constexpr uint32_t kFirstTypeOfCase[6] = {0x1D, 0x20, 0x23, 0x26, 0x29, 0x3D};
    const uint32_t *const counts = game::simulation::CSettlers::Instance().grids[1];
    const uint8_t flagByte = static_cast<uint8_t>(detailFlag);

    CSettlerStatisticInfo *const record = FromExchange(source);
    if (record == nullptr) {
        return 0;
    }
    const uint32_t player = game::CPlayerManager::LocalPlayer();
    const uint32_t playerIndex = 67u * player;
    record->selectFlag = flagByte;

    /* with the flag set: the cursor's index (0x4A1D00) and its owner object (the owner table at 0x7798A4) */
    int32_t index = 0;
    game::ecosector::CEcoSector *owner = nullptr;
    if (flagByte != 0) {
        index = static_cast<int32_t>(S4R_CursorIndex4A1D00());
        if (index > 0) {
            owner = reinterpret_cast<game::ecosector::CEcoSector *>(game::ecosector::CEcoSectorManager::Instance().slots[static_cast<uint32_t>(index)]);
        }
    }

    for (uint32_t i = 0; i < 36; ++i) {
        CSettlerStatisticInfo::Slot &entry = record->slots[i];
        const uint32_t key = static_cast<uint32_t>(entry.flag);
        if (key == 0) {
            continue;
        }
        const uint32_t typeOffset = key - 0x1Du;
        uint32_t caseIndex = 6;
        if (typeOffset <= 0x22u) {
            caseIndex = kCaseBySettlerType[typeOffset];
        }
        uint32_t value = 0;
        if (caseIndex < 6) {
            value = SumThree(counts + playerIndex + kFirstTypeOfCase[caseIndex]);
        } else if (flagByte != 0) {
            if (owner != nullptr) {
                value = static_cast<uint32_t>(S4R_CEcoSector_Word24(owner, static_cast<int32_t>(key)));
            }
        } else {
            value = game::ai::CAIMain::PlayerKindCounter(key + playerIndex);
        }
        entry.value = static_cast<int32_t>(value);
    }

    record->value54B = static_cast<int32_t>(S4R_CEcoSectorManager_Value(kStatisticHelper, static_cast<int>(player)));
    record->numerator = static_cast<int32_t>(S4R_CEcoSectorManager_Base(kStatisticHelper, static_cast<int>(player)));
    record->denominator = static_cast<int32_t>(static_cast<uint32_t>(record->value54B) - static_cast<uint32_t>(record->numerator));
    const uint32_t table = counts[playerIndex + 1u];
    record->value552 = static_cast<int32_t>(S4R_CEcoSectorManager_Count(kStatisticHelper, static_cast<int>(player)));
    record->value551 = static_cast<int32_t>(table - static_cast<uint32_t>(record->value552));
    if (flagByte != 0) {
        uint32_t ownerValue = 0;
        if (owner != nullptr) {
            ownerValue = static_cast<uint32_t>(S4R_CEcoSector_Word24(owner, 1));
        }
        uint32_t removed = 0;
        if (index > 0) {
            removed = static_cast<uint32_t>(S4R_CEcoSectorManager_CountTakenIn(kStatisticHelper, index));
        }
        record->value54D = static_cast<int32_t>(removed);
        record->firstValue = static_cast<int32_t>(ownerValue - removed);
    } else {
        record->value54D = record->value552;
        record->firstValue = record->value551;
    }
    record->firstDword = 0x1D;

    const unsigned type = static_cast<uint8_t>(refresh) != 0 ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    engine::CEvn_Event ev(type, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(record)));
    uint32_t result = 0;
    if (events != nullptr) {
        result = events->SendAMessage(ev) ? 1u : 0u;
    }
    return result;
}

} /* namespace game::info */

/* 0x004A9140 (virtual slot 1 of CSettlerStatisticInfo, thiscall with no arguments; ret): the record size, 0x148. The object
   (ECX) is not used. */
uint32_t CC_CDECL S4R_CSettlerStatisticInfo_Command4572E0(void *source, uint32_t refresh, uint32_t detailFlag)
{
    const uint32_t result = game::info::CSettlerStatisticInfo::Command(source, refresh, detailFlag);
    S4R_NO_TAIL_JUMP();
    return result;
}
