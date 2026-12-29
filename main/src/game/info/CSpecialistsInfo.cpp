/**
 * @file CSpecialistsInfo.cpp
 * @brief CSpecialistsInfo (namespace game::info; info record at 0x00794550, vtable 0x005D7414, size 0x44)
 * @details
 *   `src/game/info/CSpecialistsInfo.cpp` (with `CSpecialistsInfo.hpp`)
 *   the constructor 0x004A8FE0 (`Construct`, hooked) and the slot-1 size function 0x004A9000 (`GetSize`, hooked); the readers (CInputProcessor::DispatchSelectedKind) are rebuilt.
 */

/* game/info/CSpecialistsInfo.cpp - the constructor and the slot-1 size function of the info record CSpecialistsInfo (vtable 0x005D7414,
   object 0x00794550). Both are rebuilt from the original code: the constructor 0x004A8FE0, the size function
   0x004A9000. */
#include "game/objects/ObjectKind.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/SettlerTypeEntry.hpp"
#include "game/info/CSpecialistsInfo.hpp"
#include "game/info/CSpecialistsInfo.hpp"
#include "engine/IEventEngine.hpp"
#include "CInputProcessor.hpp"

game::info::CSpecialistsInfo game::info::CSpecialistsInfo::s_instance;

using game::simulation::SettlerKind;

namespace game::info {

/* 0x004A8FE0 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CSpecialistsInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}


namespace {

uint32_t &DwordAtSp(uint8_t *base, uint32_t offset) { return *reinterpret_cast<uint32_t *>(base + offset); }

} /* namespace */

/* 0x457BC0 (see the header). The block offset per type (the jump table at 0x457D30): 0x2E: +0x20, 0x2F: +0x2C, 0x30: +0x38,
   0x31: +0x14, 0x32: +8; other types add nothing. */
uint32_t CSpecialistsInfo::Command(CSpecialistsInfo *record, uint32_t flag)
{
    uint8_t *const r = reinterpret_cast<uint8_t *>(record);
    void *const vtable = *reinterpret_cast<void *const *>(r);
    ((void (CC_THISCALL *)(void *))reinterpret_cast<void *const *>(vtable)[0])(r);

    const msvc6::Vector<uint16_t> &selection = game::CInputProcessor::Instance().selectedIds;
    const uint16_t *const ids = selection.first;
    uint32_t selectedCount = 0;
    if (ids != nullptr) {
        selectedCount = static_cast<uint32_t>(selection.last - ids);
    }
    for (uint32_t i = 0; i < selectedCount; ++i) {
        const uint32_t id = ids[i];
        const game::simulation::ObjectBase *const object = game::simulation::CObjectList::Instance()[id];
        if (object == nullptr || object->kind != game::simulation::ObjectKind::Settler) {
            continue;
        }
        const uint32_t type = object->type;
        uint32_t offset = 0;
        switch (object->settlerKind) {
        case SettlerKind::Saboteur: offset = 0x20u; break;
        case SettlerKind::Pioneer: offset = 0x2Cu; break;
        case SettlerKind::Thief: offset = 0x38u; break;
        case SettlerKind::Geologist: offset = 0x14u; break;
        case SettlerKind::Gardener: offset = 0x08u; break;
        default: continue;
        }
        uint8_t *const block = r + offset;
        const game::RaceKind edi = object->Race();
        const uint32_t cap = game::roles::SettlerTypeEntry::At(type + 70u * static_cast<unsigned>(edi)).maxHealth;
        uint32_t amount = object->health;
        if (amount > cap) {
            amount = cap;
        }
        DwordAtSp(block, 0x00) += amount;
        DwordAtSp(block, 0x04) += cap - amount;
        DwordAtSp(block, 0x08) += 1u;
    }

    DwordAtSp(r, 0x04) = 0x13;

    /* the flag is 0 when the input processor opens the panel and 1 in the periodic refresh of CLogic::Update */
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

/* 0x004A9000 (virtual slot 1 of CSpecialistsInfo, thiscall with no arguments; ret): the record size, 0x44. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CSpecialistsInfo_GetSize(game::info::CSpecialistsInfo *self) {
    (void)self;
    return game::info::CSpecialistsInfo::kSize;
}

/* Hook entry of the constructor 0x004A8FE0: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CSpecialistsInfo_Construct() {
    game::info::CSpecialistsInfo::Instance().Construct();
}

uint32_t CC_CDECL S4R_CSpecialistsInfo_Command457BC0(game::info::CSpecialistsInfo *record, uint32_t flag)
{
    const uint32_t result = game::info::CSpecialistsInfo::Command(record, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}
