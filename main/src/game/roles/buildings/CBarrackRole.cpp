/* CBarrackRole.cpp - CBarrackRole (CBarrackRole.hpp): 0x41E030 (slot 5), 0x41D6E0 (slot 2, the scalar deleting destructor), 0x41D700 (its body),
   0x41D6A0 (slot 0), 0x41D6B0 (slot 10), 0x41D6C0 (slot 11), 0x41D680 (slot 17), 0x41DAF0 (slot 19), 0x41E3B0 (slot 20),
   0x41D6D0 (slot 23), 0x41D690 (slot 28), 0x41D920 (slot 7, the footprint lookup), 0x41D850 (slot 1, the dump).
   Not rebuilt: see the header. */
#include "s4.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CBarrackRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CPile.hpp"

/* game globals and original functions */
#define BARRACK_TYPE_ID        GAME_VAR(int, 0x00628138)                /* the role's type id (slot 0) */
#define BARRACK_FOOTPRINTS     ((uint8_t *)0x0068CFB0)                  /* the footprint table, 0x350-byte records (CBuilding.cpp) */
#define BARRACK_FOOTPRINT_SIZE 0x350u                                   /* the size of a footprint record */
#define BARRACK_FOOTPRINT_KIND 83u                                      /* the index step of the object's kind (byte +0x20 & 0xF) */
#define BARRACK_SLOT28_VALUE   11                                       /* the value of slot 28 */

namespace game {
namespace roles {
namespace buildings {

/* 0x41D700 (thiscall, no arguments; ret 0): the destructor body */
void CBarrackRole::DestructorBody()
{
    CALL_OPERATOR_DELETE((void *)ids);
    ids = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x41D6E0 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2 */
game::roles::IBuildingRole *CBarrackRole::ScalarDeleting(unsigned flags)
{
    DestructorBody();
    if (flags & 1)
        CALL_OPERATOR_DELETE((void *)this);
    return this;
}

/* 0x41D850 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump (0x429070, IBuildingRole::Dump),
   then " 3 ", " mode " (the byte at +0x17C as an int), " count " (the number of ids; 0 when the vector is empty), then
   " id " for each id (16-bit values). */
void CBarrackRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(3) << (char)(' ');
    s << (char)(' ') << (int)mode << (char)(' ');
    uint8_t count = ids ? (uint8_t)(idsEnd - ids) : 0;
    s << (char)(' ') << (int)count << (char)(' ');
    for (int i = 0; i < count; i++)
        s << (char)(' ') << (unsigned short)ids[i] << (char)(' ');
}

/* 0x41D6A0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CBarrackRole::TypeId()
{
    return BARRACK_TYPE_ID;
}

/* 0x41D6B0 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CBarrackRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x41D6C0 (thiscall, no arguments; ret 0): virtual slot 11 */
bool CBarrackRole::ReturnTrueSlot11()
{
    return true;
}

/* 0x41D680 (thiscall, one argument; ret 4): virtual slot 17 */
void CBarrackRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x41DAF0 (thiscall, two arguments; ret 8): virtual slot 19 */
bool CBarrackRole::ReturnTrueSlot19(int a, int b)
{
    (void)a;
    (void)b;
    return true;
}

/* 0x41E3B0 (thiscall, one argument; ret 4): virtual slot 20 */
void CBarrackRole::NoOpSlot20(int unused)
{
    (void)unused;
}

/* 0x41D6D0 (thiscall, two arguments; ret 8): virtual slot 23 */
void CBarrackRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x41D690 (thiscall, no arguments; ret 0): virtual slot 28 */
int CBarrackRole::ReturnConstSlot28()
{
    return BARRACK_SLOT28_VALUE;
}

/* 0x41D920 (thiscall, one argument: the object; ret 4): virtual slot 7. The index is 83 * (byte +0x20 & 0xF) + the word at
   +0xC of the object; the record is 848 (0x350) bytes. */
void CBarrackRole::SelectFootprint(game::simulation::ObjectBase *obj)
{
    uint8_t kind = obj->byte20 & 0xF;
    uint16_t word0C = obj->type;
    uint32_t index = BARRACK_FOOTPRINT_KIND * kind + word0C;
    footprint = BARRACK_FOOTPRINTS + BARRACK_FOOTPRINT_SIZE * index;
}

}
}
}

/* the hook entries (thiscall; a forwarding call ends with its own ret, the barrier keeps the compiler from a jmp) */

CC_THISCALL game::roles::IBuildingRole *S4R_CBarrackRole_ScalarDeleting(game::roles::buildings::CBarrackRole *self, unsigned flags)
{
    game::roles::IBuildingRole *r = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CBarrackRole_DestructorBody(game::roles::buildings::CBarrackRole *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CBarrackRole_TypeId(game::roles::buildings::CBarrackRole *self)
{
    int r = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL uint8_t S4R_CBarrackRole_ReturnTrueSlot10(game::roles::buildings::CBarrackRole *self)
{
    bool r = self->ReturnTrueSlot10();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CBarrackRole_ReturnTrueSlot11(game::roles::buildings::CBarrackRole *self)
{
    bool r = self->ReturnTrueSlot11();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CBarrackRole_NoOpSlot17(game::roles::buildings::CBarrackRole *self, int unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CBarrackRole_ReturnTrueSlot19(game::roles::buildings::CBarrackRole *self, int a, int b)
{
    bool r = self->ReturnTrueSlot19(a, b);
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CBarrackRole_Dump(game::roles::buildings::CBarrackRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBarrackRole_NoOpSlot20(game::roles::buildings::CBarrackRole *self, int unused)
{
    self->NoOpSlot20(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBarrackRole_NoOpSlot23(game::roles::buildings::CBarrackRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    S4R_NO_TAIL_JUMP();
}

/* 0x41DB00 (thiscall, one argument: the key; ret 4): virtual slot 13 (see the header) */
uint32_t game::roles::buildings::CBarrackRole::FindIdWhereValue(int key)
{
    if (ids == nullptr)
        return 0;
    const uint32_t count = static_cast<uint32_t>(idsEnd - ids);
    for (uint32_t i = 0; i < count; ++i) {
        game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[ids[i]];
        void **vt = *reinterpret_cast<void ***>(object);
        if (((int32_t (CC_THISCALL *)(void *))vt[15])(object) == key)
            return ids[i];
    }
    return 0;
}

CC_THISCALL uint32_t S4R_CBarrackRole_FindIdWhereValue(game::roles::buildings::CBarrackRole *self, int key)
{
    auto result = self->FindIdWhereValue(key);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CBarrackRole_ReturnConstSlot28(game::roles::buildings::CBarrackRole *self)
{
    int r = self->ReturnConstSlot28();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CBarrackRole_SelectFootprint(game::roles::buildings::CBarrackRole *self, game::simulation::ObjectBase *obj)
{
    self->SelectFootprint(obj);
    S4R_NO_TAIL_JUMP();
}

/* 0x41E030 (thiscall, two arguments: the object, the out block; ret 8): virtual slot 5 (see the header) */
void game::roles::buildings::CBarrackRole::Slot5(game::simulation::ObjectBase *obj, void *out)
{
    RunBaseStep(obj);
    StoreBuildingImage(obj, out, obj->type);

    /* the pile records: the ids of the vector, the cursor starts at out + 0x218 and moves 16 bytes per written record */
    uint8_t *cursor = static_cast<uint8_t *>(out) + 0x218;
    for (uint32_t i = 0; ids != nullptr && i < static_cast<uint32_t>(idsEnd - ids); ++i) {
        game::simulation::CPile *pile = reinterpret_cast<game::simulation::CPile *>(game::simulation::CObjectList::Instance()[ids[i]]);
        if (pile->byte49 == 1) {
            pile->WriteImageRecord(reinterpret_cast<int32_t *>(cursor));
            cursor += 0x10;
        }
    }
}

CC_THISCALL void S4R_CBarrackRole_Slot5(game::roles::buildings::CBarrackRole *self, game::simulation::ObjectBase *obj, void *out)
{
    self->Slot5(obj, out);
    S4R_NO_TAIL_JUMP();
}
