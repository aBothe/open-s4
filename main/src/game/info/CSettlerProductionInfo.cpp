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

game::info::CSettlerProductionInfo game::info::CSettlerProductionInfo::s_instance;

namespace game::info {

/* 0x004A9160 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CSettlerProductionInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}


namespace {

uint32_t &DwordAt(uint8_t *base, uint32_t offset) { return *reinterpret_cast<uint32_t *>(base + offset); }

} /* namespace */

/* 0x457620 (see the header). The getters are the rebuilt S4R_CEcoSector_Word24 (0x49A900), S4R_EntryLookup49BEB0 (0x49BEB0) and
   S4R_EntryChainSum49A960 (0x49A960). */
uint32_t CSettlerProductionInfo::Command(CSettlerProductionInfo *record, uint32_t flag)
{
    static const uint32_t kKeys[5] = {0x30u, 0x32u, 0x31u, 0x2Eu, 0x2Fu};
    uint8_t *const r = reinterpret_cast<uint8_t *>(record);
    void *const vtable = *reinterpret_cast<void *const *>(r);
    ((void (CC_THISCALL *)(void *))reinterpret_cast<void *const *>(vtable)[0])(r);

    const uint32_t index = S4R_FindOwnedObjectAtCursor458000();
    bool owned = false;
    uint8_t *object = nullptr;
    if (index != 0) {
        object = reinterpret_cast<uint8_t *>(game::ecosector::CEcoSectorManager::Instance().slots[index]);
        owned = static_cast<uint32_t>(object[0x12]) == game::CPlayerManager::LocalPlayer();
    }

    if (owned) {
        const uint32_t player = game::CPlayerManager::LocalPlayer();
        const uint32_t word20 = *reinterpret_cast<const uint16_t *>(object + 0x20);
        const int32_t diff = static_cast<int32_t>(
            static_cast<uint32_t>(S4R_CEcoSector_Word24(reinterpret_cast<game::ecosector::CEcoSector *>(object), 1)) - word20);
        DwordAt(r, 0x98) = diff > 0 ? static_cast<uint32_t>(diff) : 0u;

        const uint32_t a = 67u * player + 0x262u;
        const uint32_t c = static_cast<uint32_t>(game::CPlayerManager::Info(player).race);
        for (uint32_t i = 0; i < 5; ++i) {
            uint8_t *const block = r + 8u + 0x18u * i;
            const uint32_t key = kKeys[i];
            DwordAt(block, 0x00) = key;
            DwordAt(block, 0x04) = *reinterpret_cast<const uint32_t *>(reinterpret_cast<uintptr_t>(&game::simulation::CSettlers::Instance()) + 4u * (a + key));
            DwordAt(block, 0x08) = static_cast<uint32_t>(S4R_EntryLookup49BEB0(object, key));
            const uint32_t kind = game::roles::SettlerTypeEntry::At(key + 70u * c).sectorGoal;
            const int32_t sum = static_cast<int32_t>(S4R_EntryChainSum49A960(object, kind));
            block[0x0C] = sum > 0 ? 1 : 0;
            DwordAt(block, 0x10) = static_cast<uint32_t>(sum);
        }
        r[0x9C] = 1;
    } else {
        DwordAt(r, 0x98) = 0;
        for (uint32_t i = 0; i < 5; ++i) {
            r[0x14u + 0x18u * i] = 0;
            r[0x15u + 0x18u * i] = 0;
        }
        r[0x9C] = 0;
    }
    DwordAt(r, 0x04) = 0x1E;

    const unsigned type = static_cast<uint8_t>(flag) != 0 ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    engine::CEvn_Event ev(type, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(r)));
    uint32_t result = 0;
    if (events != nullptr) {
        result = events->SendAMessage(ev) ? 1u : 0u;
    }
    return result;
}

} /* namespace game::info */

/* 0x004A9180 (virtual slot 1 of CSettlerProductionInfo, thiscall with no arguments; ret): the record size, 0xA0. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CSettlerProductionInfo_GetSize(game::info::CSettlerProductionInfo *self) {
    (void)self;
    return game::info::CSettlerProductionInfo::kSize;
}

/* Hook entry of the constructor 0x004A9160: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CSettlerProductionInfo_Construct() {
    game::info::CSettlerProductionInfo::Instance().Construct();
}

uint32_t CC_CDECL S4R_CSettlerProductionInfo_Command457620(game::info::CSettlerProductionInfo *record, uint32_t flag)
{
    const uint32_t result = game::info::CSettlerProductionInfo::Command(record, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}
