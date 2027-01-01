/**
 * @file DrainMatchingEntries.cpp
 * @brief game::unnamed::DrainMatchingEntries (DrainMatchingEntries.hpp): table-driven loop of helper calls on one object.
 */
#include "game/unowned/UnownedObject49B720.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/simulation/CObjectList.hpp"
#include "msvc6.h"
#include "game/unnamed/DrainMatchingEntries.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/roles/buildings/CStorageBuildingRole.hpp"

namespace {

using FirstIndexMethod = uint32_t(CC_THISCALL *)(void *self, uint32_t byteValue, uint32_t constantTwentyTwo);
using EntryProbe = uint32_t(CC_THISCALL *)(void *entry);
using EntryAction = void(CC_THISCALL *)(void *target, uint32_t key);

const auto kFirstIndexMethodAddress = &S4R_CBuildingLists_FirstObject; /* 0x426020 */
const auto kEntryProbeAddress = &S4R_CBuilding_CellRecordHighWord; /* 0x4202D0 */
const auto kEntryActionAddress = &S4R_CStorageBuildingRole_RefreshSectorEntries; /* 0x43AED0 */

constexpr uint8_t kRequiredKind = 8;

} /* namespace */

namespace game::unnamed {

uint32_t DrainMatchingEntries(void *self)
{
    const ::game::unowned::UnownedObject49B720 *object = static_cast<const ::game::unowned::UnownedObject49B720 *>(self);
    const uint32_t byteValue = object->byteValue;
    const uint32_t index = reinterpret_cast<FirstIndexMethod>(kFirstIndexMethodAddress)(&game::buildings::CBuildingLists::Instance(), byteValue, 0x22u);
    if (index == 0) {
        return 0;
    }
    /* the listing has no exit after this point except through the callees' state changes (kept as is) */
    for (;;) {
        game::simulation::ObjectBase *entry = game::simulation::CObjectList::Instance().entries[index];
        game::simulation::CBuilding *candidate = nullptr;
        if (entry != nullptr && static_cast<uint8_t>(entry->kind) == kRequiredKind) {
            candidate = static_cast<game::simulation::CBuilding *>(entry);
        }
        const uint32_t key = object->key;
        if (reinterpret_cast<EntryProbe>(kEntryProbeAddress)(candidate) != key) {
            continue;
        }
        /* a null candidate dereferences here, as the original does */
        void *target = candidate->role;
        reinterpret_cast<EntryAction>(kEntryActionAddress)(target, key);
    }
}

} /* namespace game::unnamed */

uint32_t CC_THISCALL S4R_DrainMatchingEntries_49B720(void *self)
{
    const uint32_t result = game::unnamed::DrainMatchingEntries(self);
    S4R_NO_TAIL_JUMP();
    return result;
}
