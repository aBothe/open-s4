/**
 * @file CWheeler.cpp
 * @brief CWheeler::StepAndDraw (0x46E5E0, virtual slot 5 of CWheeler 0x5CB800), rebuilt.
 * @details
 *   `src/game/objects/CWheeler.cpp` (with `CWheeler.hpp`). The body is the same as CCart::StepAndDraw (0x460C30): the
 *   flags 0x794C02 / 0x794BCC run 0x470E50, 0x46A020 runs, the speed byte +0x65 selects the virtual slot 46, and the
 *   sprite and the tail globals are set as in the cart. The one difference is the job: CWheeler uses the word +0x26 as it is,
 *   with no HasWork bump.
 */
#include "msvc6.h"
#include "game/objects/DrawRecord.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/objects/CWheeler.hpp"
#include "game/objects/CVehicle.hpp"
#include "game/objects/CCart.hpp"
#include "game/movement/CWalking.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/simulation/OwnerNotify.hpp"
#include "UnwindGuard.hpp"
#include "resources/CGfxManager.hpp"
#include "game/CPlayerManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectKind.hpp"

using game::simulation::ObjectFlags;

/* 0x46E030 (virtual slot 1): the save side. The base writer 0x469610 (CVehicle::Write, a CVehicle function kept at its original
   address) runs first; then the fields as in the original: ' ' 1u ' ', then ' ' value ' ' for each int at +0xA4, +0xA8, +0xAC. */
void game::simulation::CWheeler::Write(io::stream::TextWriter &stream)
{
    S4R_CVehicle_Write(this, &stream); /* 0x469610: CVehicle::Write */
    stream << ' ' << 1u << ' '
           << ' ' << static_cast<int32_t>(packedA4) << ' '
           << ' ' << static_cast<int32_t>(objectIdA8) << ' '
           << ' ' << fieldAC << ' ';
}

game::simulation::DrawRecord *game::simulation::CWheeler::StepAndDraw()
{
    BeginDraw();

    DrawRecord &record = DrawRecord::Instance();
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    uintptr_t *out = reinterpret_cast<uintptr_t *>(&record);
    const game::RaceKind race = Race();

    if (turnDistance != 0) {
        VirtualDrawSprite();
    } else {
        const uint32_t job = gfxJob;
        S4R_GfxGetImage30(gfx, out, static_cast<unsigned>(race), job, static_cast<int8_t>(heading), frame, 0u, 0);
    }

    StoreMoverRecord(record, 4);
    if (HasFlag(ObjectFlags::UnderConstruction)) {
        StoreProgress(record);
    }
    MarkSelection(record, game::simulation::SelectionMark::LandVehicle, game::simulation::SelectionMark::LandVehicleAuxiliary);
    return &record;
}

/* 0x46DF60 (virtual slot 2): the scalar deleting destructor. The base destructor (0x45FA80, a bare jump to CVehicle::DestroyBase
   0x469250) runs on this as DestroyBase, then bit 1 of flags frees the object. */
game::simulation::CWheeler *game::simulation::CWheeler::DeletingDestructor(unsigned flags)
{
    DestroyBase();
    if (flags & 1u)
        msvc6::OperatorDelete(this);
    return this;
}

CC_THISCALL game::simulation::DrawRecord *S4R_CWheeler_StepAndDraw(game::simulation::CWheeler *self)
{
    game::simulation::DrawRecord *record = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return record;
}

game::simulation::CWheeler *CC_THISCALL S4R_CWheeler_DeletingDestructor(game::simulation::CWheeler *self, unsigned flags)
{
    game::simulation::CWheeler *r = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CWheeler_Write(game::simulation::CWheeler *self, io::stream::TextWriter *stream)
{
    self->Write(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x46DEA0 (thiscall, seven stack arguments; ret 0x1C; returns this): see CWheeler.hpp. The EH frame of the original (fs:[0]) only
   restores the handler chain on return here; it is not reproduced. */
game::simulation::CWheeler::CWheeler(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading,
                                     uint32_t finished)
    : CVehicle((x == -1) ? 3 : x, static_cast<int32_t>((x == -1) ? 1u : y), player, id, type, static_cast<int32_t>(heading),
               finished)
{
    InitialiseWheelerCreated(x);
}

void game::simulation::CWheeler::InitialiseWheelerCreated(int32_t x)
{
    packedA4 = 0;
    objectIdA8 = 0;
    fieldAC = 0;
    if (x >= 0) {
        const uint32_t pos = static_cast<uint32_t>(static_cast<int>(this->pos));
        S4R_CCart_MarkCellAndNeighbours(reinterpret_cast<game::simulation::CCart *>(this), pos);
        S4R_CWalking_Reregister(reinterpret_cast<game::movement::CWalking *>(this));
    } else {
        RemoveFlag(ObjectFlags::Visible);
        AddFlag(ObjectFlags::Held);
    }
}

game::simulation::CWheeler *CC_THISCALL S4R_CWheeler_ConstructCreated(game::simulation::CWheeler *self, int32_t x, uint32_t y,
                                                                      uint32_t player, uint32_t id, uint32_t type, uint32_t heading,
                                                                      uint32_t finished)
{
    /* a base constructor: the derived constructors are C++ now, so only the hook reaches this; it keeps the binary's vtable */
    self->MovingEntity::Construct(static_cast<int>(id));
    self->InitialiseCreated((x == -1) ? 3 : x, static_cast<int32_t>((x == -1) ? 1u : y), player, id, type,
                            static_cast<int32_t>(heading), finished);
    self->InitialiseWheelerCreated(x);
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x46DF80 (the load side): the base loader 0x469300 runs on this, then the vtable is set to 0x5CB800. The version must be 1;
   otherwise the entity-version error throws. Then the three ints at +0xA4, +0xA8 and +0xAC. */
game::simulation::CWheeler::CWheeler(io::stream::TextReader &stream) : CVehicle(stream)
{
    InitialiseWheelerLoaded(stream);
}

void game::simulation::CWheeler::InitialiseWheelerLoaded(io::stream::TextReader &stream)
{
    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();

    int32_t value = static_cast<int32_t>(packedA4);
    stream >> (&value);
    packedA4 = static_cast<uint32_t>(value);
    value = static_cast<int32_t>(objectIdA8);
    stream >> (&value);
    objectIdA8 = static_cast<uint32_t>(value);
    stream >> (&fieldAC);
}

game::simulation::CWheeler *CC_THISCALL S4R_CWheeler_ConstructForLoad(game::simulation::CWheeler *self, io::stream::TextReader *stream)
{
    /* a base constructor, reached only through the hook: see S4R_CWheeler_ConstructCreated */
    self->MovingEntity::Read(stream);
    msvc6::UnwindGuard onBaseThrow([self] { self->MovingEntity::Destruct(); });
    self->InitialiseLoaded(*stream);
    onBaseThrow.Dismiss();
    msvc6::UnwindGuard onVehicleThrow([self] { self->DestroyBase(); });
    self->InitialiseWheelerLoaded(*stream);
    onVehicleThrow.Dismiss();
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x4637E0 (thiscall, one argument; ret 4): virtual slot 37. The original body is only the return. */
void game::simulation::CWheeler::Slot37(uint32_t arg)
{
    (void)arg;
}

void CC_THISCALL S4R_CWheeler_Slot37(game::simulation::CWheeler *self, uint32_t arg)
{
    self->Slot37(arg);
    S4R_NO_TAIL_JUMP();
}

/* 0x4637F0 (thiscall, one argument; ret 4): virtual slot 55. The original body is only the return. */
void game::simulation::CWheeler::Slot55(uint32_t arg)
{
    (void)arg;
}

void CC_THISCALL S4R_CWheeler_Slot55(game::simulation::CWheeler *self, uint32_t arg)
{
    self->Slot55(arg);
    S4R_NO_TAIL_JUMP();
}

namespace game::simulation {

void CWheeler::WriteSaveRecord(io::stream::TextWriter &stream) { CWheeler::Write(stream); }
void CWheeler::EntitySlot4() { NotifyOwnerObject(this); }
DrawRecord *CWheeler::UpdateImage() { return CWheeler::StepAndDraw(); }
/* slots 17, 18, 27, 38, 49, 50, 54 and 56 were rebuilt as members of the cart; they use the fields of CWheeler and below */
void CWheeler::EntitySlot17(int first, int second) { reinterpret_cast<CCart *>(this)->SetValueA8(static_cast<uint32_t>(first), second); }
unsigned CWheeler::EntitySlot18(int value) { return static_cast<unsigned>(reinterpret_cast<CCart *>(this)->GetValueA8(static_cast<uint32_t>(value))); }
void CWheeler::ReactToEvent(game::tasks::CEntityEvent *event) { S4R_MovingEntity_HandleEvent46E230(this, event); }
void CWheeler::VirtualSlot37(uint32_t argument) { CWheeler::Slot37(argument); }
void CWheeler::VirtualSlot38() {} /* 0x45FA40: only the return */
void CWheeler::VirtualRegisterCell(uint32_t position) { reinterpret_cast<CCart *>(this)->MarkCellAndNeighbours(position); }
void CWheeler::VirtualUnregisterCell(uint32_t position) { reinterpret_cast<CCart *>(this)->ClearCellAndNeighbours(position); }
void CWheeler::VirtualMove(uint32_t argument) { reinterpret_cast<CCart *>(this)->ApplyDirection(argument); }
void CWheeler::VirtualSlot55(uint32_t argument) { CWheeler::Slot55(argument); }
void CWheeler::VirtualHandleObjectReached(uint32_t objectId) { reinterpret_cast<CCart *>(this)->HandleObjectReached(objectId); }

} /* namespace game::simulation */

/* not in the original */
uint16_t game::simulation::CWheeler::FootprintMarkAt(int32_t cell)
{
    const int32_t size = game::map::Landscape::Get().Size();
    for (int32_t k = 0; k < 6; ++k) {
        const int32_t centre = cell - game::movement::WalkTables::NearOffsets()[k];
        if (centre < 0 || centre >= size * size)
            continue;
        const uint16_t occupant = game::map::Landscape::Get().CellWords()[centre];
        if (occupant == 0)
            continue;
        const game::simulation::ObjectBase *const object = game::simulation::CObjectList::Instance()[occupant];
        if (object != nullptr && object->kind == game::simulation::ObjectKind::VehicleAlt
            && object->pos.Y() * size + object->pos.X() == centre)
            return static_cast<uint16_t>(k + 1);
    }
    return 0;
}
