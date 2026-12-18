/* CEyeCatcherRole.cpp - CEyeCatcherRole (CEyeCatcherRole.hpp): 0x425930 (TypeId), 0x425920 (Kind), 0x425970 (ScalarDeleting),
   0x425990 (Destruct, the body of the scalar deleting destructor), 0x42FA20 (SetTypeEntry, slot 7), 0x42FA90 (slot 3),
   0x425940 and 0x425950 (slots 10 and 11), 0x4258F0 and 0x425900 (slots 13 and 14), 0x425910 (slot 17), 0x425960 (slot 23).
   0x42FA60 (slot 6, calls 0x42A160 and the role's slot 22), 0x42FAA0 (slot 5, the building image and the level image).
   Not rebuilt (original code): 0x42FB40 (slot 22, the statistics writer). */
#include "s4.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CEyeCatcherRole.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/ObjectBase.hpp"

/* game globals and original functions */
#define EYE_TYPE_ID          GAME_VAR(int, 0x00628AA8)  /* the role's type id (slot 0) */
#define EYE_KIND             0x13                       /* the kind number (slot 28), a guess */
#define EYE_GFX()            static_cast<::resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C))  /* the graphics manager */

namespace game {
namespace roles {
namespace buildings {

/* 0x42F9F0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump (0x429070, IBuildingRole::Dump),
   then " 1 " (the constant 1 as an unsigned). */
void CEyeCatcherRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
}

/* 0x425930 (thiscall, no arguments; ret 0) */
int CEyeCatcherRole::TypeId()
{
    return EYE_TYPE_ID;
}

/* 0x425920 (thiscall, no arguments; ret 0) */
int CEyeCatcherRole::Kind()
{
    return EYE_KIND;
}

/* 0x425990 (thiscall, no arguments; ret 0): the destructor body */
void CEyeCatcherRole::Destruct()
{
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x425970 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CEyeCatcherRole *CEyeCatcherRole::ScalarDeleting(unsigned flags)
{
    CEyeCatcherRole *self = this;
    self->Destruct();
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(self);
    return self;
}

/* 0x42FA20 (thiscall, one argument: the building; ret 4): virtual slot 7. The index t = 83 * (byte20 & 0xF) + word0C; the entry is
   0x68CFB0 + 848 * t. Only the entry pointer is stored here. */
void CEyeCatcherRole::SetTypeEntry(game::simulation::CBuilding *building)
{
    uint32_t low = building->byte20 & 0xF;
    uint32_t index = low * 83u + building->word0C;
    typeEntry = BuildingTypeEntry(index);
}

/* 0x42FAA0 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. The base step (slot 4) on the
   object; the building image into the out block (0x586370: the kind is the object's low nibble at +0x20, the word at +0x0C,
   the flags 1, the role's job counters at +0x4C); then, when the level (byte at +0x164) is set, the level's resource image
   (0x586770: the id is the level, the direction 0, the frame is the cycle at +0x167) into the out block's dwords at +0x68 and
   +0x6C, and the sign-extended words at +0x168 and +0x16A into +0x70 and +0x74. The out block has no named type yet. */
void CEyeCatcherRole::Slot5(game::simulation::ObjectBase *object, uintptr_t *out)
{
    void **vt = *reinterpret_cast<void ***>(this);
    ((void (CC_THISCALL *)(void *, void *))vt[4])(this, object);
    ORIG_GFX_JOBS(EYE_GFX(), out, object->byte20 & 0xF, object->word0C, 1, &jobs[0]);
    if (level != 0) {
        uintptr_t image[2] = {0, 0};
        S4R_GfxGetResourceImage(EYE_GFX(), image, level, 0, cycle);
        uint8_t *block = reinterpret_cast<uint8_t *>(out);
        *reinterpret_cast<uintptr_t *>(block + 0x68) = image[0];
        *reinterpret_cast<uintptr_t *>(block + 0x6C) = image[1];
        *reinterpret_cast<int32_t *>(block + 0x70) = static_cast<int32_t>(static_cast<int16_t>(word168));
        *reinterpret_cast<int32_t *>(block + 0x74) = static_cast<int32_t>(static_cast<int16_t>(word16A));
    }
}

/* 0x42FA60 (thiscall, one argument: the object; ret 4): virtual slot 6. The original 0x42A160 takes the object (one stack
   argument, this in ECX). Then the role's slot 22 is called with the object and 0 when bit 9 of the object's word at +0x14 is set. */
void CEyeCatcherRole::Slot6(game::simulation::ObjectBase *object)
{
    ((void (CC_THISCALL *)(void *, void *))0x0042A160)(this, object);
    if ((object->field14 & 0x200) != 0) {
        void **vt = *reinterpret_cast<void ***>(this);
        ((void (CC_THISCALL *)(void *, void *, int))vt[22])(this, object, 0);
    }
}

/* 0x42FA90 (thiscall, one argument; ret 4): virtual slot 3, empty */
void CEyeCatcherRole::NoOpSlot3(int unused)
{
    (void)unused;
}

/* 0x425940 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CEyeCatcherRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x425950 (thiscall, no arguments; ret 0): virtual slot 11 */
bool CEyeCatcherRole::ReturnTrueSlot11()
{
    return true;
}

/* 0x4258F0 (thiscall, one argument; ret 4): virtual slot 13 */
bool CEyeCatcherRole::ReturnFalseSlot13(int unused)
{
    (void)unused;
    return false;
}

/* 0x425900 (thiscall, one argument; ret 4): virtual slot 14 */
bool CEyeCatcherRole::ReturnFalseSlot14(int unused)
{
    (void)unused;
    return false;
}

/* 0x425910 (thiscall, one argument; ret 4): virtual slot 17, empty */
void CEyeCatcherRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x425960 (thiscall, two arguments; ret 8): virtual slot 23, empty */
void CEyeCatcherRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL int S4R_CEyeCatcherRole_TypeId(game::roles::buildings::CEyeCatcherRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CEyeCatcherRole_Kind(game::roles::buildings::CEyeCatcherRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CEyeCatcherRole *S4R_CEyeCatcherRole_ScalarDeleting(game::roles::buildings::CEyeCatcherRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CEyeCatcherRole_Destruct(game::roles::buildings::CEyeCatcherRole *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CEyeCatcherRole_SetTypeEntry(game::roles::buildings::CEyeCatcherRole *self, game::simulation::CBuilding *building)
{
    self->SetTypeEntry(building);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CEyeCatcherRole_Slot5(game::roles::buildings::CEyeCatcherRole *self, game::simulation::ObjectBase *object, uintptr_t *out)
{
    self->Slot5(object, out);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CEyeCatcherRole_Slot6(game::roles::buildings::CEyeCatcherRole *self, game::simulation::ObjectBase *object)
{
    self->Slot6(object);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CEyeCatcherRole_NoOpSlot3(game::roles::buildings::CEyeCatcherRole *self, int unused)
{
    self->NoOpSlot3(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CEyeCatcherRole_ReturnTrueSlot10(game::roles::buildings::CEyeCatcherRole *self)
{
    bool r = self->ReturnTrueSlot10();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CEyeCatcherRole_ReturnTrueSlot11(game::roles::buildings::CEyeCatcherRole *self)
{
    bool r = self->ReturnTrueSlot11();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CEyeCatcherRole_ReturnFalseSlot13(game::roles::buildings::CEyeCatcherRole *self, int unused)
{
    bool r = self->ReturnFalseSlot13(unused);
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CEyeCatcherRole_ReturnFalseSlot14(game::roles::buildings::CEyeCatcherRole *self, int unused)
{
    bool r = self->ReturnFalseSlot14(unused);
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CEyeCatcherRole_NoOpSlot17(game::roles::buildings::CEyeCatcherRole *self, int unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CEyeCatcherRole_NoOpSlot23(game::roles::buildings::CEyeCatcherRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CEyeCatcherRole_Dump(game::roles::buildings::CEyeCatcherRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
