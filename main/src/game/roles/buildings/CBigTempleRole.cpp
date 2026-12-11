/* CBigTempleRole.cpp - CBigTempleRole (CBigTempleRole.hpp): 0x41E760 (TypeId), 0x41E750 (Kind), 0x41E7D0 (Dump),
   0x41E7A0 (ScalarDeleting), 0x41E8C0 (RunState), 0x41E9E0 (Animate), 0x41E870 (Start), 0x41E830 (SetEntry),
   0x41E970 (StartPlacement), 0x41E770, 0x41E780, 0x41E720, 0x41E730, 0x41E740, 0x41E790 (the constant and empty slots).
   Not rebuilt: 0x41EA20 (slot 22, an SEH frame), the stream constructor 0x41E690, the factory 0x425075. */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CBigTempleRole.hpp"
#include "game/ObjectBase.hpp"
#include "game/roles/RoleConstants.hpp"
#include "resources/CGfxManager.hpp"

/* game globals and the original functions still called (their stack cleanup as in the disassembly) */
#define BIGTEMPLE_TYPE_ID      GAME_VAR(int, 0x0062815C)   /* the role's type id (slot 0) */
#define BIGTEMPLE_KIND         0x11                         /* the big temple's kind number (slot 28) */
#define BIGTEMPLE_TABLE        0x0068CFB0                  /* the building-type table: entries of 0x350 bytes */
#define BIGTEMPLE_ENTRY_SIZE   848                         /* 0x350, the stride of the table (a multiplication of the index Y) */
#define BIGTEMPLE_GFX()        static_cast<::resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C))   /* the graphics manager */
#define BIGTEMPLE_PLACER       ((void *)0x0072C450)        /* the object of the placement call (0x455370, its global) */
#define BIGTEMPLE_CELL_FLAGS   GAME_VAR(uint8_t *, 0x00681CF0)    /* the table of the cell flags (a pointer, bit 1 = blocked) */
#define BIGTEMPLE_CELL_WORDS   GAME_VAR(uint16_t *, 0x00681E08)   /* the table of the cell words (nonzero = taken) */

#define BIGTEMPLE_VTABLE_IBUILDING ((void *)0x005C4244)    /* the vptr of IBuildingRole */
#define BIGTEMPLE_TASK_IDLE    0x1F                        /* the task number of the idle path (SetTaskByManager) */
#define BIGTEMPLE_TASK_NEXT    0x0E                        /* the task number when an order is set */

#define ORIG_FREE            ((void (CC_CDECL *)(void *))0x005AFEF6)                          /* the block free (cdecl, one argument) */
#define ORIG_ROLE_BASE_INIT  ((void (CC_THISCALL *)(void *, void *))0x0042A160)              /* thiscall(role, object), ret 4 */
#define ORIG_KIND_CALL       ((void (CC_CDECL *)(unsigned))0x004B7480)                        /* cdecl(kind), ret 0 */
#define ORIG_MAP_INDEX       ((unsigned (CC_THISCALL *)(void *))0x004202B0)                   /* thiscall(object), ret 0: the cell index */
#define ORIG_PLACE_ORDER     ((void (CC_THISCALL *)(void *, int, int, int, int, int, int))0x00455370)  /* thiscall, ret 0x18 */
#define ORIG_GFX_JOBS        ((void (CC_THISCALL *)(void *, int, unsigned, unsigned, int, void *))0x00586370)  /* thiscall, ret 0x14 */

/* the dump (the MSVC6 operator<< overloads, the IAT addresses as in IBuildingRole.cpp) */
#define DUMP_CHAR(s, c)    ((void *(CC_CDECL *)(void *, char))IAT_PTR(0x005C14E0))((s), (c))
#define DUMP_UINT(s, v)    ((void *(CC_THISCALL *)(void *, unsigned))IAT_PTR(0x005C157C))((s), (unsigned)(v))
#define DUMP_INT(s, v)     ((void *(CC_THISCALL *)(void *, int))IAT_PTR(0x005C158C))((s), (int)(v))

namespace game {
namespace roles {
namespace buildings {

namespace {

/* the building-type entry of an object: index Y = 83 * kind + word0C (kind = the byte at +0x20 and 0xF), entry = table + 848 * Y */
uint8_t *BigTempleEntryFor(game::simulation::ObjectBase *obj)
{
    unsigned kind = obj->byte20 & 0xF;
    unsigned y = 83 * kind + obj->word0C;
    return reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(BIGTEMPLE_TABLE) + BIGTEMPLE_ENTRY_SIZE * y);
}

/* the task call of the object (0x470C70) */
void SetTask(game::simulation::ObjectBase *obj, int task)
{
    obj->SetTaskByManager(task);
}

}

/* 0x41E760 (thiscall, no arguments; ret 0): virtual slot 0 */
int CBigTempleRole::TypeId()
{
    return BIGTEMPLE_TYPE_ID;
}

/* 0x41E750 (thiscall, no arguments; ret 0): virtual slot 28 */
int CBigTempleRole::Kind()
{
    return BIGTEMPLE_KIND;
}

/* 0x41E7D0 (thiscall, one argument: the stream; ret 4): virtual slot 1. The base dump, then " 2 " (the constant 2) and
   " <counter> " (the counter at +0x17C as an int). */
void CBigTempleRole::Dump(void *stream)
{
    IBuildingRole::Dump(stream);
    void *s = stream;
    s = DUMP_CHAR(s, ' '); s = DUMP_UINT(s, 2);            s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, orders17C);     s = DUMP_CHAR(s, ' ');
}

/* 0x41E7A0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
IBuildingRole *CBigTempleRole::ScalarDeleting(unsigned flags)
{
    IBuildingRole *self = this;
    vtable = BIGTEMPLE_VTABLE_IBUILDING;
    if ((flags & 1) != 0)
        ORIG_FREE(this);
    return self;
}

/* 0x41E8C0 (thiscall, one argument: the object; ret 4): virtual slot 3, the state machine. States other than 2 and 3 do
   nothing. State 2 counts the flag05 up to the entry's limit; state 3 starts a placement when the object has the flag
   0x1000, then sets the task 0x0E (with the entry's flag at 0x1E0 nonzero) or 0x1F (when the counter is below 10). */
void CBigTempleRole::RunState(game::simulation::ObjectBase *obj)
{
    /* the object's flag 0x200 makes the role call its slot 22 (the original SEH frame at 0x41EA20) with (obj, 1) first */
    if ((obj->field14 & 0x200) != 0)
        ((void (CC_THISCALL *)(void *, void *, int))VFUNC(this, 22))(this, obj, 1);

    unsigned state = active;
    if (state == 2) {
        unsigned limit = entry[0x1E0];
        if (flag05 > limit) {
            flag05 = 0;
            active = 3;
            SetTask(obj, 1);
            return;
        }
        flag05 = (uint8_t)(flag05 + 1);
        SetTask(obj, BIGTEMPLE_TASK_NEXT);
        return;
    }
    if (state != 3)
        return;

    if ((obj->field14 & 0x1000) != 0)
        StartPlacement(obj);
    if (orders17C >= 10)
        return;
    if (entry[0x1E0] != 0) {
        flag05 = 0;
        active = 2;
        SetTask(obj, BIGTEMPLE_TASK_NEXT);
        return;
    }
    SetTask(obj, BIGTEMPLE_TASK_IDLE);
}

/* 0x41E9E0 (thiscall, two arguments: the object and a value; ret 8): virtual slot 5 */
void CBigTempleRole::Animate(game::simulation::ObjectBase *obj, int value)
{
    ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 4))(this, obj);     /* the base step of the object (slot 4) */
    unsigned kind = obj->byte20 & 0xF;
    unsigned word = obj->word0C;
    ORIG_GFX_JOBS(BIGTEMPLE_GFX(), value, kind, word, 1, &jobs[0]);     /* 0x586370: the job counters */
}

/* 0x41E870 (thiscall, one argument: the object; ret 4): virtual slot 6 */
void CBigTempleRole::Start(game::simulation::ObjectBase *obj)
{
    ORIG_ROLE_BASE_INIT(this, obj);                                       /* 0x42A160 */
    active = 3;
    ORIG_KIND_CALL(obj->byte20 >> 4);                                     /* 0x4B7480 */
    if ((obj->field14 & 0x200) != 0)
        ((void (CC_THISCALL *)(void *, void *, int))VFUNC(this, 22))(this, obj, 0);
    SetTask(obj, BIGTEMPLE_TASK_IDLE);
}

/* 0x41E830 (thiscall, one argument: the object; ret 4): virtual slot 7 */
void CBigTempleRole::SetEntry(game::simulation::ObjectBase *obj)
{
    entry = BigTempleEntryFor(obj);
}

/* 0x41E970 (thiscall, one argument: the object; ret 4): the placement helper of RunState. The cell index of the object
   (0x4202B0) must be free in both tables (the byte's bit 1 clear and the word zero); then 0x455370 gets the object's
   position (+0x48: x low word, y high word), the kind (byte +0x20 >> 4), the entry's byte +0x1DE, 1 and 2, and the
   counter +0x17C goes up. */
void CBigTempleRole::StartPlacement(game::simulation::ObjectBase *obj)
{
    unsigned index = ORIG_MAP_INDEX(obj);
    if ((BIGTEMPLE_CELL_FLAGS[index] & 1) != 0)
        return;
    if (BIGTEMPLE_CELL_WORDS[index] != 0)
        return;

    /* the target position at +0x48 of the object (not named in ObjectBase): low word x, high word y (signed) */
    uint32_t target = *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(obj) + 0x48);
    int x = (int)(target & 0xFFFF);
    int y = (int)((int32_t)target >> 16);
    int kind = obj->byte20 >> 4;
    int entryValue = static_cast<int8_t>(entry[0x1DE]);
    ORIG_PLACE_ORDER(BIGTEMPLE_PLACER, x, y, kind, entryValue, 1, 2);
    orders17C = (uint8_t)(orders17C + 1);
}

/* 0x41E770 (thiscall, no arguments; ret 0; returns true): virtual slot 10 */
bool CBigTempleRole::ReturnTrue()
{
    return true;
}

/* 0x41E780 (thiscall, no arguments; ret 0; returns true): virtual slot 11 */
bool CBigTempleRole::ReturnTrue11()
{
    return true;
}

/* 0x41E720 (thiscall, one argument; ret 4; returns 0): virtual slot 13 */
int CBigTempleRole::ReturnZero13(int unused)
{
    (void)unused;
    return 0;
}

/* 0x41E730 (thiscall, one argument; ret 4; returns 0): virtual slot 14 */
int CBigTempleRole::ReturnZero14(int unused)
{
    (void)unused;
    return 0;
}

/* 0x41E740 (thiscall, one argument; ret 4): virtual slot 17, empty */
void CBigTempleRole::NoOp17(int unused)
{
    (void)unused;
}

/* 0x41E790 (thiscall, two arguments; ret 8): virtual slot 23, empty */
void CBigTempleRole::NoOp23(int a, int b)
{
    (void)a;
    (void)b;
}

}
}
}

/* the hook entries (thiscall, the stack cleanup of each original) */
CC_THISCALL int S4R_CBigTempleRole_TypeId(game::roles::buildings::CBigTempleRole *self)
{
    int result = self->TypeId();
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL int S4R_CBigTempleRole_Kind(game::roles::buildings::CBigTempleRole *self)
{
    int result = self->Kind();
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL void S4R_CBigTempleRole_Dump(game::roles::buildings::CBigTempleRole *self, void *stream)
{
    self->Dump(stream);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL game::roles::IBuildingRole *S4R_CBigTempleRole_ScalarDeleting(game::roles::buildings::CBigTempleRole *self, unsigned flags)
{
    game::roles::IBuildingRole *result = self->ScalarDeleting(flags);
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL void S4R_CBigTempleRole_RunState(game::roles::buildings::CBigTempleRole *self, game::simulation::ObjectBase *obj)
{
    self->RunState(obj);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CBigTempleRole_Animate(game::roles::buildings::CBigTempleRole *self, game::simulation::ObjectBase *obj, int value)
{
    self->Animate(obj, value);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CBigTempleRole_Start(game::roles::buildings::CBigTempleRole *self, game::simulation::ObjectBase *obj)
{
    self->Start(obj);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CBigTempleRole_SetEntry(game::roles::buildings::CBigTempleRole *self, game::simulation::ObjectBase *obj)
{
    self->SetEntry(obj);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CBigTempleRole_StartPlacement(game::roles::buildings::CBigTempleRole *self, game::simulation::ObjectBase *obj)
{
    self->StartPlacement(obj);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL uint8_t S4R_CBigTempleRole_ReturnTrue(game::roles::buildings::CBigTempleRole *self)
{
    bool result = self->ReturnTrue();
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL uint8_t S4R_CBigTempleRole_ReturnTrue11(game::roles::buildings::CBigTempleRole *self)
{
    bool result = self->ReturnTrue11();
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL int S4R_CBigTempleRole_ReturnZero13(game::roles::buildings::CBigTempleRole *self, int unused)
{
    int result = self->ReturnZero13(unused);
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL int S4R_CBigTempleRole_ReturnZero14(game::roles::buildings::CBigTempleRole *self, int unused)
{
    int result = self->ReturnZero14(unused);
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL void S4R_CBigTempleRole_NoOp17(game::roles::buildings::CBigTempleRole *self, int unused)
{
    self->NoOp17(unused);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CBigTempleRole_NoOp23(game::roles::buildings::CBigTempleRole *self, int a, int b)
{
    self->NoOp23(a, b);
    __asm__ __volatile__("" ::: "memory");
}
