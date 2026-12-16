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

namespace game::simulation {

/* the base record of the object, 0x470B10 (thiscall, one argument: the stream; not rebuilt) */
#define MOVING_ENTITY_BASE_WRITE_ADDR 0x00470B10u

/* 0x479EC0 (thiscall, one argument: the stream; ret 4): the base record, then ' ' 1 ' ', then ' ' value ' ' for the heading (the
   signed byte +0x44), the byte +0x45, the action (byte +0x46), the dword +0x4C, and whether the walker +0x54 is set. When it is set,
   the walker writes itself through its virtual slot 0 (CWalking::Dump, the vtable's first entry). */
void MovingEntity::Write(msvc6::OStream &stream)
{
    ((void (CC_THISCALL *)(void *, msvc6::OStream *))(uintptr_t)MOVING_ENTITY_BASE_WRITE_ADDR)(this, &stream);
    stream << ' ' << 1u << ' ';
    stream << ' ' << static_cast<int>(static_cast<int8_t>(heading)) << ' ';
    stream << ' ' << static_cast<int>(stepRemaining) << ' ';
    stream << ' ' << static_cast<int>(static_cast<uint8_t>(action)) << ' ';
    stream << ' ' << dword4C << ' ';
    stream << ' ' << (walker != nullptr) << ' ';
    if (walker != nullptr) {
        void **vtbl = *reinterpret_cast<void ***>(walker);
        ((void (CC_THISCALL *)(void *, msvc6::OStream *))vtbl[0])(walker, &stream);
    }
}

}

/* the hook entry (thiscall, one argument; ret 4) */
void CC_THISCALL S4R_MovingEntity_Write(game::simulation::MovingEntity *self, msvc6::OStream *stream) { self->Write(*stream); S4R_NO_TAIL_JUMP(); }
