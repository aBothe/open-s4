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
#include "game/objects/CSettler.hpp"
#include "game/cheats/Menuman.hpp"
#include "game/cheats/NonOriginalCheatsFlag.hpp"

alignas(4) uint8_t game::info::CSpecialistsInfo::s_storage[game::info::CSpecialistsInfo::kSize];

using game::simulation::SettlerKind;

namespace game::info {

/* 0x004A8FE0 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
CSpecialistsInfo::CSpecialistsInfo() {
    firstDword = 0;
}

void CSpecialistsInfo::ConstructInstance() {
    new (&Instance()) CSpecialistsInfo();
}


/* 0x457BC0 (see the header). The row of rows[] per type (the jump table at 0x457D30): 0x2E: 2, 0x2F: 3, 0x30: 4,
   0x31: 1, 0x32: 0; other types add nothing. */
uint32_t CSpecialistsInfo::Command(CSpecialistsInfo *record, uint32_t flag)
{
    record->Reset();

    const msvc6::Vector<uint16_t> &selection = game::CInputProcessor::Instance().selectedIds;
    const uint16_t *const ids = selection.first;
    uint32_t selectedCount = 0;
    if (ids != nullptr) {
        selectedCount = static_cast<uint32_t>(selection.last - ids);
    }
#if S4R_NON_ORIGINAL_CHEATS
    game::GuiPercentRow menumen{}; /* not in the original: shown apart from the pioneers they are stored as */
#endif
    for (uint32_t i = 0; i < selectedCount; ++i) {
        const uint32_t id = ids[i];
        const game::simulation::CSettler *const object = game::simulation::CObjectList::Instance().Get<game::simulation::CSettler>(id);
        if (object == nullptr) {
            continue;
        }
        const uint32_t type = object->type;
        uint32_t index = 0;
        switch (object->settlerKind) {
        case SettlerKind::Saboteur: index = 2; break;
        case SettlerKind::Pioneer: index = 3; break;
        case SettlerKind::Thief: index = 4; break;
        case SettlerKind::Geologist: index = 1; break;
        case SettlerKind::Gardener: index = 0; break;
        default: continue;
        }
#if S4R_NON_ORIGINAL_CHEATS
        game::GuiPercentRow &row = game::cheats::Menuman::IsMenuman(*object) ? menumen : record->rows[index];
#else
        game::GuiPercentRow &row = record->rows[index];
#endif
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

    record->firstDword = 0x13;
#if S4R_NON_ORIGINAL_CHEATS
    game::cheats::Menuman::ShowInSpecialistPanel(menumen);
#endif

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

/* 0x004A9000 (virtual slot 1 of CSpecialistsInfo, thiscall with no arguments; ret): the record size, 0x44. The object
   (ECX) is not used. */
uint32_t CC_CDECL S4R_CSpecialistsInfo_Command457BC0(game::info::CSpecialistsInfo *record, uint32_t flag)
{
    const uint32_t result = game::info::CSpecialistsInfo::Command(record, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}
