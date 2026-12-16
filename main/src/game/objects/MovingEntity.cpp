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

/* 0x470B10 (thiscall, one argument: the stream; ret 4): the base part of the moving record. The object's Save
   (ObjectBase::Save, 0x472720) first, then ' ' 1 ' ', then ' ' value ' ' for the byte +0x24 (frame), the byte +0x25, the
   words +0x26 (gfxJob), +0x28 and +0x2A (uint16), the dword +0x2C (unsigned), the int +0x30 (the update slot). Then the count of
   the events (the count of 0x18-byte records, zero without a begin), and each event through its virtual slot 1, from the
   first to the last. */
void MovingEntity::WriteBase(msvc6::OStream &stream)
{
    ObjectBase::Save(stream);
    stream << ' ' << 1u << ' ';
    stream << ' ' << static_cast<int>(frame) << ' ';
    stream << ' ' << static_cast<int>(byte25) << ' ';
    stream << ' ' << static_cast<uint16_t>(gfxJob) << ' ';
    stream << ' ' << static_cast<uint16_t>(previousSectorListId) << ' ';
    stream << ' ' << static_cast<uint16_t>(nextSectorListId) << ' ';
    stream << ' ' << dword2C << ' ';
    stream << ' ' << logicUpdateSlot << ' ';
    stream << ' ' << events.Size() << ' ';
    for (CEntityEvent *p = events.first; p != events.last; ++p) {
        void **vtbl = *reinterpret_cast<void ***>(p);
        ((void (CC_THISCALL *)(void *, msvc6::OStream *))vtbl[1])(p, &stream);
    }
}

/* 0x479EC0 (thiscall, one argument: the stream; ret 4): the base record, then ' ' 1 ' ', then ' ' value ' ' for the heading (the
   signed byte +0x44), the byte +0x45, the action (byte +0x46), the dword +0x4C, and whether the walker +0x54 is set. When it is set,
   the walker writes itself through its virtual slot 0 (CWalking::Dump, the vtable's first entry). */
void MovingEntity::Write(msvc6::OStream &stream)
{
    WriteBase(stream);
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

/* 0x470C70 (see MovingEntity.hpp): the object manager's answer for the argument and the id goes to logicUpdateSlot */
void MovingEntity::RegisterLogicUpdate(unsigned arg)
{
    logicUpdateSlot = ((int (CC_THISCALL *)(void *, unsigned, unsigned))0x004767E0)(GAME_VAR(void *, 0x00A32A2C), arg, (unsigned)id);
}

/* 0x470CA0 (see MovingEntity.hpp): the slot goes back to the object manager, and logicUpdateSlot becomes -1 */
void MovingEntity::ReleaseLogicUpdate()
{
    ((void (CC_THISCALL *)(void *, int, unsigned))0x00476940)(GAME_VAR(void *, 0x00A32A2C), logicUpdateSlot, (unsigned)id);
    logicUpdateSlot = -1;
}

}

/* the hook entry (thiscall, one argument; ret 4) */
void CC_THISCALL S4R_MovingEntity_Write(game::simulation::MovingEntity *self, msvc6::OStream *stream) { self->Write(*stream); S4R_NO_TAIL_JUMP(); }

/* the hook entries of RegisterLogicUpdate (0x470C70, one argument; ret 4) and ReleaseLogicUpdate (0x470CA0; ret 0) */
void CC_THISCALL S4R_MovingEntity_RegisterLogicUpdate(game::simulation::MovingEntity *self, unsigned arg)
{
    self->RegisterLogicUpdate(arg);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_MovingEntity_ReleaseLogicUpdate(game::simulation::MovingEntity *self)
{
    self->ReleaseLogicUpdate();
    S4R_NO_TAIL_JUMP();
}

/* the hook entry of MovingEntity::WriteBase (0x470B10, thiscall, one argument; ret 4) */
void CC_THISCALL S4R_MovingEntity_WriteBase(game::simulation::MovingEntity *self, msvc6::OStream *stream) { self->WriteBase(*stream); S4R_NO_TAIL_JUMP(); }
