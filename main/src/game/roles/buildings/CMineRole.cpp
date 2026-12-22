/* CMineRole.cpp - CMineRole (CMineRole.hpp): 0x434B10 (TypeId), 0x434B30 (ScalarDeleting), 0x434B00 (Kind), 0x434F80 (SetTableEntry),
   0x434B20 and 0x435530 (ReturnTrue, ReturnTrue11), 0x434AF0 (ReturnZero), 0x435540 (EnsureOwnerTask), 0x435430 (Slot5),
   0x4352E0 (slot 3, StartObjectTask), 0x435560 (slot 14, FindIdForKey).
   The destructor body 0x434B50 is rebuilt (DtorBody). Not rebuilt (original code): the debug dump 0x434D80, slot 6 0x434FC0,
   slot 19 0x4351A0, slot 22 0x435CA0, slot 23 0x435880 (see the header). */
#include "s4.h"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/buildings/CMineRole.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/objects/CPile.hpp"
#include "resources/CGfxManager.hpp"
#include "game/CPlayerManager.hpp"
#include "game/CTextMsgHandler.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* game globals and constants */
#define MINE_TYPE_ID          GAME_VAR(int, 0x00629218)   /* the role's type id (slot 0) */
#define MINE_KIND             7                            /* the constant of slot 28 (its meaning is not known) */
#define MINE_TASK_10          0x10                         /* the task given to the owner (slot 17) */
#define MINE_TEXT_ID          0x9DE                        /* the text of the message of slot 3 (its meaning is not known) */

/* the virtual slot 15 of an object (ObjectBase::ReturnZero15 unless the class overrides it) */
static uint32_t ObjectSlot15(game::simulation::ObjectBase *object)
{
    return reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(object, 15))(object);
}


/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

namespace game {
namespace roles {
namespace buildings {

/* 0x434B10 (thiscall, no arguments; ret 0) */
int CMineRole::TypeId()
{
    return MINE_TYPE_ID;
}

/* 0x434B30 (thiscall, one argument: the flags; ret 4) */
CMineRole *CMineRole::ScalarDeleting(unsigned flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x434B50 (thiscall, no arguments; ret 0): the destructor body. The second list (+0x19C) is freed and its three words are
   cleared, then the first list (+0x18C) likewise, then the vptr becomes 0x5C4244. */
void CMineRole::DtorBody()
{
    typedef void (CC_CDECL *FreeFn)(void *);
    const FreeFn freeBlock = reinterpret_cast<FreeFn>(0x005AFEF6);
    freeBlock(ids2Begin);
    ids2Begin = nullptr;
    ids2End = nullptr;
    ids2StorageEnd = nullptr;
    freeBlock(idsBegin);
    idsBegin = nullptr;
    idsEnd = nullptr;
    idsStorageEnd = nullptr;
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x005C4244);
}

/* 0x434B00 (thiscall, no arguments; ret 0) */
int CMineRole::Kind()
{
    return MINE_KIND;
}

/* 0x434F80 (thiscall, one argument: the object; ret 4) */
void CMineRole::SetTableEntry(game::simulation::ObjectBase *object)
{
    if (object == nullptr)
        return;
    uint32_t kindPart = (uint32_t)(object->byte20 & 0xF);
    uint32_t index = kindPart * kBuildingTypeKindStep + object->type;
    tableEntry = BuildingTypeEntry(index);
}

/* 0x434B20 (thiscall, no arguments; ret 0) */
bool CMineRole::ReturnTrue()
{
    return true;
}

/* 0x435530 (thiscall, no arguments; ret 0) */
bool CMineRole::ReturnTrue11()
{
    return true;
}

/* 0x434AF0 (thiscall, one argument, unused; ret 4) */
int CMineRole::ReturnZero(int unused)
{
    return 0;
}

/* 0x435430 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. The base step (slot 4) on the
   object; the building image (0x586370, the job counters at +0x4C); the group record's byte (the table 0x7D19C4, 48 bytes per
   group) at out+0x2CB; the base's 0x429930 (the out block and the object's group); when the target object (targetId) has byte
   +0x49 equal to 1 and the role's byte +0x1D is 1, the record 0x4544B0 at out+0xC8; then the found object (word +0x17E): one
   record (0x41A2A0) at out+0x218 when its byte +0x49 is 1; then the listed ids (+0x18C to +0x190), one record each. */
void CMineRole::Slot5(game::simulation::ObjectBase *obj, uintptr_t *out)
{
    DrawBuilding(obj, out);
    const uint32_t player = obj->byte20 >> 4;
    StorePlayerColour(out, player);
    StoreBaseImages(out, player);
    StoreTargetImage(reinterpret_cast<uint8_t *>(out) + 0xC8);
    uint8_t *record = reinterpret_cast<uint8_t *>(out) + 0x218;
    AddObjectRecord(word17E, record);
    AddListedRecords(idsBegin, idsEnd, record);
}

void CMineRole::NoOp23(int a, int b)
{
}

/* 0x435540 (thiscall, one argument, unused; ret 4) */
void CMineRole::EnsureOwnerTask(int unused)
{
    game::simulation::ObjectBase *owner = CObjectList::Instance()[ownerId];
    if (owner->HasNoFlag(ObjectFlags::OnUpdateList))
        owner->RegisterForLogicUpdate(MINE_TASK_10);
}

/* 0x4352E0 (thiscall, one argument: the object; ret 4): virtual slot 3. When the object has flag 0x200 (Selected), the role's slot 22
   runs with (object, 1). Then the state (active, +0x04) decides:
   1: the role's slot 30 (this, object) true makes the state 3 with flag05 0; false gives the object task 0x1F.
   2: flag05 above the limit (the table entry's byte 0x1E0, at least 4) makes the state 3, flag05 0 and task 1; otherwise flag05 + 1
      and task 0xE.
   3: when byte1D is set, the object has flag 0x1000 and the object at +0x17E has health below 8, the table average 0x435EE0 counts
      the steps (counter1B8: 0 after a positive average, else +1). Above 15 the message MINE_TEXT_ID is shown when the object's
      player is the local one, and the counter restarts. Then 0x435890 runs on (this, object). Any other path gives task 0x1F.
   Other states do nothing. */
void CMineRole::StartObjectTask(game::simulation::ObjectBase *object)
{
    if (object->HasFlag(ObjectFlags::Selected))
        ((void (CC_THISCALL *)(void *, void *, int))VFUNC(this, 22))(this, object, 1);

    switch (active) {
    case 1:
        if (((uint8_t (CC_THISCALL *)(void *, void *))VFUNC(this, 30))(this, object)) {
            active = 3;
            flag05 = 0;
        } else {
            object->RegisterForLogicUpdate(0x1F);
        }
        return;
    case 2: {
        uint8_t limit = static_cast<uint8_t *>(tableEntry)[0x1E0];
        if (limit < 4)
            limit = 4;
        if (flag05 > limit) {
            active = 3;
            flag05 = 0;
            object->RegisterForLogicUpdate(1);
        } else {
            flag05 = static_cast<uint8_t>(flag05 + 1);
            object->RegisterForLogicUpdate(0xE);
        }
        return;
    }
    case 3:
        break;
    default:
        return;
    }

    /* state 3 */
    if (byte1D == 0 || !object->HasFlag(ObjectFlags::Bit12)) {
        object->RegisterForLogicUpdate(0x1F);
        return;
    }
    game::simulation::ObjectBase *watched = CObjectList::Instance()[word17E];
    if (((int32_t (CC_THISCALL *)(void *))VFUNC(watched, 10))(watched) >= 8) {
        object->RegisterForLogicUpdate(0x1F);
        return;
    }
    const int32_t average = ((int32_t (CC_THISCALL *)(void *, void *))0x00435EE0)(this, object);
    if (average > 0)
        counter1B8 = 0;
    else
        counter1B8 = counter1B8 + 1;
    if (counter1B8 > 0xF) {
        if (object->OwnerPlayer() == static_cast<unsigned>(game::CPlayerManager::LocalPlayer())) {
            game::CTextMsgHandler::ShowMessageAt(MINE_TEXT_ID, static_cast<int>(object->OwnerPlayer()),
                                                 object->pos.x, static_cast<int16_t>(object->pos.y));
        }
        counter1B8 = 0;
    }
    ((void (CC_THISCALL *)(void *, void *))0x00435890)(this, object);
}

/* 0x435560 (thiscall, one argument: the key; ret 4): virtual slot 14. The listed ids (+0x18C to +0x190, 16-bit each) are read in
   order: the first whose object gives the key from its slot 15 is the answer. When none does, the word at +0x17E is the answer
   if its object gives the key, else 0. */
uint32_t CMineRole::FindIdForKey(int32_t key)
{
    const int32_t count = idsBegin != nullptr ? static_cast<int32_t>(idsEnd - idsBegin) : 0;
    for (int32_t i = 0; i < count; ++i) {
        const uint16_t id = idsBegin[i];
        if (static_cast<int32_t>(ObjectSlot15(CObjectList::Instance()[id])) == key)
            return id;
    }
    if (static_cast<int32_t>(ObjectSlot15(CObjectList::Instance()[word17E])) == key)
        return word17E;
    return 0;
}

}
}
}

/* the hook thunks (thiscall; each ends in its own ret N) */
CC_THISCALL int S4R_CMineRole_TypeId(game::roles::buildings::CMineRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CMineRole *S4R_CMineRole_ScalarDeleting(game::roles::buildings::CMineRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CMineRole_Kind(game::roles::buildings::CMineRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMineRole_SetTableEntry(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *object)
{
    self->SetTableEntry(object);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CMineRole_ReturnTrue(game::roles::buildings::CMineRole *self)
{
    auto result = self->ReturnTrue();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CMineRole_ReturnTrue11(game::roles::buildings::CMineRole *self)
{
    auto result = self->ReturnTrue11();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CMineRole_ReturnZero(game::roles::buildings::CMineRole *self, int unused)
{
    auto result = self->ReturnZero(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMineRole_EnsureOwnerTask(game::roles::buildings::CMineRole *self, int unused)
{
    self->EnsureOwnerTask(unused);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CMineRole_Slot5(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *obj, uintptr_t *out)
{
    self->Slot5(obj, out);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CMineRole_NoOp23(game::roles::buildings::CMineRole *self, int a, int b)
{
    self->NoOp23(a, b);
    S4R_NO_TAIL_JUMP();
}

/* 0x434B50 (thiscall, no arguments; ret 0): the thunk of CMineRole::DtorBody */
void CC_THISCALL S4R_CMineRole_DtorBody(game::roles::buildings::CMineRole *self)
{
    self->DtorBody();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x4352E0 (thiscall, one argument: the object; ret 4): the thunk of CMineRole::StartObjectTask (virtual slot 3) */
void CC_THISCALL S4R_CMineRole_StartObjectTask(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *object)
{
    self->StartObjectTask(object);
    S4R_NO_TAIL_JUMP();
}

/* 0x435560 (thiscall, one argument: the key; ret 4): the thunk of CMineRole::FindIdForKey (virtual slot 14) */
uint32_t CC_THISCALL S4R_CMineRole_FindIdForKey(game::roles::buildings::CMineRole *self, int32_t key)
{
    uint32_t r = self->FindIdForKey(key);
    S4R_NO_TAIL_JUMP();
    return r;
}
