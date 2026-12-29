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

game::info::CFreeCarrierInfo game::info::CFreeCarrierInfo::s_instance;

namespace game::info {

/* 0x004a91a0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7468 at +0. */
void CFreeCarrierInfo::Construct() {
    kind = 0;  /* +0x04: mov [0x00793f74], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}


/* The field writes of the command, by offset into the record. The SEH frame of the original (a catch-all around the body) is not
   reproduced: nothing on this path raises. */
namespace {

uint32_t &DwordAt(uint8_t *base, uint32_t offset) { return *reinterpret_cast<uint32_t *>(base + offset); }

} /* namespace */

/* 0x457800 (see the header). The object's getters are the rebuilt S4R_CEcoSector_Word24 (0x49A900, word of an index),
   S4R_CEcoSector_KeyValueByte (0x49C2C0, key value) and S4R_EntryChainSum49A960 (0x49A960, sum over the chain at +0x130).
   The word of the object at +0x20 is zero-extended. */
uint32_t CFreeCarrierInfo::Command(CFreeCarrierInfo *record, uint32_t flag)
{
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
        auto *const sector = reinterpret_cast<game::ecosector::CEcoSector *>(object);
        const uint32_t w1 = static_cast<uint32_t>(S4R_CEcoSector_Word24(sector, 1));
        DwordAt(r, 0x08) = w1;
        const uint32_t w20 = *reinterpret_cast<const uint16_t *>(object + 0x20);
        DwordAt(r, 0x0C) = w20;
        DwordAt(r, 0x10) = w1 - w20;
        DwordAt(r, 0x14) = static_cast<uint32_t>(S4R_CEcoSector_Word24(sector, 2));
        DwordAt(r, 0x18) = static_cast<uint32_t>(S4R_CEcoSector_KeyValueByte(sector, 2));
        r[0x1C] = static_cast<int32_t>(S4R_EntryChainSum49A960(object, 0x1F)) > 0;
        DwordAt(r, 0x20) = S4R_EntryChainSum49A960(object, 0x1F);
        DwordAt(r, 0x24) = static_cast<uint32_t>(S4R_CEcoSector_Word24(sector, 3));
        DwordAt(r, 0x28) = static_cast<uint32_t>(S4R_CEcoSector_KeyValueByte(sector, 3));
        r[0x2C] = static_cast<int32_t>(S4R_EntryChainSum49A960(object, 0x12)) > 0;
        DwordAt(r, 0x30) = S4R_EntryChainSum49A960(object, 0x12);
        r[0x34] = 1;
    } else {
        DwordAt(r, 0x08) = 0;
        DwordAt(r, 0x0C) = 0;
        DwordAt(r, 0x10) = 0;
        DwordAt(r, 0x14) = 0;
        DwordAt(r, 0x18) = 0;
        r[0x1C] = 0;
        DwordAt(r, 0x24) = 0;
        DwordAt(r, 0x28) = 0;
        r[0x2C] = 0;
        r[0x34] = 0;
    }
    DwordAt(r, 0x04) = 0x1F;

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

/* 0x004a91c0 (virtual slot 1 of CFreeCarrierInfo, thiscall, ret 0): mov eax, 0x38; ret. */
uint32_t CC_THISCALL S4R_CFreeCarrierInfo_GetSize(game::info::CFreeCarrierInfo *self) {
    (void)self;
    return game::info::CFreeCarrierInfo::kSize;
}

void S4R_CFreeCarrierInfo_Construct(void) { game::info::CFreeCarrierInfo::Instance().Construct(); }

uint32_t CC_CDECL S4R_CFreeCarrierInfo_Command457800(game::info::CFreeCarrierInfo *record, uint32_t flag)
{
    const uint32_t result = game::info::CFreeCarrierInfo::Command(record, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}
