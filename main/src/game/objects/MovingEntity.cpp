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
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CCart.hpp"
#include "game/simulation/CMapObjectMgr.hpp"

using game::simulation::ObjectFlags;
using game::tasks::CEntityEvent;

namespace game::simulation {

#define MOVING_ENTITY_VTBL ((void *)0x005CC494)

/* 0x479C50 (thiscall, one argument): the base constructor first, then the fields of the moving entity */
MovingEntity *MovingEntity::Construct(int id)
{
    ObjectBase::Construct(id);
    frame = 0;
    byte25 = 0;
    gfxJob = 0;
    previousListId = 0;
    nextListId = 0;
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
    stream << ' ' << static_cast<uint16_t>(previousListId) << ' ';
    stream << ' ' << static_cast<uint16_t>(nextListId) << ' ';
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
    logicUpdateSlot = ((int (CC_THISCALL *)(void *, unsigned, unsigned))0x004767E0)(game::simulation::CMapObjectMgr::Current(), arg, (unsigned)id);
}

/* 0x470CA0 (see MovingEntity.hpp): the slot goes back to the object manager, and logicUpdateSlot becomes -1 */
void MovingEntity::ReleaseLogicUpdate()
{
    ((void (CC_THISCALL *)(void *, int, unsigned))0x00476940)(game::simulation::CMapObjectMgr::Current(), logicUpdateSlot, (unsigned)id);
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

namespace {

uint32_t CallThisThree46A520(void *self, uint32_t low, uint32_t high)
{
    return ((uint32_t(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))0x0046A520u)(self, low, high, 0u);
}

void CallVirtualSlotWithOne(void *object, uint32_t slotOffset, uint32_t argument)
{
    const uintptr_t fn = reinterpret_cast<uintptr_t>(reinterpret_cast<void *const *>(*reinterpret_cast<void *const *>(object))[slotOffset / 4u]);
    ((void(CC_THISCALL *)(void *, uint32_t))fn)(object, argument);
}

} /* namespace */

void CC_THISCALL S4R_MovingEntity_HandleEvent46E230(void *self, void *event)
{
    uint8_t *const entity = static_cast<uint8_t *>(self);
    if (event == nullptr) {
        S4R_NO_TAIL_JUMP();
        return;
    }
    const game::tasks::CEntityEvent *const ev = static_cast<const game::tasks::CEntityEvent *>(event);
    game::simulation::MovingEntity *const moving = static_cast<game::simulation::MovingEntity *>(self);
    const uint32_t type = static_cast<uint32_t>(ev->event);
    const uint32_t t = type - 0x07u;
    uint32_t caseIndex = 4; /* the default */
    if (t <= 0x12u) {
        caseIndex = *reinterpret_cast<const uint8_t *>(uintptr_t(0x0046E3E0u) + t);
    }
    switch (caseIndex) {
    case 0: {
        moving->RemoveFlag(ObjectFlags::Held);
        moving->AddFlag(ObjectFlags::Selectable);
        const uint32_t position = static_cast<uint32_t>(static_cast<int>(moving->pos));
        const uint32_t low = position & 0xFFFFu;
        const uint32_t high = static_cast<uint32_t>(static_cast<int32_t>(position) >> 16);
        const uint8_t result = static_cast<uint8_t>(CallThisThree46A520(entity, low, high));
        *reinterpret_cast<uint8_t *>(uintptr_t(0x00731EF4u)) |= result;
        reinterpret_cast<game::simulation::CCart *>(entity)->objectIdA8 = 0u;
        reinterpret_cast<game::simulation::CCart *>(entity)->packedA4 = 0u;
        break;
    }
    case 1: {
        if (static_cast<uint32_t>(ev->type) == 0x0Du &&
            static_cast<int32_t>(reinterpret_cast<const game::simulation::CCart *>(entity)->objectIdA8) <= 0) {
            const uint32_t argument = static_cast<uint32_t>(ev->data2);
            const uint32_t low = argument & 0xFFFFu;
            const uint32_t high = static_cast<uint32_t>(static_cast<int32_t>(argument) >> 16);
            const uint32_t object = ((uint32_t(CC_CDECL *)(uint32_t, uint32_t))0x0046C610u)(low, high);
            if (object != 0) {
                ((void(CC_THISCALL *)(void *, uint32_t))0x00466840u)(reinterpret_cast<void *>(uintptr_t(object)),
                                                                   moving->id);
                break;
            }
        }
        /* not returned above: the base handler runs (the A8 > 0 branch of the original is unreachable here) */
        ((void(CC_THISCALL *)(void *, void *))0x0046A8F0u)(entity, const_cast<game::tasks::CEntityEvent *>(ev));
        break;
    }
    case 2: {
        CallVirtualSlotWithOne(entity, 0xE0u, static_cast<uint32_t>(ev->data0));
        break;
    }
    case 3: {
        const uint32_t idValue = static_cast<uint32_t>(ev->data0);
        const uint32_t low = static_cast<uint32_t>(ev->data1);
        const uint32_t high = static_cast<uint32_t>(ev->data2);
        const uint32_t kind = static_cast<uint32_t>(moving->kind);
        const uint8_t accepted = static_cast<uint8_t>(
            ((uint32_t(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))0x0046C1F0u)(
                reinterpret_cast<void *>(uintptr_t(0x00731EF8u)), low, high, kind));
        if (accepted != 0) {
            const uint32_t position = (high << 16) + low;
            CallVirtualSlotWithOne(entity, 0xC4u, position);
            moving->pos = static_cast<int>(position);
            reinterpret_cast<game::simulation::CCart *>(entity)->packedA4 = 0u;
            moving->RemoveFlag(ObjectFlags::Held);
            moving->AddFlag(ObjectFlags::Visible | ObjectFlags::Selectable);
            break;
        }
        game::simulation::ObjectBase *const object = game::simulation::CObjectList::Instance()[idValue];
        game::simulation::ObjectBase *target = nullptr;
        if (object != nullptr) {
            if (object->kind == game::simulation::ObjectKind::VehicleAlt || object->kind == game::simulation::ObjectKind::Vehicle) {
                target = object;
            }
        }
        reinterpret_cast<game::simulation::CCart *>(entity)->packedA4 = 0u;
        ((void(CC_THISCALL *)(void *, uint32_t))0x00466E30u)(target,
                                                           moving->id);
        break;
    }
    default:
        ((void(CC_THISCALL *)(void *, void *))0x0046A8F0u)(entity, const_cast<game::tasks::CEntityEvent *>(ev));
        break;
    }
    S4R_NO_TAIL_JUMP();
}
