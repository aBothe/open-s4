/**
 * @file CInfoExchangeInt.cpp
 * @brief CInfoExchangeInt
 * @details
 *   exchange info record, internal (0x7940E0, 0xC bytes): constructor 0x4A8CE0, size 0x4A8D00 rebuilt. Written by the event handler 0x41F960 (not rebuilt): +4 = 10, +8 = 0 or 1. NOT RUN.
 */

/* game/info/CInfoExchangeInt.cpp - the constructor and the slot 1 size function of CInfoExchangeInt (RTTI); the vtable and the object are in the header. */
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/info/CInfoExchangeInt.hpp"
#include "engine/IEventEngine.hpp"
#include "game/buildings/CBuildingLists.hpp"

alignas(4) uint8_t game::info::CInfoExchangeInt::s_storage[game::info::CInfoExchangeInt::kSize];

using game::simulation::SettlerKind;

using game::simulation::ObjectFlags;

namespace game::info {

/* 0x004a8ce0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7384 at +0. */
CInfoExchangeInt::CInfoExchangeInt() {
    exchangeMode = 0;  /* +0x04: mov [0x007940e4], 0 */
}

void CInfoExchangeInt::ConstructInstance() {
    new (&Instance()) CInfoExchangeInt();
}

} /* namespace game::info */

uint32_t CC_THISCALL S4R_CInfoExchangeInt_Event41F960(void *self)
{
    const game::simulation::CBuilding *const object = static_cast<const game::simulation::CBuilding *>(self);
    void *const sub = object->role;
    void *const subVTable = *reinterpret_cast<void *const *>(sub);
    /* virtual slot 10 of the sub-object (0x28 bytes into the table) */
    const uintptr_t slot = reinterpret_cast<uintptr_t>(reinterpret_cast<void *const *>(subVTable)[10]);
    uint32_t eax = ((uint32_t(CC_THISCALL *)(void *))slot)(sub);
    if (static_cast<uint8_t>(eax) == 0) {
        S4R_NO_TAIL_JUMP();
        return eax;
    }

    *reinterpret_cast<uint32_t *>(uintptr_t((reinterpret_cast<uintptr_t>(&::game::info::CInfoExchangeInt::Instance()) + 0x4u))) = 10u;
    game::info::CInfoExchangeInt::Instance().exchangeFlag = 0u;
    const uint32_t type = object->type;
    eax = type;
    const bool selectedKind = object->settlerKind == SettlerKind::Saboteur || object->settlerKind == SettlerKind::Pioneer ||
        object->settlerKind == SettlerKind::Thief || object->settlerKind == SettlerKind::Gardener || object->settlerKind == SettlerKind::Landscaper;
    if (selectedKind && object->HasFlag(ObjectFlags::Bit25)) {
        eax = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(sub));
        if (static_cast<const game::roles::IBuildingRole *>(sub)->hasTarget != 0u) {
            const uint32_t nibble = object->Player();
            eax = game::buildings::CBuildingLists::Instance().ReachedFlaggedCount(static_cast<int>(nibble), 2);
            if (static_cast<uint8_t>(eax) == 0) {
                game::info::CInfoExchangeInt::Instance().exchangeFlag = 1u;
            }
        }
    }

    engine::IEventEngine *const events = engine::IEventEngine::Current();
    uint32_t result = eax;
    if (events != nullptr) {
        engine::CEvn_Event ev(engine::EvnEventType::kInfoPanelOpen, 0u, reinterpret_cast<uintptr_t>(&game::info::CInfoExchangeInt::Instance()));
        result = events->SendAMessage(ev) ? 1u : 0u;
    }
    S4R_NO_TAIL_JUMP();
    return result;
}
