/* CGatherBuildingRole.cpp - CGatherBuildingRole (CGatherBuildingRole.hpp): 0x4254A0 (Destruct), 0x425480 (slot 2), 0x4305D0 (slot 1),
   0x425450 (slot 0), 0x430790 (slot 19), 0x430A90 (slot 11), 0x425460 (slot 10), 0x425410 (slot 13), 0x425420 (slot 14),
   0x425430 (slot 17), 0x425470 (slot 23), 0x425440 (slot 28).
   0x430630 (slot 7, the type setter with the 0x72E154 kind table).
   Not rebuilt yet (original code): slot 3 (0x4307F0), slot 6 (0x4306A0), slot 22 (0x430AA0, the trace of
   the state), the stream constructor (0x430540). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CGatherBuildingRole.hpp"
#include "game/CObjectList.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "msvc6_stream.h"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/objects/CPile.hpp"

#define GATHER_GFX()     static_cast<::resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C))  /* the graphics manager */

using game::simulation::CObjectList;

/* game globals and the vtable of the base */
#define GATHER_TYPE_ID        GAME_VAR(int, 0x00628AB0)   /* the role's type id (slot 0) */
#define GATHER_TYPE_COUNT_OFFSET  0x1E0                  /* byte of the type entry: the count of the type's kind, zero means none */

namespace game {
namespace roles {
namespace buildings {

/* 0x430A20 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. The base step (slot 4) on the object;
   the building image (0x586370, the job counters at +0x4C); the base's 0x429930 (the out block and the object's group, the
   tribe-independent high nibble of +0x20); then, when the found object (the id in foundId) has byte +0x49 equal to 1, one
   record (0x41A2A0) at out+0x218. The out block's layout is not named yet. */
void CGatherBuildingRole::Slot5(game::simulation::ObjectBase *obj, uintptr_t *out)
{
    void **vt = *reinterpret_cast<void ***>(this);
    ((void (CC_THISCALL *)(void *, void *))vt[4])(this, obj);
    GetBuildingImage(GATHER_GFX(), out, obj->byte20 & 0xF, obj->word0C, 1, &jobs[0]);
    ((void (CC_THISCALL *)(void *, void *, uint32_t))0x00429930)(this, out, obj->byte20 >> 4);
    game::simulation::ObjectBase *found = CObjectList::Instance()[foundId];
    if (static_cast<const game::simulation::CPile *>(found)->byte49 == 1)
        ((void (CC_STDCALL *)(void *))0x0041A2A0)(reinterpret_cast<uint8_t *>(out) + 0x218);
}

/* 0x4254A0 (thiscall, no arguments; ret 0): the destructor body, stores the IBuildingRole vptr */
void CGatherBuildingRole::Destruct()
{
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x425480 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CGatherBuildingRole *CGatherBuildingRole::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x4305D0 (thiscall, one argument: the stream; ret 4): virtual slot 1. The base dump, then the constant 1 (unsigned) and the
   word at +0x17C, each written between the stream's spaces: " ", "1", " ", " ", the word, " " (the original's calls in this
   order; the second space comes from the second group's first write). */
void CGatherBuildingRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    stream << (char)(' ');
    stream << (unsigned)(1);
    stream << (char)(' ');
    stream << (char)(' ');
    stream << (uint16_t)(foundId);
    stream << (char)(' ');
}

/* 0x425450 (thiscall, no arguments; ret 0): virtual slot 0 */
int CGatherBuildingRole::TypeId()
{
    return GATHER_TYPE_ID;
}

/* 0x430790 (thiscall, two arguments: the building object and the object id; ret 8): virtual slot 19 */
bool CGatherBuildingRole::Start(game::simulation::ObjectBase *building, int id)
{
    byte1D = 1;
    targetId = (uint16_t)id;
    game::simulation::ObjectBase *target = CObjectList::Instance()[id];
    target->field14 &= ~0x100;
    uint8_t kindCount = *(reinterpret_cast<uint8_t *>(typeEntry) + GATHER_TYPE_COUNT_OFFSET);
    if (kindCount != 0) {
        flag05 = 0;
        building->RegisterForLogicUpdate(0x0E);
        active = 2;
    } else {
        building->RegisterForLogicUpdate(0x1F);
    }
    return true;
}

/* 0x430A90 (thiscall, no arguments; ret 0): virtual slot 11 */
bool CGatherBuildingRole::ReturnTrueSlot11()
{
    return true;
}

/* 0x425460 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CGatherBuildingRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x425410 (thiscall, one argument, unused; ret 4): virtual slot 13 */
uint32_t CGatherBuildingRole::ReturnZeroSlot13(int unused)
{
    (void)unused;
    return 0;
}

/* 0x425420 (thiscall, one argument, unused; ret 4): virtual slot 14 */
uint32_t CGatherBuildingRole::FoundIdSlot14(int unused)
{
    (void)unused;
    return foundId;
}

/* 0x425430 (thiscall, one argument, unused; ret 4): virtual slot 17 */
void CGatherBuildingRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x425470 (thiscall, two arguments; ret 8): virtual slot 23 */
void CGatherBuildingRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x425440 (thiscall, no arguments; ret 0): virtual slot 28 */
int CGatherBuildingRole::ReturnSixSlot28()
{
    return 6;
}

/* 0x430630 (thiscall, one argument: the building object; ret 4): virtual slot 7, the type setter (see the header) */
void CGatherBuildingRole::SetType(game::simulation::ObjectBase *building)
{
    uint32_t a = building->byte20 & 0xF;
    uint32_t e = 83 * a + building->word0C;
    typeEntry = reinterpret_cast<uint8_t *>(0x0068CFB0) + 848 * e;
    int32_t kind = static_cast<int8_t>(reinterpret_cast<uint8_t *>(typeEntry)[0x1DE]);
    int32_t idx = 11 * kind + 770 * static_cast<int32_t>(a);
    uint32_t record = reinterpret_cast<uint32_t *>(0x0072E154)[idx];
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x20) = *reinterpret_cast<uint32_t *>(record);
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL void S4R_CGatherBuildingRole_Destruct(game::roles::buildings::CGatherBuildingRole *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::buildings::CGatherBuildingRole *S4R_CGatherBuildingRole_ScalarDeleting(game::roles::buildings::CGatherBuildingRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CGatherBuildingRole_Dump(game::roles::buildings::CGatherBuildingRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CGatherBuildingRole_TypeId(game::roles::buildings::CGatherBuildingRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CGatherBuildingRole_Start(game::roles::buildings::CGatherBuildingRole *self, game::simulation::ObjectBase *building, int id)
{
    auto result = self->Start(building, id);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CGatherBuildingRole_ReturnTrueSlot11(game::roles::buildings::CGatherBuildingRole *self)
{
    auto result = self->ReturnTrueSlot11();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CGatherBuildingRole_ReturnTrueSlot10(game::roles::buildings::CGatherBuildingRole *self)
{
    auto result = self->ReturnTrueSlot10();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CGatherBuildingRole_ReturnZeroSlot13(game::roles::buildings::CGatherBuildingRole *self, int unused)
{
    auto result = self->ReturnZeroSlot13(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CGatherBuildingRole_FoundIdSlot14(game::roles::buildings::CGatherBuildingRole *self, int unused)
{
    auto result = self->FoundIdSlot14(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CGatherBuildingRole_Slot5(game::roles::buildings::CGatherBuildingRole *self, game::simulation::ObjectBase *obj, uintptr_t *out)
{
    self->Slot5(obj, out);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CGatherBuildingRole_NoOpSlot17(game::roles::buildings::CGatherBuildingRole *self, int unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CGatherBuildingRole_NoOpSlot23(game::roles::buildings::CGatherBuildingRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CGatherBuildingRole_ReturnSixSlot28(game::roles::buildings::CGatherBuildingRole *self)
{
    auto result = self->ReturnSixSlot28();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CGatherBuildingRole_SetType(game::roles::buildings::CGatherBuildingRole *self, game::simulation::ObjectBase *building)
{
    self->SetType(building);
    S4R_NO_TAIL_JUMP();
}
