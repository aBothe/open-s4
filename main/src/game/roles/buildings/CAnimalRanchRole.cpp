/* CAnimalRanchRole.cpp - CAnimalRanchRole (CAnimalRanchRole.hpp): 0x41CFE0 (TypeId), 0x41CFD0 (Kind), 0x41CFF0 (ScalarDeleting),
   0x41D010 (Destruct, the body of the scalar deleting destructor), 0x41D050 (Dump, slot 1), 0x41D0B0 (SetTableEntry, slot 7).
   Not rebuilt (original code): 0x41D140 (slot 3, the state machine),
   and the slots shared with CWorkUpBuildingRole (0x444500 slot 5, 0x41CF20 slot 10,
   0x4449D0 slot 11, 0x444730 slot 13, 0x4446A0 slot 14, 0x444340 slot 17, 0x444970 slot 18, 0x4441F0 slot 19, 0x444790 slot 22,
   0x41CF30 slot 23). The constructor is the factory 0x424C25 (original). */
#include "s4.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CAnimalRanchRole.hpp"
#include "game/roles/buildings/CWorkUpBuildingRole.hpp"
#include "resources/CGfxManager.hpp"
#include "game/map/Landscape.hpp"

/* game globals and original functions */
#define ANIMAL_TYPE_ID    GAME_VAR(int, 0x00627ADC)      /* the role's type id (slot 0) */
#define ANIMAL_KIND       3                              /* the kind number (slot 28), a guess */

namespace game {
namespace roles {
namespace buildings {

/* 0x41CFE0 (thiscall, no arguments; ret 0) */
int CAnimalRanchRole::TypeId()
{
    return ANIMAL_TYPE_ID;
}

/* 0x41CFD0 (thiscall, no arguments; ret 0) */
int CAnimalRanchRole::Kind()
{
    return ANIMAL_KIND;
}

/* 0x41D010 (thiscall, no arguments; ret 0): the destructor body */
void CAnimalRanchRole::Destruct()
{
    CALL_OPERATOR_DELETE(buffer);
    buffer = nullptr;
    field188 = 0;
    field18C = 0;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x41D0B0 (thiscall, one argument: the object; ret 4): virtual slot 7. The original pushes the object and calls
   CWorkUpBuildingRole::SetTableEntry (0x444030) with this still in ecx, so that member runs on this object's IBuildingRole part
   (+0x178, the same offset in both classes). Called here through the reinterpret cast of this. */
void CAnimalRanchRole::SetTableEntry(game::simulation::ObjectBase *object)
{
    reinterpret_cast<game::roles::buildings::CWorkUpBuildingRole *>(this)->SetTableEntry(object);
}

/* 0x41D0C0 (thiscall, one argument: the object; ret 4): virtual slot 6. The work-up slot 6 (0x444070) runs on this first; then
   flag190 = 1, soundSlots[0] = {active 1, mode 0}, the job 0x586090(GfxManager, kind = static_cast<unsigned>(Race()), id = word0C) gives the first
   job id, stored with flag190 + 1 added; the cells of the object (0x420290) get 7 in the table at 0x681E04 and 2 in 0x681CF0. */
void CAnimalRanchRole::Slot6(game::simulation::ObjectBase *object)
{
    ((void (CC_THISCALL *)(void *, void *))0x00444070)(this, object);
    flag190 = 1;
    soundSlots[0].active = 1;
    soundSlots[0].mode = 0;
    const game::RaceKind kind = object->Race();
    const int id = object->type;
    const int job = ((int (CC_THISCALL *)(void *, int, int))0x00586090)(resources::CGfxManager::Current(), static_cast<unsigned>(kind), id);
    jobs[0].job = (uint32_t)(job + flag190 + 1);
    const int cellA = ((int (CC_THISCALL *)(void *))0x00420290)(object);
    game::map::Landscape::Get().StepFlags()[cellA] |= 7;
    const int cellB = ((int (CC_THISCALL *)(void *))0x00420290)(object);
    game::map::Landscape::Get().CellFlags()[cellB] |= 2;
}

/* 0x41D050 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump is the original
   CWorkUpBuildingRole dump at 0x443F40, called by address; then " 1 " and " flag190 " (the byte at +0x190 as an int). */
void CAnimalRanchRole::Dump(msvc6::OStream &stream)
{
    ((void (CC_THISCALL *)(void *, msvc6::OStream *))(uintptr_t)0x00443F40)(this, &stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    s << (char)(' ') << (int)flag190 << (char)(' ');
}

/* 0x41CFF0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CAnimalRanchRole *CAnimalRanchRole::ScalarDeleting(unsigned flags)
{
    CAnimalRanchRole *self = this;
    self->Destruct();
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(self);
    return self;
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL int S4R_CAnimalRanchRole_TypeId(game::roles::buildings::CAnimalRanchRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CAnimalRanchRole_Kind(game::roles::buildings::CAnimalRanchRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CAnimalRanchRole_Dump(game::roles::buildings::CAnimalRanchRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::buildings::CAnimalRanchRole *S4R_CAnimalRanchRole_ScalarDeleting(game::roles::buildings::CAnimalRanchRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CAnimalRanchRole_Destruct(game::roles::buildings::CAnimalRanchRole *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnimalRanchRole_SetTableEntry(game::roles::buildings::CAnimalRanchRole *self, game::simulation::ObjectBase *object)
{
    self->SetTableEntry(object);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnimalRanchRole_Slot6(game::roles::buildings::CAnimalRanchRole *self, game::simulation::ObjectBase *object)
{
    self->Slot6(object);
    S4R_NO_TAIL_JUMP();
}
