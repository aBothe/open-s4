/* CLookoutTowerRole.cpp - CLookoutTowerRole (CLookoutTowerRole.hpp): 0x425730 (TypeId), 0x425720 (Kind), 0x430D30 (Dump),
   0x425770 (ScalarDeleting), 0x430E30 (RunState), 0x430F30 (Animate), 0x430DD0 (Start), 0x430D90 (SetEntry), 0x430E10
   (StartTask), 0x425740, 0x425750, 0x4256F0, 0x425700, 0x425710, 0x425760 (the constant and empty slots).
   Not rebuilt: 0x430F80 (slot 22, an SEH frame), the stream constructor 0x430CA0, the factory 0x424E0F. */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CLookoutTowerRole.hpp"
#include "game/ObjectBase.hpp"
#include "game/roles/RoleConstants.hpp"
#include "resources/CGfxManager.hpp"

/* game globals and the original functions still called (their stack cleanup as in the disassembly) */
#define LOOKOUT_TYPE_ID        GAME_VAR(int, 0x00628AB4)   /* the role's type id (slot 0) */
#define LOOKOUT_KIND           9                            /* the lookout tower's kind number (slot 28) */
#define LOOKOUT_ALERT_KIND     GAME_VAR(int, 0x007D2080)   /* the kind that shows the text message of RunState (name not known) */
#define LOOKOUT_TABLE          0x0068CFB0                  /* the building-type table: entries of 0x350 bytes */
#define LOOKOUT_ENTRY_SIZE     848                         /* 0x350, the stride of the table (a multiplication of the index Y) */
#define LOOKOUT_GFX()          static_cast<::resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C))   /* the graphics manager */

#define LOOKOUT_VTABLE_IBUILDING  ((void *)0x005C4244)     /* the vptr of IBuildingRole */
#define LOOKOUT_TASK_IDLE         0x1F                     /* the task number passed to SetTaskByManager on the idle path */
#define LOOKOUT_TEXT_ID           0x992                    /* the text shown by RunState when the alert kind matches */

#define ORIG_FREE            ((void (CC_CDECL *)(void *))0x005AFEF6)                          /* the block free (cdecl, one argument) */
#define ORIG_ROLE_BASE_INIT  ((void (CC_THISCALL *)(void *, void *))0x0042A160)              /* thiscall(role, object), ret 4 */
#define ORIG_OWNER_CALL      ((void (CC_THISCALL *)(void *, int))0x0042A3C0)                  /* thiscall(manager, 0x10), ret 4 */
#define ORIG_AREA_CHECK      ((bool (CC_CDECL *)(int, int, int, int, int))0x0051CDB0)         /* cdecl(x, y, 0x20, 0x3C, kind) */
#define ORIG_SHOW_MESSAGE    ((int (CC_CDECL *)(int, int, int, int))0x004F5E80)               /* CTextMsgHandler::ShowMessageAt */
#define ORIG_GFX_JOBS        ((void (CC_THISCALL *)(void *, int, unsigned, unsigned, int, void *))0x00586370)  /* thiscall, ret 0x14 */
#define ORIG_ANIMATE_BASE    ((void (CC_THISCALL *)(void *, int, int))0x00429930)            /* thiscall(role, value, kind), ret 8 */

/* the dump (the MSVC6 operator<< overloads, the IAT addresses as in IBuildingRole.cpp) */
#define DUMP_CHAR(s, c)    ((void *(CC_CDECL *)(void *, char))IAT_PTR(0x005C14E0))((s), (c))
#define DUMP_UINT(s, v)    ((void *(CC_THISCALL *)(void *, unsigned))IAT_PTR(0x005C157C))((s), (unsigned)(v))
#define DUMP_BOOL(s, v)    ((void *(CC_THISCALL *)(void *, bool))IAT_PTR(0x005C1574))((s), (bool)(v))

namespace game {
namespace roles {
namespace buildings {

namespace {

/* the building-type entry of an object: index Y = 83 * kind + word0C (kind = the byte at +0x20 and 0xF), entry = table + 848 * Y */
uint8_t *LookoutEntryFor(game::simulation::ObjectBase *obj)
{
    unsigned kind = obj->byte20 & 0xF;
    unsigned y = 83 * kind + obj->word0C;
    return reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(LOOKOUT_TABLE) + LOOKOUT_ENTRY_SIZE * y);
}

/* the task call of the object (0x470C70) */
void SetTask(game::simulation::ObjectBase *obj, int task)
{
    obj->SetTaskByManager(task);
}

}

/* 0x425730 (thiscall, no arguments; ret 0): virtual slot 0 */
int CLookoutTowerRole::TypeId()
{
    return LOOKOUT_TYPE_ID;
}

/* 0x425720 (thiscall, no arguments; ret 0): virtual slot 28 */
int CLookoutTowerRole::Kind()
{
    return LOOKOUT_KIND;
}

/* 0x430D30 (thiscall, one argument: the stream; ret 4): virtual slot 1. The base dump, then " 1 " (the constant 1 as an
   unsigned) and " <flag> " (the flag at +0x17C as a bool). */
void CLookoutTowerRole::Dump(void *stream)
{
    IBuildingRole::Dump(stream);
    void *s = stream;
    s = DUMP_CHAR(s, ' '); s = DUMP_UINT(s, 1);       s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_BOOL(s, flag17C != 0); s = DUMP_CHAR(s, ' ');
}

/* 0x425770 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
IBuildingRole *CLookoutTowerRole::ScalarDeleting(unsigned flags)
{
    IBuildingRole *self = this;
    vtable = LOOKOUT_VTABLE_IBUILDING;
    if ((flags & 1) != 0)
        ORIG_FREE(this);
    return self;
}

/* 0x430E30 (thiscall, one argument: the object; ret 4): virtual slot 3, the state machine. The state (the byte +4):
   1 waits for the object's slot 30 (0x478 test, a call on the role); 3 checks the area (0x51CDB0) and the flag +0x17C
   and, with the alert kind, shows the text; other states go to 3. Every path ends with the object's task (0x470C70). */
void CLookoutTowerRole::RunState(game::simulation::ObjectBase *obj)
{
    /* the object's flag 0x200 makes the role call its slot 22 (the original SEH frame at 0x430F80) with (obj, 1) first */
    if ((obj->field14 & 0x200) != 0)
        ((void (CC_THISCALL *)(void *, void *, int))VFUNC(this, 22))(this, obj, 1);

    unsigned state = active;
    if (state == 1) {
        /* the state 1 waits for the role's slot 30 (0x430F13): on true it goes to state 3, else it sets the task only */
        if (((bool (CC_THISCALL *)(void *, void *))VFUNC(this, 30))(this, obj)) {
            active = 3;
            return;
        }
        SetTask(obj, LOOKOUT_TASK_IDLE);
        return;
    }

    if (state == 3) {
        if (byte1D == 0) {
            SetTask(obj, LOOKOUT_TASK_IDLE);
            return;
        }
        int x = obj->pos & 0xFFFF;
        int y = obj->pos >> 16;
        int kind = obj->byte20 >> 4;
        if (!ORIG_AREA_CHECK(x, y, 0x20, 0x3C, kind)) {
            flag17C = 0;
            SetTask(obj, LOOKOUT_TASK_IDLE);
            return;
        }
        if (flag17C != 0) {
            SetTask(obj, LOOKOUT_TASK_IDLE);
            return;
        }
        /* the owner's manager (the owner's field at +0x58) gets the value 0x10 (0x42A3C0) */
        void *owner = ROLE_OBJECT_TABLE[ownerId];
        void *manager = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(owner) + 0x58);
        ORIG_OWNER_CALL(manager, 0x10);
        if (kind == LOOKOUT_ALERT_KIND)
            ORIG_SHOW_MESSAGE(LOOKOUT_TEXT_ID, kind, x, y);
        flag17C = 1;
        SetTask(obj, LOOKOUT_TASK_IDLE);
        return;
    }

    /* other states: state 3, then the task */
    active = 3;
    SetTask(obj, LOOKOUT_TASK_IDLE);
}

/* 0x430F30 (thiscall, two arguments: the object and a value; ret 8): virtual slot 5 */
void CLookoutTowerRole::Animate(game::simulation::ObjectBase *obj, int value)
{
    ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 4))(this, obj);     /* the base step of the object (slot 4) */
    unsigned kind = obj->byte20 & 0xF;
    unsigned word = obj->word0C;
    ORIG_GFX_JOBS(LOOKOUT_GFX(), value, kind, word, 1, &jobs[0]);        /* 0x586370: the job counters */
    ORIG_ANIMATE_BASE(this, value, obj->byte20 >> 4);                     /* 0x429930 */
}

/* 0x430DD0 (thiscall, one argument: the object; ret 4): virtual slot 6 */
void CLookoutTowerRole::Start(game::simulation::ObjectBase *obj)
{
    ORIG_ROLE_BASE_INIT(this, obj);                                       /* 0x42A160 */
    active = 1;
    SetTask(obj, 2);
    flag17C = 0;
    if ((obj->field14 & 0x200) != 0)
        ((void (CC_THISCALL *)(void *, void *, int))VFUNC(this, 22))(this, obj, 0);
}

/* 0x430D90 (thiscall, one argument: the object; ret 4): virtual slot 7 */
void CLookoutTowerRole::SetEntry(game::simulation::ObjectBase *obj)
{
    entry = LookoutEntryFor(obj);
}

/* 0x430E10 (thiscall, two arguments: the object and an unused value; ret 8; returns true): virtual slot 19 */
bool CLookoutTowerRole::StartTask(game::simulation::ObjectBase *obj, int unused)
{
    (void)unused;
    byte1D = 1;
    active = 3;
    SetTask(obj, LOOKOUT_TASK_IDLE);
    return true;
}

/* 0x425740 (thiscall, no arguments; ret 0; returns true): virtual slot 10 */
bool CLookoutTowerRole::ReturnTrue()
{
    return true;
}

/* 0x425750 (thiscall, no arguments; ret 0; returns true): virtual slot 11 */
bool CLookoutTowerRole::ReturnTrue11()
{
    return true;
}

/* 0x4256F0 (thiscall, one argument; ret 4; returns 0): virtual slot 13 */
int CLookoutTowerRole::ReturnZero13(int unused)
{
    (void)unused;
    return 0;
}

/* 0x425700 (thiscall, one argument; ret 4; returns 0): virtual slot 14 */
int CLookoutTowerRole::ReturnZero14(int unused)
{
    (void)unused;
    return 0;
}

/* 0x425710 (thiscall, one argument; ret 4): virtual slot 17, empty */
void CLookoutTowerRole::NoOp17(int unused)
{
    (void)unused;
}

/* 0x425760 (thiscall, two arguments; ret 8): virtual slot 23, empty */
void CLookoutTowerRole::NoOp23(int a, int b)
{
    (void)a;
    (void)b;
}

}
}
}

/* the hook entries (thiscall, the stack cleanup of each original) */
CC_THISCALL int S4R_CLookoutTowerRole_TypeId(game::roles::buildings::CLookoutTowerRole *self)
{
    int result = self->TypeId();
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL int S4R_CLookoutTowerRole_Kind(game::roles::buildings::CLookoutTowerRole *self)
{
    int result = self->Kind();
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL void S4R_CLookoutTowerRole_Dump(game::roles::buildings::CLookoutTowerRole *self, void *stream)
{
    self->Dump(stream);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL game::roles::IBuildingRole *S4R_CLookoutTowerRole_ScalarDeleting(game::roles::buildings::CLookoutTowerRole *self, unsigned flags)
{
    game::roles::IBuildingRole *result = self->ScalarDeleting(flags);
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL void S4R_CLookoutTowerRole_RunState(game::roles::buildings::CLookoutTowerRole *self, game::simulation::ObjectBase *obj)
{
    self->RunState(obj);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CLookoutTowerRole_Animate(game::roles::buildings::CLookoutTowerRole *self, game::simulation::ObjectBase *obj, int value)
{
    self->Animate(obj, value);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CLookoutTowerRole_Start(game::roles::buildings::CLookoutTowerRole *self, game::simulation::ObjectBase *obj)
{
    self->Start(obj);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CLookoutTowerRole_SetEntry(game::roles::buildings::CLookoutTowerRole *self, game::simulation::ObjectBase *obj)
{
    self->SetEntry(obj);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL uint8_t S4R_CLookoutTowerRole_StartTask(game::roles::buildings::CLookoutTowerRole *self, game::simulation::ObjectBase *obj, int unused)
{
    bool result = self->StartTask(obj, unused);
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL uint8_t S4R_CLookoutTowerRole_ReturnTrue(game::roles::buildings::CLookoutTowerRole *self)
{
    bool result = self->ReturnTrue();
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL uint8_t S4R_CLookoutTowerRole_ReturnTrue11(game::roles::buildings::CLookoutTowerRole *self)
{
    bool result = self->ReturnTrue11();
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL int S4R_CLookoutTowerRole_ReturnZero13(game::roles::buildings::CLookoutTowerRole *self, int unused)
{
    int result = self->ReturnZero13(unused);
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL int S4R_CLookoutTowerRole_ReturnZero14(game::roles::buildings::CLookoutTowerRole *self, int unused)
{
    int result = self->ReturnZero14(unused);
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL void S4R_CLookoutTowerRole_NoOp17(game::roles::buildings::CLookoutTowerRole *self, int unused)
{
    self->NoOp17(unused);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CLookoutTowerRole_NoOp23(game::roles::buildings::CLookoutTowerRole *self, int a, int b)
{
    self->NoOp23(a, b);
    __asm__ __volatile__("" ::: "memory");
}
