/**
 * @file MovingEntity.cpp
 * @brief MovingEntity (RTTI IMovingEntity, vtable 0x5CC494)
 * @details
 *   the constructor 0x479C50 (`Construct`): the base first, then the moving fields (+0x24..+0x54, -1 at +0x30, the id's low byte at +0x34).
 */

/*
 * MovingEntity.cpp - MovingEntity (MovingEntity.hpp): the constructor 0x479C50.
 */
#include "s4.h"
#include "game/objects/MovingEntity.hpp"
#include "game/EntityAction.hpp"

namespace game::simulation {

#define MOVING_ENTITY_VTBL ((void *)0x005CC494)

/* 0x479C50 (thiscall, one argument): the base constructor first, then the fields of the moving entity */
MovingEntity *MovingEntity::Construct(int id)
{
    ObjectBase::Construct(id);
    frame = 0;
    byte25 = 0;
    gfxJob = 0;
    previousSectorListId = 0;
    nextSectorListId = 0;
    dword2C = 0;
    logicUpdateSlot = -1;
    events.alloc = (uint8_t)id;
    events.first = nullptr;
    events.last = nullptr;
    events.end = nullptr;
    byte50 = 0;
    walker = 0;
    heading = game::map::Heading::East;
    stepRemaining = 0;
    action = game::EntityAction::None;
    vtbl = MOVING_ENTITY_VTBL;
    return this;
}

}

/* the hook entry */
game::simulation::MovingEntity *CC_THISCALL S4R_MovingEntity_Construct(game::simulation::MovingEntity *self, int id) { return self->Construct(id); }
