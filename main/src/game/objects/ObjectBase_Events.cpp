/**
 * @file ObjectBase_Events.cpp
 * @brief ObjectBase::ConvertEventIntoGoal (ObjectBase.hpp): the entity's pending events
 * @details
 *   `ConvertEventIntoGoal` (0x470CD0, thiscall, ret 0): takes the events off the front of the entity's event vector (+0x34, a
 *   `msvc6::Vector<CEntityEvent>`; MovingEntity, CBuilding and CPile all have it) one by one, clears bit 31 of field14, writes the
 *   trace line and gives each event to the virtual slot 27 (HandleEvent). True when the last handler left bit 31 clear. Shared by
 *   MovingEntity, CBuilding and CPile: `CBuilding::LogicUpdate` (0x4203B0) and `CPile::LogicUpdate` (0x419D10) call it and then the
 *   role's slot 3 or 10. The original's EH frame (handler 0x5B4598) guards only the event copy on its stack, which has a trivial
 *   destructor; it is not reproduced.
 *   Slot 25 is named `LogicUpdate` for `CAnimal` (was UpdateCounterOrMove) and `CDecoObject` (was NoOpSlot25); `ObjectBase::CallLogicUpdate`
 *   calls it. `CSettler::LogicUpdate` (0x454510) is in `CSettler.cpp`. `CEntityEvent` has the game's field names (`event`, `type`,
 *   `data0..2`) and one header.
 *   Checked: checkrets 0 mismatches; seed traces on Romans 1 and the dark test map identical with the four hooks skipped (the
 *   event loop ran 200 to 400 times from original callers) and with the baselines; a random map renders and exits normally.
 */

/* game/objects/ObjectBase_Events.cpp - see ObjectBase.hpp. */
#include "game/objects/ObjectKind.hpp"
#include "game/objects/IFlyingEntity.hpp"
#include "game/objects/CBuilding.hpp"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"
#include "util/CTraceRing.hpp"

using game::simulation::ObjectFlags;
using game::tasks::CEntityEvent;

namespace game::simulation {

#define ENTITY_SLOT_HANDLE_EVENT 27                  /* the virtual slot that takes an event (the entity's default is a no-op, 0x40D740) */

/* 0x454700 (thiscall on this, one argument: the object index; ret 4; not virtual). The object of the index (no null check, as
   the original) gets this object's id word (+0x08, zero-extended) through its virtual slot 29. A building appends the id to its
   list, a flying entity to its walkers; the callers in the sources pass a building. No other class has a slot 29 that takes
   an argument (the original would break its stack), so nothing is done for one. The callers discard the result. */
uint32_t ObjectBase::GiveOwnIdTo(uint32_t objectIndex)
{
    ObjectBase *target = game::simulation::CObjectList::Instance()[objectIndex];
    const uint32_t ownId = static_cast<uint32_t>(id);
    if (target->kind == ObjectKind::FlyingEntity)
        static_cast<IFlyingEntity *>(target)->NotifyWalkers(ownId);
    else if (target->kind == ObjectKind::Building)
        static_cast<CBuilding *>(target)->AppendIdNode(static_cast<int32_t>(ownId));
    return 0;
}

/* the event vector (+0x34) as MovingEntity and IAnimatedEntity both hold it: ObjectBase itself ends at +0x24 */
struct EventHolder {
    uint8_t unnamed00[0x34];
    msvc6::Vector<CEntityEvent> events;
};
static_assert(offsetof(EventHolder, events) == 0x34, "events");

/* 0x470CD0: while an event is waiting, the first one is copied and taken off (the others move up), bit 31 of field14 is
   cleared, the trace line is written and the entity's slot 27 gets the copy. Returns true when the last event's handler left
   bit 31 clear; false when there was no event. */
bool ObjectBase::ConvertEventIntoGoal()
{
    ObjectBase *entity = this;
    msvc6::Vector<CEntityEvent> &events = reinterpret_cast<EventHolder *>(this)->events;
    bool done = false;
    while (events.Size() != 0) {
        CEntityEvent event;
        event.event = events.first->event;
        event.type = events.first->type;
        event.data0 = events.first->data0;
        event.data1 = events.first->data1;
        event.data2 = events.first->data2;

        /* vector::erase of the first element: the later ones move up by their fields (the vptr stays), the last is dropped */
        for (CEntityEvent *p = events.first + 1; p != events.last; ++p) {
            p[-1].event = p->event;
            p[-1].type = p->type;
            p[-1].data0 = p->data0;
            p[-1].data1 = p->data1;
            p[-1].data2 = p->data2;
        }
        ::new (&events.last[-1]) CEntityEvent;
        events.last -= 1;

        entity->RemoveFlag(ObjectFlags::EventPending);
        if (util::STraceEntry *entry = util::CTraceRing::Instance().Next()) {
            entry->format = "ConvertEventIntoGoal(): event %u, type %u, data %u, %u, %u"; /* "ConvertEventIntoGoal(): event %u, type %u, data %u, %u, %u" */
            entry->a = static_cast<unsigned>(event.event);
            entry->b = static_cast<unsigned>(event.type);
            entry->c = static_cast<unsigned>(event.data0);
            entry->d = static_cast<unsigned>(event.data1);
            entry->e = static_cast<unsigned>(event.data2);
        }
        entity->CallHandleEvent(&event);
        done = entity->HasNoFlag(ObjectFlags::EventPending);
    }
    return done;
}

}

uint8_t CC_THISCALL S4R_ObjectBase_ConvertEventIntoGoal(game::simulation::ObjectBase *self)
{
    return self->game::simulation::ObjectBase::ConvertEventIntoGoal() ? 1 : 0;
}

uint32_t CC_THISCALL S4R_ObjectBase_GiveOwnIdTo(game::simulation::ObjectBase *self, uint32_t objectIndex)
{
    uint32_t result = self->game::simulation::ObjectBase::GiveOwnIdTo(objectIndex);
    S4R_NO_TAIL_JUMP();
    return result;
}
