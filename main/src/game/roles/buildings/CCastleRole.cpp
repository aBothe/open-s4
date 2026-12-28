/* Not rebuilt: the factory 0x424FB9. Originals still called: the military slot 6 (0x432270), slot 27 (0x433120) and
   stream constructor (0x431D70). */
#include "s4.h"
#include "game/objects/CBuilding.hpp"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CCastleRole.hpp"
#include "game/roles/buildings/CMilitaryBuildingRole.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "resources/CGfxManager.hpp"

#define CASTLE_KIND          0xF
#define CASTLE_PERCENT_FULL  100

namespace game {
namespace roles {
namespace buildings {

namespace {

}

/* 0x425870 (thiscall, one argument: the flags; ret 4) */
CCastleRole *CCastleRole::ScalarDeleting(unsigned flags)
{
    ReleaseBuffers();
    if (flags & 1)
        CALL_OPERATOR_DELETE(this);
    return this;
}

/* 0x425890 (thiscall, no arguments; ret 0) */
void CCastleRole::ReleaseBuffers()
{
    CALL_OPERATOR_DELETE(idsBegin);
    idsBegin = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
    CALL_OPERATOR_DELETE(buffer19C);
    buffer19C = nullptr;
    field1A0 = 0;
    field1A4 = 0;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x425860 (thiscall, no arguments; ret 0) */
int CCastleRole::TypeId()
{
    return CCastleRole::GlobalTypeId();
}

/* 0x425850 (thiscall, no arguments; ret 0) */
int CCastleRole::Kind()
{
    return CASTLE_KIND;
}

/* 0x42D9C0 (thiscall, one argument: the object; ret 4) */
void CCastleRole::SetEntry(game::simulation::ObjectBase *object)
{
    typeEntry = BuildingTypeEntryOf(object);
}

const uint32_t CASTLE_JOBS = EXE_ADDRESS(0x0072C290);
constexpr uint32_t CASTLE_JOB  = 0xAD;

/* 0x42DA30 (thiscall, two arguments: the object and the out block; ret 8; slot 5) */
void game::roles::buildings::CCastleRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    ImageJobBlock() = CASTLE_JOB;
    GetBuildingImage(resources::CGfxManager::Current(), &record, building.Race(), building.type, 1,
                     reinterpret_cast<void *>(CASTLE_JOBS));
    const uint32_t savedWord20 = record.word20;
    reinterpret_cast<CMilitaryBuildingRole *>(this)->StepAndDraw(building, record);
    record.word20Backup = savedWord20;
}

/* 0x42DA00 (thiscall, one argument: the object; ret 4) */
void CCastleRole::Slot6(game::simulation::ObjectBase *object)
{
    S4R_CMilitaryBuildingRole_Slot6(reinterpret_cast<game::roles::buildings::CMilitaryBuildingRole *>(this), object);
    percent1B9 = CASTLE_PERCENT_FULL;
    percent1BB = CASTLE_PERCENT_FULL;
    percent1BD = CASTLE_PERCENT_FULL;
    percent1BF = CASTLE_PERCENT_FULL;
}

/* 0x434620 (thiscall, one stack argument: the kind byte; ret 4; returns eax: the index of the first id slot with id 0
   whose record kind equals the kind, else -1). The records are 12 bytes, the first kind byte at +0xE9 of typeEntry; the
   names are a guess from this search. The original does not check the record index against the record count. */
int32_t CCastleRole::FindEmptyIdSlot(uint32_t kind)
{
    constexpr uintptr_t kFirstRecordKindOffset = 0xE9;
    constexpr uintptr_t kRecordStride = 0xC;

    int32_t slotCount = 0;
    if (idsBegin != nullptr)
        slotCount = static_cast<int32_t>(idsEnd - idsBegin);
    const uint8_t *record = static_cast<const uint8_t *>(typeEntry) + kFirstRecordKindOffset;
    for (int32_t slot = 0; slot < slotCount; ++slot, record += kRecordStride)
    {
        if (*record == static_cast<uint8_t>(kind) && idsBegin[slot] == 0)
            return slot;
    }
    return -1;
}

/* 0x42DA80 (thiscall, one argument: size; ret 4; returns the military role's slot 27) */
int CCastleRole::Slot27(int size)
{
    int result = S4R_CMilitaryBuildingRole_Slot27(reinterpret_cast<game::roles::buildings::CMilitaryBuildingRole *>(this), size);
    S4R_NO_TAIL_JUMP();   /* no tail jump: the thunk must end in its own ret 4 */
    return result;
}

}
}
}

/* 0x431D70 (thiscall, one argument: the stream; ret 4) */
using MilitaryStreamConstructor = void(CC_THISCALL *)(void *, void *);
const uint32_t MILITARY_STREAM_CONSTRUCTOR = EXE_ADDRESS(0x00431D70);
#define CASTLE_VTABLE ((void *)EXE_ADDRESS(0x005C4A94))

/* 0x42D990 (thiscall, one argument: the stream; ret 4; returns the object) */
game::roles::buildings::CCastleRole *game::roles::buildings::CCastleRole::ConstructFromStream(msvc6::IStream &stream)
{
    reinterpret_cast<MilitaryStreamConstructor>(MILITARY_STREAM_CONSTRUCTOR)(this, &stream);
    vtable = CASTLE_VTABLE;
    return this;
}

/* 0x42D9B0 (thiscall, one argument: the stream; ret 4): the original tail-jumps to the military dump */
void game::roles::buildings::CCastleRole::Dump(msvc6::OStream &stream)
{
    reinterpret_cast<game::roles::buildings::CMilitaryBuildingRole *>(this)->Dump(stream);
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL void S4R_CCastleRole_Dump(game::roles::buildings::CCastleRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::buildings::CCastleRole *S4R_CCastleRole_ScalarDeleting(game::roles::buildings::CCastleRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CCastleRole_ReleaseBuffers(game::roles::buildings::CCastleRole *self)
{
    self->ReleaseBuffers();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CCastleRole_TypeId(game::roles::buildings::CCastleRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_CCastleRole_FindEmptyIdSlot(game::roles::buildings::CCastleRole *self, uint32_t kind)
{
    auto result = self->FindEmptyIdSlot(kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CCastleRole_Kind(game::roles::buildings::CCastleRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CCastleRole_SetEntry(game::roles::buildings::CCastleRole *self, game::simulation::ObjectBase *object)
{
    self->SetEntry(object);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCastleRole_StepAndDraw(game::roles::buildings::CCastleRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCastleRole_Slot6(game::roles::buildings::CCastleRole *self, game::simulation::ObjectBase *object)
{
    self->Slot6(object);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CCastleRole_Slot27(game::roles::buildings::CCastleRole *self, int size)
{
    auto result = self->Slot27(size);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CCastleRole *S4R_CCastleRole_ConstructFromStream(game::roles::buildings::CCastleRole *self, void *stream)
{
    auto result = self->ConstructFromStream(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return result;
}
