/* game/roles/buildings/CTradingBuildingRole_TargetCapacity.cpp - CTradingBuildingRole::TargetRoomForKind (0x43F290) and
   CTradingBuildingRole::TargetFreeCapacity (0x43F380). Both read the one trade target of the role, chosen by the flags in this order:
   flag27C (the ship of field278, kind 2 or 4), flag288 (the donkey of field284: the task of a kind 1 object), flag294 (the cart of
   field290, kind 2 or 4). Nothing else is chosen, so the answer is 0 when no flag is set. The names are guesses.
   Bug of the original kept: an id whose object is missing (or not of the kind) is passed on as a null object, and the call reads
   from it (address 0x64 for the donkey's task), as the original does. */
#include "msvc6.h"
#include "game/roles/buildings/CTradingBuildingRole.hpp"
#include "game/objects/CCart.hpp"
#include "game/objects/CTransportShip.hpp"
#include "game/objects/CSettler.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/settlers/CDonkeyRole.hpp"
#include "game/simulation/CObjectList.hpp"

namespace {

/* the object of the id when it is of kind 2 or 4 (a ship or a cart), else null */
game::simulation::ObjectBase *TargetShipOrCartOfId(uint32_t id)
{
    game::simulation::ObjectBase *const object = game::simulation::CObjectList::Instance()[id];
    if (object == nullptr)
        return nullptr;
    const uint8_t kind = static_cast<uint8_t>(object->kind);
    return (kind == 2 || kind == 4) ? object : nullptr;
}

/* the object of the id when it is of kind 1 (a settler), else null */
game::simulation::ObjectBase *TargetSettlerOfId(uint32_t id)
{
    game::simulation::ObjectBase *const object = game::simulation::CObjectList::Instance()[id];
    if (object == nullptr || static_cast<uint8_t>(object->kind) != 1)
        return nullptr;
    return object;
}

/* the donkey's task: the role at +0x64 of the settler (read without a check, as the original does) */
game::roles::settlers::CDonkeyRole *TargetDonkeyTaskOf(game::simulation::ObjectBase *settler)
{
    return static_cast<game::roles::settlers::CDonkeyRole *>(static_cast<game::simulation::CSettler *>(settler)->role);
}

} // namespace

/* 0x43F290 (thiscall, one argument: the kind; ret 4; returns eax): the room for the kind at the target. The ship answers
   RoomForKey (0x4686B0, the argument is its key), the donkey's task KindFreeCapacity (0x448C50), the cart CountRoomFor (0x4617E0). */
int32_t game::roles::buildings::CTradingBuildingRole::TargetRoomForKind(int32_t kind)
{
    if (flag27C != 0)
        return static_cast<game::simulation::CTransportShip *>(TargetShipOrCartOfId(static_cast<uint32_t>(field278)))
            ->RoomForKey(static_cast<uint32_t>(kind));
    if (flag288 != 0)
        return TargetDonkeyTaskOf(TargetSettlerOfId(static_cast<uint32_t>(field284)))->KindFreeCapacity(kind);
    if (flag294 != 0)
        return static_cast<game::simulation::CCart *>(TargetShipOrCartOfId(static_cast<uint32_t>(field290)))->CountRoomFor(kind);
    return 0;
}

/* 0x43F380 (thiscall, no arguments; ret 0; returns eax): the free capacity of the target. The ship answers FreeSlotCapacity
   (0x4686F0), the donkey's task EmptyRecordCapacity (0x448C90), the cart EmptyGoodsCapacity (0x461820). */
int32_t game::roles::buildings::CTradingBuildingRole::TargetFreeCapacity()
{
    if (flag27C != 0)
        return static_cast<int32_t>(
            static_cast<game::simulation::CTransportShip *>(TargetShipOrCartOfId(static_cast<uint32_t>(field278)))->FreeSlotCapacity());
    if (flag288 != 0)
        return TargetDonkeyTaskOf(TargetSettlerOfId(static_cast<uint32_t>(field284)))->EmptyRecordCapacity();
    if (flag294 != 0)
        return static_cast<game::simulation::CCart *>(TargetShipOrCartOfId(static_cast<uint32_t>(field290)))->EmptyGoodsCapacity();
    return 0;
}

/* 0x43F290 (thiscall, one argument: the kind; ret 4; returns eax) */
int32_t CC_THISCALL S4R_CTradingBuildingRole_TargetRoomForKind(game::roles::buildings::CTradingBuildingRole *self, int32_t kind)
{
    const int32_t result = self->TargetRoomForKind(kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x43F380 (thiscall, no arguments; ret 0; returns eax) */
int32_t CC_THISCALL S4R_CTradingBuildingRole_TargetFreeCapacity(game::roles::buildings::CTradingBuildingRole *self)
{
    const int32_t result = self->TargetFreeCapacity();
    S4R_NO_TAIL_JUMP();
    return result;
}
