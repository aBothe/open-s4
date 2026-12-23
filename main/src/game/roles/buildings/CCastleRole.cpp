/* CCastleRole.cpp - CCastleRole (CCastleRole.hpp): 0x425870 (ScalarDeleting), 0x425890 (ReleaseBuffers), 0x425860 (TypeId),
   0x425850 (Kind), 0x42D9C0 (SetEntry), 0x42DA00 (Slot6), 0x42DA80 (Slot27), 0x42D9B0 (Dump, which calls the military dump 0x431F90).
   Also here: slot 5 0x42DA30 (StepAndDraw: the building image, then CMilitaryBuildingRole::StepAndDraw).
   Not rebuilt yet (original code): the factory 0x424FB9 (the allocation and the constructor's stores).
   Original functions still called: 0x432270 (the military slot 6, by Slot6), 0x433120 (the military slot 27, by Slot27),
   0x432CA0 is CMilitaryBuildingRole::StepAndDraw. */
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

/* game globals and original functions */
#define CASTLE_TYPE_ID       GAME_VAR(int, 0x00628A1C)              /* the role's type id (slot 0) */
#define CASTLE_KIND          0xF                                     /* the castle's kind number (slot 28) */
#define CASTLE_MILITARY_SLOT6  0x00432270                            /* CMilitaryBuildingRole slot 6 (thiscall, one argument; ret 4) */
#define CASTLE_MILITARY_SLOT27 0x00433120                            /* CMilitaryBuildingRole slot 27 (thiscall, one argument; ret 4) */
#define CASTLE_PERCENT_FULL  100                                     /* the value Slot6 writes to the four percent bytes */

/* the building type table: 0x350-byte entries; the index is 83 * (the low nibble of +0x20) + the word at +0x0C */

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
    return CASTLE_TYPE_ID;
}

/* 0x425850 (thiscall, no arguments; ret 0) */
int CCastleRole::Kind()
{
    return CASTLE_KIND;
}

/* 0x42D9C0 (thiscall, one argument: the object; ret 4) */
void CCastleRole::SetEntry(game::simulation::ObjectBase *obj)
{
    typeEntry = BuildingTypeEntryOf(obj);
}

constexpr uint32_t CASTLE_JOBS = 0x0072C290;    /* the job block of the castle's image (a global, not the role's jobs) */
constexpr uint32_t CASTLE_JOB  = 0xAD;

/* 0x42DA30 (thiscall, two arguments: the object and the out block; ret 8; slot 5). See the header. The job pairs are the global at
   0x72C290 (holding 0xAD), not the role's jobs. */
void game::roles::buildings::CCastleRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    GAME_VAR(uint32_t, CASTLE_JOBS) = CASTLE_JOB;
    GetBuildingImage(resources::CGfxManager::Current(), &record, building.Race(), building.type, 1,
                     reinterpret_cast<void *>(CASTLE_JOBS));
    const uint32_t kept = record.word20;
    reinterpret_cast<CMilitaryBuildingRole *>(this)->StepAndDraw(building, record); /* 0x432CA0 */
    record.word00 = kept;
}

/* 0x42DA00 (thiscall, one argument: the object; ret 4) */
void CCastleRole::Slot6(game::simulation::ObjectBase *obj)
{
    /* the military role's slot 6 runs first (the original calls it with this in ECX) */
    ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))CASTLE_MILITARY_SLOT6)(this, obj);
    percent1B9 = CASTLE_PERCENT_FULL;
    percent1BB = CASTLE_PERCENT_FULL;
    percent1BD = CASTLE_PERCENT_FULL;
    percent1BF = CASTLE_PERCENT_FULL;
}

/* 0x42DA80 (thiscall, one argument: n; ret 4; returns the military role's slot 27) */
int CCastleRole::Slot27(int n)
{
    int result = ((int (CC_THISCALL *)(void *, int))CASTLE_MILITARY_SLOT27)(this, n);
    S4R_NO_TAIL_JUMP();   /* no tail jump: the thunk must end in its own ret 4 */
    return result;
}

}
}
}

/* 0x42D9B0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The castle has no dump of its own: the original
   tail-jumps to the military dump (0x431F90), so this calls it with the same arguments. */
void game::roles::buildings::CCastleRole::Dump(msvc6::OStream &stream)
{
    reinterpret_cast<game::roles::buildings::CMilitaryBuildingRole *>(this)->Dump(stream); /* 0x431F90 */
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

CC_THISCALL int S4R_CCastleRole_Kind(game::roles::buildings::CCastleRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CCastleRole_SetEntry(game::roles::buildings::CCastleRole *self, game::simulation::ObjectBase *obj)
{
    self->SetEntry(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCastleRole_StepAndDraw(game::roles::buildings::CCastleRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCastleRole_Slot6(game::roles::buildings::CCastleRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CCastleRole_Slot27(game::roles::buildings::CCastleRole *self, int n)
{
    auto result = self->Slot27(n);
    S4R_NO_TAIL_JUMP();
    return result;
}
