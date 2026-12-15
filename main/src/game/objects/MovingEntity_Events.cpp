/**
 * @file MovingEntity_Events.cpp
 * @brief MovingEntity::ConvertEventIntoGoal (MovingEntity.hpp): the entity's pending events
 * @details
 *   `ConvertEventIntoGoal` (0x470CD0, thiscall, ret 0): takes the events off the front of the entity's event vector one by one and gives each to the virtual slot 27 (HandleEvent). The original's EH frame (handler 0x5B4598) guards only the event copy on its stack, which has a trivial destructor; it is not reproduced.
 */

/* game/objects/MovingEntity_Events.cpp - see MovingEntity.hpp. */
#include "msvc6.h"
#include "game/objects/MovingEntity.hpp"
#include "game/CEntityEvent.hpp"
#include "util/CTraceRing.hpp"

namespace game::simulation {

#define EVENT_VTBL             ((void *)0x005C2524)  /* CEntityEvent */
#define ENTITY_EVENT_PENDING   0x80000000u           /* ObjectBase::field14: set by an event's handler while the object keeps working on it */
#define ENTITY_SLOT_HANDLE_EVENT 27                  /* the virtual slot that takes an event (the entity's default is a no-op, 0x40D740) */

/* 0x470CD0: while an event is waiting, the first one is copied and taken off (the others move up), bit 31 of field14 is
   cleared, the trace line is written and the entity's slot 27 gets the copy. Returns true when the last event's handler left
   bit 31 clear; false when there was no event. */
bool MovingEntity::ConvertEventIntoGoal()
{
    bool done = false;
    while (events.Size() != 0) {
        CEntityEvent event;
        event.vtbl = EVENT_VTBL;
        event.event = events.first->event;
        event.type = events.first->type;
        event.data0 = events.first->data0;
        event.data1 = events.first->data1;
        event.data2 = events.first->data2;

        /* vector::erase of the first element: the later ones move up by their fields (the vtable stays), the last is dropped */
        for (CEntityEvent *p = events.first + 1; p != events.last; ++p) {
            p[-1].event = p->event;
            p[-1].type = p->type;
            p[-1].data0 = p->data0;
            p[-1].data1 = p->data1;
            p[-1].data2 = p->data2;
        }
        events.last[-1].vtbl = EVENT_VTBL;
        events.last -= 1;

        field14 &= ~ENTITY_EVENT_PENDING;
        if (util::STraceEntry *entry = util::CTraceRing::Instance().Next()) {
            entry->format = reinterpret_cast<const char *>(0x0062C6C0); /* "ConvertEventIntoGoal(): event %u, type %u, data %u, %u, %u" */
            entry->a = static_cast<unsigned>(event.event);
            entry->b = static_cast<unsigned>(event.type);
            entry->c = static_cast<unsigned>(event.data0);
            entry->d = static_cast<unsigned>(event.data1);
            entry->e = static_cast<unsigned>(event.data2);
        }
        reinterpret_cast<void (CC_THISCALL *)(MovingEntity *, CEntityEvent *)>(VFUNC(this, ENTITY_SLOT_HANDLE_EVENT))(this, &event);
        done = (static_cast<uint32_t>(field14) & ENTITY_EVENT_PENDING) == 0;
    }
    return done;
}

}

uint8_t CC_THISCALL S4R_MovingEntity_ConvertEventIntoGoal(game::simulation::MovingEntity *self)
{
    return self->ConvertEventIntoGoal() ? 1 : 0;
}
