/**
 * @file CWheeler.cpp
 * @brief CWheeler::StepAndDraw (0x46E5E0, virtual slot 5 of CWheeler 0x5CB800), rebuilt.
 * @details
 *   `src/game/objects/CWheeler.cpp` (with `CWheeler.hpp`). The body is the same as CCart::StepAndDraw (0x460C30): the
 *   flags 0x794C02 / 0x794BCC run 0x470E50, 0x46A020 runs, the speed byte +0x65 selects the virtual slot 46, and the
 *   sprite and the tail globals are set as in the cart. The one difference is the job: CWheeler uses the word +0x26 as it is,
 *   with no HasWork bump.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/objects/DrawRecord.hpp"
#include "msvc6_stream.h"
#include "game/objects/CWheeler.hpp"
#include "game/objects/CVehicle.hpp"
#include "game/objects/CCart.hpp"
#include "game/movement/CWalking.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "resources/CGfxManager.hpp"
#include "game/CPlayerManager.hpp"

using game::simulation::ObjectFlags;

/* 0x46E030 (virtual slot 1): the save side. The base writer 0x469610 (CVehicle::Write, a CVehicle function kept at its original
   address) runs first; then the fields as in the original: ' ' 1u ' ', then ' ' value ' ' for each int at +0xA4, +0xA8, +0xAC. */
void game::simulation::CWheeler::Write(msvc6::OStream &stream)
{
    S4R_CVehicle_Write(this, &stream); /* 0x469610: CVehicle::Write */
    stream << ' ' << 1u << ' '
           << ' ' << fieldA4 << ' '
           << ' ' << fieldA8 << ' '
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
        CallDrawSprite();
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

void CC_THISCALL S4R_CWheeler_Write(game::simulation::CWheeler *self, msvc6::OStream *stream)
{
    self->Write(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x46DEA0 (thiscall, seven stack arguments; ret 0x1C; returns this): see CWheeler.hpp. The EH frame of the original (fs:[0]) only
   restores the handler chain on return here; it is not reproduced. */
game::simulation::CWheeler *game::simulation::CWheeler::ConstructCreated(int32_t x, uint32_t y, uint32_t player, uint32_t id,
                                                                         uint32_t type, uint32_t heading, uint32_t finished)
{
    const int32_t baseX = (x == -1) ? 3 : x;
    const uint32_t baseY = (x == -1) ? 1u : y;
    CVehicle::ConstructCreated(baseX, static_cast<int32_t>(baseY), player, id, type, static_cast<int32_t>(heading), finished);
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005CB800));
    fieldA4 = 0;
    fieldA8 = 0;
    fieldAC = 0;
    if (x >= 0) {
        const uint32_t pos = static_cast<uint32_t>(static_cast<int>(this->pos));
        S4R_CCart_MarkCellAndNeighbours(reinterpret_cast<game::simulation::CCart *>(this), pos);
        S4R_CWalking_Reregister(reinterpret_cast<game::movement::CWalking *>(this));
    } else {
        RemoveFlag(ObjectFlags::Visible);
        AddFlag(ObjectFlags::Held);
    }
    return this;
}

game::simulation::CWheeler *CC_THISCALL S4R_CWheeler_ConstructCreated(game::simulation::CWheeler *self, int32_t x, uint32_t y,
                                                                      uint32_t player, uint32_t id, uint32_t type, uint32_t heading,
                                                                      uint32_t finished)
{
    game::simulation::CWheeler *const result = self->ConstructCreated(x, y, player, id, type, heading, finished);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x46DF80 (the load side): the base loader 0x469300 runs on this, then the vtable is set to 0x5CB800. The version must be 1;
   otherwise the entity-version error throws. Then the three ints at +0xA4, +0xA8 and +0xAC. */
game::simulation::CWheeler *game::simulation::CWheeler::ConstructForLoad(msvc6::IStream &stream)
{
    CVehicle::LoadBase(stream);
    *(void **)this = (void *)(uintptr_t)EXE_ADDRESS(0x005CB800u);

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();

    stream >> (&fieldA4);
    stream >> (&fieldA8);
    stream >> (&fieldAC);
    return this;
}

game::simulation::CWheeler *CC_THISCALL S4R_CWheeler_ConstructForLoad(game::simulation::CWheeler *self, msvc6::IStream *stream)
{
    game::simulation::CWheeler *r = self->ConstructForLoad(*stream);
    S4R_NO_TAIL_JUMP();
    return r;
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
