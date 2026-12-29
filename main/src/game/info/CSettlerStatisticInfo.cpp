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
#include "game/RttiTypes.hpp"
#include "game/ai/CAIMain.hpp"
#include "engine/IEventEngine.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "CInputProcessor.hpp"
#include "game/CPlayerManager.hpp"

game::info::CSettlerStatisticInfo game::info::CSettlerStatisticInfo::s_instance;

namespace game::info {

/* 0x004A9120 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CSettlerStatisticInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}


namespace {

/* The helper object of the original's getters (0x779890) and the owner table (0x7798A4) and the player's per-type tables. */
game::ecosector::CEcoSectorManager *const kStatisticHelper = &game::ecosector::CEcoSectorManager::Instance();

uint32_t &DwordAtStat(uint8_t *base, uint32_t offset) { return *reinterpret_cast<uint32_t *>(base + offset); }

uint32_t ReadGameDword(uintptr_t address) { return *reinterpret_cast<const uint32_t *>(address); }

/* The sum of the three dwords at table + 4 * index (the three values of the original's per-player tables). */
uint32_t SumThreeAt(uintptr_t table, uint32_t index)
{
    const uintptr_t at = table + 4u * index;
    return ReadGameDword(at) + ReadGameDword(at + 4u) + ReadGameDword(at + 8u);
}

} /* namespace */

/* 0x4572E0 (see the header). The case of a key (type 0x1D..0x3F) comes from the byte table 0x4575FC; cases 0..5 sum three dwords of the
   per-player tables at 0x72CE4C, 0x72CE58, 0x72CE64, 0x72CE70, 0x72CE7C, 0x72CECC (index 67 * player); the other keys read 0x72CDD8
   (index key + 67 * player), or with the flag set the getter 0x49A900 of the owner object (zero when there is none). */
uint32_t CSettlerStatisticInfo::Command(void *source, uint32_t refresh, uint32_t detailFlag)
{
    const uintptr_t kCaseTables[6] = {reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0x9FC)), reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA08)), reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA14)), reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA20)), reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA2C)), reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0xA7C))};
    const uint8_t flagByte = static_cast<uint8_t>(detailFlag);

    /* __RTDynamicCast(source, 0, CInfoExchange, CSettlerStatisticInfo, 0) */
    void *const cast = msvc6::RTDynamicCast(
        source, 0, game::RttiTypes::InfoExchange(), reinterpret_cast<const void *>(uintptr_t(0x0062BEA0u)), 0);
    if (cast == nullptr) {
        return 0;
    }
    uint8_t *const r = static_cast<uint8_t *>(cast);
    const uint32_t player = game::CPlayerManager::LocalPlayer();
    const uint32_t playerIndex = 67u * player;
    r[0x08] = flagByte;

    /* with the flag set: the cursor's index (0x4A1D00) and its owner object (the owner table at 0x7798A4) */
    int32_t index = 0;
    uint8_t *owner = nullptr;
    if (flagByte != 0) {
        index = static_cast<int32_t>(S4R_CursorIndex4A1D00());
        if (index > 0) {
            owner = reinterpret_cast<uint8_t *>(game::ecosector::CEcoSectorManager::Instance().slots[static_cast<uint32_t>(index)]);
        }
    }

    for (uint32_t i = 0; i < 36; ++i) {
        uint8_t *const entry = r + 0x28u + 8u * i;
        const uint32_t key = DwordAtStat(entry, 0);
        if (key == 0) {
            continue;
        }
        const uint32_t typeOffset = key - 0x1Du;
        uint32_t caseIndex = 6;
        if (typeOffset <= 0x22u) {
            caseIndex = *reinterpret_cast<const uint8_t *>(uintptr_t(0x004575FCu) + typeOffset);
        }
        uint32_t value = 0;
        if (caseIndex < 6) {
            value = SumThreeAt(kCaseTables[caseIndex], playerIndex);
        } else if (flagByte != 0) {
            if (owner != nullptr) {
                value = static_cast<uint32_t>(S4R_CEcoSector_Word24(reinterpret_cast<game::ecosector::CEcoSector *>(owner), static_cast<int32_t>(key)));
            }
        } else {
            value = game::ai::CAIMain::PlayerKindCounter(key + playerIndex);
        }
        DwordAtStat(entry, 4) = value;
    }

    DwordAtStat(r, 0x0C) = static_cast<uint32_t>(S4R_CEcoSectorManager_Value(kStatisticHelper, static_cast<int>(player)));
    DwordAtStat(r, 0x10) = static_cast<uint32_t>(S4R_CEcoSectorManager_Base(kStatisticHelper, static_cast<int>(player)));
    DwordAtStat(r, 0x14) = DwordAtStat(r, 0x0C) - DwordAtStat(r, 0x10);
    const uint32_t table = ReadGameDword(uintptr_t(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0x98C))) + 4u * playerIndex);
    DwordAtStat(r, 0x1C) = static_cast<uint32_t>(S4R_CEcoSectorManager_Count(kStatisticHelper, static_cast<int>(player)));
    DwordAtStat(r, 0x18) = table - DwordAtStat(r, 0x1C);
    if (flagByte != 0) {
        uint32_t ownerValue = 0;
        if (owner != nullptr) {
            ownerValue = static_cast<uint32_t>(S4R_CEcoSector_Word24(reinterpret_cast<game::ecosector::CEcoSector *>(owner), 1));
        }
        uint32_t removed = 0;
        if (index > 0) {
            removed = static_cast<uint32_t>(S4R_CEcoSectorManager_CountTakenIn(kStatisticHelper, index));
        }
        DwordAtStat(r, 0x24) = removed;
        DwordAtStat(r, 0x20) = ownerValue - removed;
    } else {
        DwordAtStat(r, 0x24) = DwordAtStat(r, 0x1C);
        DwordAtStat(r, 0x20) = DwordAtStat(r, 0x18);
    }
    DwordAtStat(r, 0x04) = 0x1D;

    const unsigned type = static_cast<uint8_t>(refresh) != 0 ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    engine::CEvn_Event ev(type, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(r)));
    uint32_t result = 0;
    if (events != nullptr) {
        result = events->SendAMessage(ev) ? 1u : 0u;
    }
    return result;
}

} /* namespace game::info */

/* 0x004A9140 (virtual slot 1 of CSettlerStatisticInfo, thiscall with no arguments; ret): the record size, 0x148. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CSettlerStatisticInfo_GetSize(game::info::CSettlerStatisticInfo *self) {
    (void)self;
    return game::info::CSettlerStatisticInfo::kSize;
}

/* Hook entry of the constructor 0x004A9120: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CSettlerStatisticInfo_Construct() {
    game::info::CSettlerStatisticInfo::Instance().Construct();
}

uint32_t CC_CDECL S4R_CSettlerStatisticInfo_Command4572E0(void *source, uint32_t refresh, uint32_t detailFlag)
{
    const uint32_t result = game::info::CSettlerStatisticInfo::Command(source, refresh, detailFlag);
    S4R_NO_TAIL_JUMP();
    return result;
}
