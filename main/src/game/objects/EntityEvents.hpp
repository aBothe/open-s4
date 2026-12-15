/* game/objects/EntityEvents.hpp - the event vector of the animated entities (+0x34) and the loop that hands its events on */
#ifndef S4R_ENTITYEVENTS_HPP
#define S4R_ENTITYEVENTS_HPP

#include "msvc6.h"
#include "msvc6_vector.h"
#include "game/CEntityEvent.hpp"
#include "game/objects/ObjectBase.hpp"

namespace game::simulation {

/* 0x470CD0 (thiscall, no arguments; ret 0; named after the game's trace line): the events of the vector are taken off the front
   one by one, bit 31 of the object's field14 is cleared, the trace line is written and the object's slot 27 (HandleEvent) gets
   the event. True when the last handler left bit 31 clear; false when there was no event. The vector is at +0x34 in
   MovingEntity, CBuilding and CPile (the original code reads it by that offset for all of them). EntityEvents.cpp */
bool ConvertEventIntoGoal(ObjectBase *entity, msvc6::Vector<CEntityEvent> &events);

}

/* the hook entry for 0x470CD0 */
uint8_t CC_THISCALL S4R_ConvertEventIntoGoal(game::simulation::ObjectBase *self);

#endif
