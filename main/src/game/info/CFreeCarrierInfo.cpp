/**
 * @file CFreeCarrierInfo.cpp
 * @brief CFreeCarrierInfo
 * @details
 *   free carrier info (0x793F70, 0x38 bytes): constructor 0x4A91A0, size 0x4A91C0 rebuilt. Registered by 0x4AB4A0 (command function 0x457800, not rebuilt). NOT RUN.
 */

/* game/info/CFreeCarrierInfo.cpp - the constructor and the slot 1 size function of CFreeCarrierInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CFreeCarrierInfo.hpp"
#include "engine/IEventEngine.hpp"
#include "game/CPlayerManager.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/CEcoManager.hpp"
#include "CInputProcessor.hpp"

alignas(4) uint8_t game::info::CFreeCarrierInfo::s_storage[game::info::CFreeCarrierInfo::kSize];

namespace game::info {

/* 0x004a91a0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7468 at +0. */
CFreeCarrierInfo::CFreeCarrierInfo() {
    kind = 0;  /* +0x04: mov [0x00793f74], 0 */
}

void CFreeCarrierInfo::ConstructInstance() {
    new (&Instance()) CFreeCarrierInfo();
}


/* The SEH frame of the original (a catch-all around the body) is not reproduced: nothing on this path raises. */
/* 0x457800 (see the header). The object's getters are the rebuilt S4R_CEcoSector_Word24 (0x49A900, word of an index),
   S4R_CEcoSector_KeyValueByte (0x49C2C0, key value) and S4R_EntryChainSum49A960 (0x49A960, sum over the chain at +0x130).
   The word of the object at +0x20 is zero-extended. */
uint32_t CFreeCarrierInfo::Command(CFreeCarrierInfo *record, uint32_t flag)
{
    record->Reset();

    const uint32_t index = S4R_FindOwnedObjectAtCursor458000();
    bool owned = false;
    game::ecosector::CEcoSector *sector = nullptr;
    if (index != 0) {
        sector = reinterpret_cast<game::ecosector::CEcoSector *>(game::ecosector::CEcoSectorManager::Instance().slots[index]);
        owned = static_cast<uint32_t>(sector->owner) == static_cast<uint32_t>(game::CPlayerManager::LocalPlayer());
    }

    if (owned) {
        const uint32_t w1 = static_cast<uint32_t>(S4R_CEcoSector_Word24(sector, 1));
        record->value08 = static_cast<int32_t>(w1);
        const uint32_t w20 = sector->word20;
        record->value0C = static_cast<int32_t>(w20);
        record->value10 = static_cast<int32_t>(w1 - w20);
        record->value14 = static_cast<int32_t>(S4R_CEcoSector_Word24(sector, 2));
        record->value18 = static_cast<int32_t>(S4R_CEcoSector_KeyValueByte(sector, 2));
        record->flag1C = static_cast<int32_t>(S4R_EntryChainSum49A960(reinterpret_cast<uint8_t *>(sector), 0x1F)) > 0;
        record->value20 = static_cast<int32_t>(S4R_EntryChainSum49A960(reinterpret_cast<uint8_t *>(sector), 0x1F));
        record->value24 = static_cast<int32_t>(S4R_CEcoSector_Word24(sector, 3));
        record->value28 = static_cast<int32_t>(S4R_CEcoSector_KeyValueByte(sector, 3));
        record->flag2C = static_cast<int32_t>(S4R_EntryChainSum49A960(reinterpret_cast<uint8_t *>(sector), 0x12)) > 0;
        record->value30 = static_cast<int32_t>(S4R_EntryChainSum49A960(reinterpret_cast<uint8_t *>(sector), 0x12));
        record->flag34 = 1;
    } else {
        record->value08 = 0;
        record->value0C = 0;
        record->value10 = 0;
        record->value14 = 0;
        record->value18 = 0;
        record->flag1C = 0;
        record->value24 = 0;
        record->value28 = 0;
        record->flag2C = 0;
        record->flag34 = 0;
    }
    record->kind = 0x1F;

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

uint32_t CC_CDECL S4R_CFreeCarrierInfo_Command457800(game::info::CFreeCarrierInfo *record, uint32_t flag)
{
    const uint32_t result = game::info::CFreeCarrierInfo::Command(record, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}
