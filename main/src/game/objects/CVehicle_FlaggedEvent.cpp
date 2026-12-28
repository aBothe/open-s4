/**
 * @file CVehicle_FlaggedEvent.cpp
 * @brief CVehicle::FlaggedEvent (0x469EA0, thiscall, two stack arguments, ret 8)
 * @details
 *   The expiry handler of kind 6 (CFutureEvents::Record::CallVehicleFlagged469EA0) runs this on a vehicle whose flag bit
 *   0x2000000 is set. The function sends events through the event manager at 0xA32A28 (CLogic::Current): the sender at +0x24
 *   (its slots 4 and 6) and the manager at +0x20 (its slot 3). Its damage value is the base of the cell of the vehicle's
 *   position (the same rule as CSoldierRole's SoldierBaseDamage) times the type data's scale at +0x38.
 *   The eax the original leaves at its ret is not kept: the only caller discards it.
 */
#include "engine/ExeImage.hpp"
#include "CFutureEvents.hpp"
#include "s4.h"
#include "game/objects/CVehicle.hpp"
#include "game/CPlayerManager.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/CEffects.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/TileRecord.hpp"

namespace game::simulation {

namespace {

/* the base value of the cell under an object (the original's inline code, 0x469EA0 lines 0x469F63 to 0x469FDF): the cell is
   y * width + x of the object's position (x low word, y high word, the width at 0x6829A8); the tile word of the territory map
   (0x9A4124) gives a tile record whose low nibble is the owner. When the owner and the object's player share a team (the team
   table 0x8076DC), the value is the dword at 0x7964F8 + 0x1128 * player, else the one at 0x7964FC + 0x1128 * player. */
int32_t FlaggedEventBaseValue(const ObjectBase *obj)
{
    const int32_t width = game::map::Landscape::Get().Size();
    const uint32_t pos = *reinterpret_cast<const uint32_t *>(&obj->pos);
    const int32_t cell = (static_cast<int32_t>(pos) >> 16) * width + static_cast<int32_t>(pos & 0xFFFFu);
    const uint16_t tile = game::map::Landscape::Get().TerritoryIndex()[cell];
    const uint32_t cellOwner = game::map::TileRecord::At(tile).OwningPlayer();
    const uint32_t player = obj->Player();
    const uint32_t offset = 0x1128u * player;
    if (game::CPlayerManager::Team(static_cast<int>(player)) == game::CPlayerManager::Team(static_cast<int>(cellOwner)))
        return *reinterpret_cast<const int32_t *>(static_cast<uintptr_t>(EXE_ADDRESS(0x007964F8u) + offset));
    return *reinterpret_cast<const int32_t *>(static_cast<uintptr_t>(EXE_ADDRESS(0x007964FCu) + offset));
}

/* the signature of a virtual send with seven stack arguments (the sender's slots 4 and 6 take fewer; see the calls) */
using SendSix = uint32_t(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);

} /* namespace */

/* 0x469EA0 (thiscall, targetObjectId and packedPosition on the stack, ret 8). targetObjectId is an object id (the table 0x738A4C); packedPosition is a packed position.
   The original's order of the sends is kept: the sender's slot 6 or 4 first (its eax becomes the base of the next arguments),
   then a second slot 4 send when arg40 is not 0, then the manager's slot 3 send when the target's flag 0x2000000 is set. */
void CVehicle::FlaggedEvent(uint32_t targetObjectId, uint32_t packedPosition)
{
    CLogic *const logic = CLogic::Current();
    void *const sender = logic->effects;
    const VehicleTypeData *const info = typeData;
    const uint32_t x = packedPosition & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(packedPosition) >> 16;

    /* the first send: slot 4 for race 1 of kind 4, else slot 6 (the vehicle's own position is its second argument) */
    uint32_t sendResult;
    if ((playerAndRace & 0x0Fu) == 1u && type == 4u) {
        sendResult = static_cast<uint32_t>(logic->effects->CallPlaceResourceEntry(0x17, 0, static_cast<int32_t>(x), static_cast<int32_t>(x), 1, 0, 1));
    } else {
        const uint32_t ownPos = *reinterpret_cast<const uint32_t *>(&pos);
        sendResult = reinterpret_cast<SendSix>(VFUNC(sender, 6))(sender, info->arg3C, ownPos, packedPosition, 1u, 0u, 0u);
    }
    const uint32_t next = sendResult + 1u; /* the original's ebx + 1 */

    /* the second send, only when the type data's arg40 is not 0 */
    if (info->arg40 != 0u) {
        logic->effects->CallPlaceResourceEntry(static_cast<int32_t>(info->arg40), static_cast<int32_t>(info->arg44), static_cast<int32_t>(x), y, static_cast<int32_t>(next), 0, 1);
    }

    /* the damage: (base * scale38 + 127) >> 8 (signed; the product wraps as 32 bits), and 1 when that is 0 */
    const int32_t base = FlaggedEventBaseValue(this);
    const int32_t product = static_cast<int32_t>(static_cast<uint32_t>(base) * static_cast<uint32_t>(info->scale38));
    const int32_t dmg = (product + 0x7F) >> 8;

    /* the target (the object of the id in the object table) must have the flag 0x2000000 */
    ObjectBase *const target = CObjectList::Instance()[targetObjectId];
    if ((static_cast<uint32_t>(target->flags) & 0x02000000u) != 0) {
        CFutureEvents *const events = logic->futureEvents;
        const uint32_t dmgOut = dmg != 0 ? static_cast<uint32_t>(dmg) : 1u;
        const uint32_t owner = Player(); /* the original's eax here is the owner nibble of this vehicle */
        events->CallSchedule(FutureEventKind::Slot2, static_cast<uint32_t>(next), targetObjectId, dmgOut, static_cast<uint32_t>(owner));
    }
}

} /* namespace game::simulation */

/* 0x469EA0 */
void CC_THISCALL S4R_CVehicle_FlaggedEvent(game::simulation::CVehicle *self, uint32_t targetObjectId, uint32_t packedPosition)
{
    self->FlaggedEvent(targetObjectId, packedPosition);
    S4R_NO_TAIL_JUMP();
}
