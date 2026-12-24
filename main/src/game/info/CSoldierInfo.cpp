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
#include "game/info/CSoldierInfo.hpp"
#include "game/info/CSoldierInfo.hpp"
#include "engine/IEventEngine.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/CPlayerManager.hpp"

using game::simulation::SettlerKind;

namespace game::info {

/* 0x004A8FA0 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CSoldierInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}


namespace {

uint32_t &DwordAtS(uint8_t *base, uint32_t offset) { return *reinterpret_cast<uint32_t *>(base + offset); }

} /* namespace */

/* 0x457970 (see the header). The block offset per map value of the type table 0x457B94 (the original's jump table at 0x457B74):
   0 and 1: 12*type - 0x154; 2: 12*type - 0x178; 3: 12*type - 0x19C; 4: 0x74; 5: 0x80; 6: 12*type - 0x28C; 7: no block. */
uint32_t CSoldierInfo::Command(CSoldierInfo *record, uint32_t flag)
{
    uint8_t *const r = reinterpret_cast<uint8_t *>(record);
    void *const vtable = *reinterpret_cast<void *const *>(r);
    ((void (CC_THISCALL *)(void *))reinterpret_cast<void *const *>(vtable)[0])(r);

    const uint32_t begin = *reinterpret_cast<const uint32_t *>(0x00794C0Cu);
    const uint32_t end = *reinterpret_cast<const uint32_t *>(0x00794C10u);
    uint32_t selectedCount = 0;
    if (begin != 0u) {
        selectedCount = static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 1);
    }
    /* the original overwrites the flag argument with the count (the stack slot is shared); the event below reads the count */
    (void)flag;

    const uint16_t *ids = reinterpret_cast<const uint16_t *>(begin);
    for (uint32_t i = 0; i < selectedCount; ++i) {
        const uint32_t id = ids[i];
        const game::simulation::ObjectBase *const object = game::simulation::CObjectList::Instance()[id];
        if (object == nullptr || object->kind != game::simulation::ObjectKind::Settler) {
            continue;
        }
        const uint32_t type = object->type;
        const uint32_t cls = type - static_cast<uint32_t>(SettlerKind::Swordsman_01);
        if (cls > 0x22u) {
            continue;
        }
        const uint8_t map = *reinterpret_cast<const uint8_t *>(0x00457B94u + cls);
        uint32_t offset = 0;
        switch (map) {
        case 0:
        case 1: offset = 12u * type - 0x154u; break;
        case 2: offset = 12u * type - 0x178u; break;
        case 3: offset = 12u * type - 0x19Cu; break;
        case 4: offset = 0x74u; break;
        case 5: offset = 0x80u; break;
        case 6: offset = 12u * type - 0x28Cu; break;
        default: continue;
        }
        uint8_t *const block = r + offset;
        const game::RaceKind edi = object->Race();
        const uint32_t cap = *reinterpret_cast<const uint8_t *>(0x0072E14Au + 4u * (11u * (type + 70u * static_cast<unsigned>(edi))));
        uint32_t amount = object->health;
        if (amount > cap) {
            amount = cap;
        }
        DwordAtS(block, 0x00) += amount;
        DwordAtS(block, 0x04) += cap - amount;
        DwordAtS(block, 0x08) += 1u;
    }

    const uint32_t player = game::CPlayerManager::LocalPlayer();
    const uint32_t slot = 549u * player;
    const uint32_t a = *reinterpret_cast<const uint32_t *>(0x007964FCu + 8u * slot);
    const uint32_t b = *reinterpret_cast<const uint32_t *>(0x007964F8u + 8u * slot);
    DwordAtS(r, 0x8C) = static_cast<uint32_t>(static_cast<int32_t>((25u * a) << 2) >> 8);
    DwordAtS(r, 0x90) = static_cast<uint32_t>(static_cast<int32_t>((25u * b) << 2) >> 8);
    DwordAtS(r, 0x94) = game::statistics::CStatistic::Instance().PlayerWord1064(player);
    DwordAtS(r, 0x04) = 0x12;

    const unsigned type = static_cast<uint8_t>(selectedCount) != 0 ? engine::EvnEventType::kInfoPanelShow : engine::EvnEventType::kInfoPanelHide;
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    engine::CEvn_Event ev(type, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(r)));
    uint32_t result = 0;
    if (events != nullptr) {
        result = events->SendAMessage(ev) ? 1u : 0u;
    }
    return result;
}

} /* namespace game::info */

/* 0x004A8FC0 (virtual slot 1 of CSoldierInfo, thiscall with no arguments; ret): the record size, 0x98. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CSoldierInfo_GetSize(game::info::CSoldierInfo *self) {
    (void)self;
    return game::info::CSoldierInfo::kSize;
}

/* Hook entry of the constructor 0x004A8FA0: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CSoldierInfo_Construct() {
    game::info::CSoldierInfo::Instance().Construct();
}

uint32_t CC_CDECL S4R_CSoldierInfo_Command457970(game::info::CSoldierInfo *record, uint32_t flag)
{
    const uint32_t result = game::info::CSoldierInfo::Command(record, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}
