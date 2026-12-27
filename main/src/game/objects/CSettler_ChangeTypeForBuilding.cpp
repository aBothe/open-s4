/*
 * CSettler_ChangeTypeForBuilding.cpp - CSettler::ChangeTypeForBuilding (0x453F20, CSettler.hpp): the settler changes to a new
 * type, its role's target word becomes the building id and the settler gets the event 1 for that building. The name is a guess;
 * the function has no caller in the image.
 */
#include "game/objects/CSettler.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/EntityConstants.hpp"

namespace game::simulation {

/* 0x453F20 (thiscall, two stack arguments: the new type and the building id; ret 8; void). See CSettler.hpp. */
void CSettler::ChangeTypeForBuilding(unsigned newType, unsigned buildingId)
{
    if (HasFlag(ObjectFlags::OutOfAction))
        return;
    ChangeType(newType, 1, 0);
    role->CallSetWord20(buildingId);
    game::tasks::CEntityEvent event;
    event.vtbl = ENTITY_EVENT_VTBL;
    event.event = 1;
    event.type = 0;
    event.data0 = static_cast<int>(buildingId);
    event.data1 = 0;
    event.data2 = 0;
    CallPostEvent(&event);
}

}

void CC_THISCALL S4R_CSettler_ChangeTypeForBuilding(game::simulation::CSettler *self, unsigned newType, unsigned buildingId)
{
    self->ChangeTypeForBuilding(newType, buildingId);
    S4R_NO_TAIL_JUMP();
}
