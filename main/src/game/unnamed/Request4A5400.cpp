/* game/unnamed/Request4A5400.cpp - 0x4A5400 (thiscall, no arguments; ret 0): see Request4A5400.hpp.
   Listing summary (original order kept):
     target = table[targetId]; null, kind != settler, or serial != record serial: return
     cell = mapWidth * signed y + unsigned x of the target's position; match = (flags & (Held|Visible)) == Visible
            and cellWords[cell] == targetId
     flying = flyingEntityId != 0 ? FlyingEntityOfId(flyingEntityId) : null
            (null or flag OutOfAction on the flying entity: return)
     not match: return
     clear Visible on the target; ReleaseId(targetId) (0x455550: the object manager 0xA32A2C kills the id)
     settler = CSettlers::AddSettler(x, y, player of table[playerSourceId], 0x37, 2)
     flying null: return; table[settler] null or kind != settler: return
     flying slot 28 (one argument: the settler's id)
     event: vtable 0x5C2524 (CEntityEvent), event 0x1C, type 0, data0 = flyingEntityId, data1 = data2 = 0
     table[settler] slot 20 (PostEvent) with the event
   Bug of the original kept: playerSourceId is not null-checked (the original reads its owner byte with no test). */
#include "msvc6.h"
#include "UnwindGuard.hpp"
#include "game/unnamed/Request4A5400.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/simulation/ObjectIds.hpp"
#include "game/map/Landscape.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/objects/SettlerKind.hpp"

namespace game::unnamed {

namespace {

/* the event number of the CEntityEvent posted to the new settler (the game's trace names it) */
constexpr int32_t kSettlerReplacementEventNumber = 0x1C;
/* the settler kind added for the replacement (SettlerKind::Slaved_settler, 0x37) and the flag argument of AddSettler (2) */
constexpr unsigned kReplacementSettlerKind = 0x37;
constexpr int32_t kReplacementFlag = 2;
/* the vtable slot of the flying entity that takes the new settler's id (one argument; the slot's name is not known) */
constexpr unsigned kFlyingEntityReceiveSlot = 28;

} /* namespace */

/* 0x4A5400 (thiscall, no arguments; ret 0): see the file header */
void Request4A5400::Run()
{
    game::simulation::ObjectBase *const target = game::simulation::CObjectList::Instance()[targetId];
    if (target == nullptr || target->kind != game::simulation::ObjectKind::Settler)
        return;
    if (target->serial != serial)
        return;

    /* the position: x in the low word (unsigned), y in the high word (signed) */
    const uint32_t positionX = target->pos.x;
    const int32_t positionY = static_cast<int16_t>(target->pos.y);

    bool cellNamesTarget = false;
    if ((target->flags & (game::simulation::ObjectFlags::Held | game::simulation::ObjectFlags::Visible)) ==
        game::simulation::ObjectFlags::Visible) {
        const int32_t cellIndex = game::map::Landscape::Get().SizeGlobal() * positionY + static_cast<int32_t>(positionX);
        cellNamesTarget = game::map::Landscape::Get().CellWords()[cellIndex] == targetId;
    }

    game::simulation::ObjectBase *flyingEntity = nullptr;
    if (flyingEntityId != 0) {
        flyingEntity = game::simulation::FlyingEntityOfId(static_cast<int>(flyingEntityId));
        if (flyingEntity == nullptr || flyingEntity->HasFlag(game::simulation::ObjectFlags::OutOfAction))
            return;
    }
    if (!cellNamesTarget)
        return;

    target->RemoveFlag(game::simulation::ObjectFlags::Visible);
    game::simulation::CMapObjectMgr::ReleaseId(static_cast<int>(targetId));

    /* bug of the original kept: the owner of playerSourceId is read without a null test */
    const game::simulation::ObjectBase *const playerSource = game::simulation::CObjectList::Instance()[playerSourceId];
    const unsigned player = playerSource->Player();
    const uint32_t settlerId = game::simulation::CSettlers::Instance().AddSettler(
        static_cast<unsigned>(positionX), static_cast<unsigned>(positionY), player, kReplacementSettlerKind,
        kReplacementFlag);

    if (flyingEntity == nullptr)
        return;
    game::simulation::ObjectBase *const settler = game::simulation::CObjectList::Instance()[settlerId];
    if (settler == nullptr || settler->kind != game::simulation::ObjectKind::Settler)
        return;

    reinterpret_cast<void (CC_THISCALL *)(void *, uint32_t)>(VFUNC(flyingEntity, kFlyingEntityReceiveSlot))(flyingEntity,
                                                                                                          settlerId);

    /* the event is built after the flying entity's call and posted through the settler's slot 20 (PostEvent). Its unwind
       action (0x5B6310) only stores the vtable again (CEntityEvent::SetVtableOnly), which the guard repeats. */
    game::tasks::CEntityEvent event;
    event.SetVtableOnly();
    event.event = kSettlerReplacementEventNumber;
    event.type = 0;
    event.data0 = static_cast<int32_t>(flyingEntityId);
    event.data1 = 0;
    event.data2 = 0;
    msvc6::UnwindGuard restoreVtable([&event] { event.SetVtableOnly(); });
    settler->CallPostEvent(&event);
    restoreVtable.Dismiss();
}

} /* namespace game::unnamed */

/* 0x4A5400 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_Request4A5400_Run(game::unnamed::Request4A5400 *self)
{
    self->Run();
    S4R_NO_TAIL_JUMP();
}
