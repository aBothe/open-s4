/* CManakopterHallRole.cpp - CManakopterHallRole (CManakopterHallRole.hpp): 0x4314A0 (TypeId), 0x431510 (ScalarDeleting), 0x431620
   (DestroyBody), 0x4314D0 (Kind), 0x431740 (SetTableEntry), 0x4314E0 and 0x4314F0 (ReturnTrue, ReturnTrue11), 0x4314B0 and 0x4314C0
   (ReturnZero, slots 13 and 14), 0x431500 (NoOp23).
   Also rebuilt: slot 1 0x431630 (Dump), slot 5 0x431A10. Not rebuilt (original code): slot 3 0x4317F0, slot 6 0x431780, slot 17 0x431AA0,
   slot 19 0x4317E0, slot 22 0x431A90 (see the header). */
#include "s4.h"
#include "game/objects/CBuilding.hpp"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/roles/buildings/CManakopterHallRole.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"

/* game globals and constants */
#define MANA_TYPE_ID          GAME_VAR(int, 0x00628AB8)   /* the role's type id (slot 0) */
#define MANA_KIND             0x15                         /* the constant of slot 28 (its meaning is not known) */

/* the IBuildingRole vptr (0x5C4244) that the destructor body stores */

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

namespace game {
namespace roles {
namespace buildings {

/* 0x4314A0 (thiscall, no arguments; ret 0) */
int CManakopterHallRole::TypeId()
{
    return MANA_TYPE_ID;
}

/* 0x431510 (thiscall, one argument: the flags; ret 4) */
CManakopterHallRole *CManakopterHallRole::ScalarDeleting(unsigned flags)
{
    DestroyBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x431620 (thiscall, no arguments; ret 0) */
void CManakopterHallRole::DestroyBody()
{
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x4314D0 (thiscall, no arguments; ret 0) */
int CManakopterHallRole::Kind()
{
    return MANA_KIND;
}

/* 0x431740 (thiscall, one argument: the object; ret 4) */
void CManakopterHallRole::SetTableEntry(game::simulation::ObjectBase *object)
{
    if (object == nullptr)
        return;
    uint32_t kindPart = (uint32_t)(static_cast<unsigned>(object->Race()));
    uint32_t index = kindPart * kBuildingTypeKindStep + object->type;
    tableEntry = BuildingTypeEntry(index);
}

/* 0x4314E0 (thiscall, no arguments; ret 0) */
bool CManakopterHallRole::ReturnTrue()
{
    return true;
}

/* 0x4314F0 (thiscall, no arguments; ret 0) */
bool CManakopterHallRole::ReturnTrue11()
{
    return true;
}

/* 0x4314B0 and 0x4314C0 (thiscall, one argument, unused; ret 4) */
int CManakopterHallRole::ReturnZero(int unused)
{
    return 0;
}

/* 0x431500 (thiscall, two arguments, unused; ret 8) */
void CManakopterHallRole::NoOp23(int a, int b)
{
}

void CManakopterHallRole::NoOp22(int a, int b)
{
}

}
}
}

/* the hook thunks (thiscall; each ends in its own ret N) */
CC_THISCALL int S4R_CManakopterHallRole_TypeId(game::roles::buildings::CManakopterHallRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CManakopterHallRole *S4R_CManakopterHallRole_ScalarDeleting(game::roles::buildings::CManakopterHallRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CManakopterHallRole_DestroyBody(game::roles::buildings::CManakopterHallRole *self)
{
    self->DestroyBody();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CManakopterHallRole_Kind(game::roles::buildings::CManakopterHallRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CManakopterHallRole_SetTableEntry(game::roles::buildings::CManakopterHallRole *self, game::simulation::ObjectBase *object)
{
    self->SetTableEntry(object);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CManakopterHallRole_ReturnTrue(game::roles::buildings::CManakopterHallRole *self)
{
    auto result = self->ReturnTrue();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CManakopterHallRole_ReturnTrue11(game::roles::buildings::CManakopterHallRole *self)
{
    auto result = self->ReturnTrue11();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CManakopterHallRole_ReturnZero13(game::roles::buildings::CManakopterHallRole *self, int unused)
{
    auto result = self->ReturnZero(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CManakopterHallRole_ReturnZero14(game::roles::buildings::CManakopterHallRole *self, int unused)
{
    auto result = self->ReturnZero(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CManakopterHallRole_NoOp23(game::roles::buildings::CManakopterHallRole *self, int a, int b)
{
    self->NoOp23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CManakopterHallRole_NoOp22(game::roles::buildings::CManakopterHallRole *self, int a, int b)
{
    self->NoOp22(a, b);
    S4R_NO_TAIL_JUMP();
}

/* 0x4317E0 (thiscall, two arguments, unused; ret 8): virtual slot 19, returns false (xor al, al) */
bool game::roles::buildings::CManakopterHallRole::ReturnFalse19(int a, int b)
{
    (void)a;
    (void)b;
    return false;
}

uint8_t CC_THISCALL S4R_CManakopterHallRole_ReturnFalse19(game::roles::buildings::CManakopterHallRole *self, int a, int b)
{
    const uint8_t result = self->ReturnFalse19(a, b);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x431780 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup (see the header) */
void game::roles::buildings::CManakopterHallRole::Setup(game::simulation::ObjectBase *object)
{
    ((void (CC_THISCALL *)(void *, void *))0x0042A160)(this, object);
    active = 2;
    field17C = GAME_VAR(uint32_t, 0x0072C388);
    counter180 = GAME_VAR(uint32_t, 0x0072C368);
    counter184 = GAME_VAR(uint32_t, 0x0072C378);
    field194 = 0;
    field188 = 0;
    field18C = 0;
    field190 = 0;
    ((void (CC_THISCALL *)(void *, int32_t))0x00470C70)(object, 0x0E);
}

CC_THISCALL void S4R_CManakopterHallRole_Setup(game::roles::buildings::CManakopterHallRole *self, game::simulation::ObjectBase *object)
{
    self->Setup(object);
    S4R_NO_TAIL_JUMP();
}

/* 0x431A10 (thiscall, two arguments: the object, the out block; ret 8): virtual slot 5 (see the header) */
void game::roles::buildings::CManakopterHallRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    soundSlots[5].rate = 3;
    soundSlots[6].rate = 3;
    RunBaseStep(building);
    if (active == 3) {
        jobs[3].job = soundSlots[3].job;
        jobs[3].counter = field194;
    } else {
        jobs[3].job = 0;
        jobs[5].counter = 0;
        jobs[6].counter = 0;
    }
    jobs[0].job = soundSlots[0].job;
    jobs[0].counter = field17C;
    StoreBuildingImage(building, record, building.type);
}

CC_THISCALL void S4R_CManakopterHallRole_StepAndDraw(game::roles::buildings::CManakopterHallRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

/* 0x431AA0 (thiscall, one argument: the good index; ret 4): virtual slot 17 (see the header) */
void game::roles::buildings::CManakopterHallRole::OnGoodTeleported(int good)
{
    if (good == 7)
    {
        ++counter180;
        return;
    }
    if (good == 0x14)
    {
        ++counter184;
        return;
    }
    const uint32_t *names = reinterpret_cast<const uint32_t *>(0x005C58B8);
    ((void (CC_CDECL *)(int, const char *, ...))IAT_PTR(0x005C1064))(1, "Shaman teleported invalid good %s to ManakopterHall.",
        reinterpret_cast<const char *>(names[good * 2]), reinterpret_cast<const char *>(names[good * 2 + 1]));
}

void CC_THISCALL S4R_CManakopterHallRole_OnGoodTeleported(game::roles::buildings::CManakopterHallRole *self, int good)
{
    self->OnGoodTeleported(good);
    S4R_NO_TAIL_JUMP();
}

/* 0x431630 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump (see the header) */
void game::roles::buildings::CManakopterHallRole::Dump(msvc6::OStream &os)
{
    game::roles::IBuildingRole::Dump(os);
    os << ' '; os << 3u; os << ' ';
    os << ' '; os << static_cast<int>(field188); os << ' ';
    os << ' '; os << static_cast<int>(field18C); os << ' ';
    os << ' '; os << static_cast<int>(field190); os << ' ';
    os << ' '; os << static_cast<int>(field194); os << ' ';
    os << ' '; os << static_cast<int>(field17C); os << ' ';
    os << ' '; os << static_cast<int>(counter180); os << ' ';
    os << ' '; os << static_cast<int>(counter184); os << ' ';
}

void CC_THISCALL S4R_CManakopterHallRole_Dump(game::roles::buildings::CManakopterHallRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
