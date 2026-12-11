/* CStorageBuildingRole.cpp - CStorageBuildingRole (CStorageBuildingRole.hpp): 0x439DE0 (slot 2, the scalar deleting destructor),
   0x439E00 (its body), 0x439D90 (slot 0), 0x43A3D0 (slot 3), 0x439DC0 (slot 10), 0x439DB0 (slot 13), 0x43A790 (slot 17),
   0x439DD0 (slot 23), 0x439DA0 (slot 28). Not rebuilt: see the header. */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CStorageBuildingRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/ObjectBase.hpp"

/* game globals and original functions */
#define STORAGE_TYPE_ID        GAME_VAR(int, 0x006293E0)                /* the role's type id (slot 0) */
#define STORAGE_KIND           0xC                                      /* the kind number of the storage (slot 28) */
#define STORAGE_TASK_FLAG      0x200                                    /* bit of the object's flag word (+0x14) that runs slot 22 */
#define STORAGE_TASK_SLOT22    22                                       /* the role's virtual slot called by slot 3 */
#define STORAGE_OBJECT_TASK    14                                       /* the task the object gets from slot 3 */
#define IBUILDING_VTABLE       ((void *)0x005C4244)                     /* the vptr of IBuildingRole, stored by the body */
#define ORIG_FREE              ((void (CC_CDECL *)(void *))0x005AFEF6)  /* the block free (cdecl, one argument) */

namespace game {
namespace roles {
namespace buildings {

/* 0x439E00 (thiscall, no arguments; ret 0): the destructor body */
void CStorageBuildingRole::DestructorBody()
{
    ORIG_FREE((void *)ids);
    ids = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
    vtable = IBUILDING_VTABLE;
}

/* 0x439DE0 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2 */
game::roles::IBuildingRole *CStorageBuildingRole::ScalarDeleting(unsigned flags)
{
    DestructorBody();
    if (flags & 1)
        ORIG_FREE((void *)this);
    return this;
}

/* 0x439D90 (thiscall, no arguments; ret 0): virtual slot 0 */
int CStorageBuildingRole::TypeId()
{
    return STORAGE_TYPE_ID;
}

/* 0x43A3D0 (thiscall, one argument: the object; ret 4): virtual slot 3 */
void CStorageBuildingRole::StartObjectTask(game::simulation::ObjectBase *object)
{
    if ((object->field14 & STORAGE_TASK_FLAG) != 0)
        ((void (CC_THISCALL *)(void *, void *, int))VFUNC(this, STORAGE_TASK_SLOT22))(this, object, 1);
    object->SetTaskByManager(STORAGE_OBJECT_TASK); /* 0x470C70 */
}

/* 0x439DC0 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CStorageBuildingRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x439DB0 (thiscall, one argument; ret 4): virtual slot 13 */
int CStorageBuildingRole::ReturnZeroSlot13(int unused)
{
    (void)unused;
    return 0;
}

/* 0x43A790 (thiscall, one argument; ret 4): virtual slot 17 */
void CStorageBuildingRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x439DD0 (thiscall, two arguments; ret 8): virtual slot 23 */
void CStorageBuildingRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x439DA0 (thiscall, no arguments; ret 0): virtual slot 28 */
int CStorageBuildingRole::KindSlot28()
{
    return STORAGE_KIND;
}

}
}
}

/* the hook thunks end in their own ret N (a forwarding call is followed by the barrier, so no tail jump is made) */
CC_THISCALL game::roles::IBuildingRole *S4R_CStorageBuildingRole_ScalarDeleting(game::roles::buildings::CStorageBuildingRole *self, unsigned flags)
{
    game::roles::IBuildingRole *r = self->ScalarDeleting(flags);
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL void S4R_CStorageBuildingRole_DestructorBody(game::roles::buildings::CStorageBuildingRole *self)
{
    self->DestructorBody();
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL int S4R_CStorageBuildingRole_TypeId(game::roles::buildings::CStorageBuildingRole *self)
{
    int r = self->TypeId();
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL void S4R_CStorageBuildingRole_StartObjectTask(game::roles::buildings::CStorageBuildingRole *self, game::simulation::ObjectBase *object)
{
    self->StartObjectTask(object);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL uint8_t S4R_CStorageBuildingRole_ReturnTrueSlot10(game::roles::buildings::CStorageBuildingRole *self)
{
    bool r = self->ReturnTrueSlot10();
    __asm__ __volatile__("" ::: "memory");
    return r ? 1 : 0;
}

CC_THISCALL int S4R_CStorageBuildingRole_ReturnZeroSlot13(game::roles::buildings::CStorageBuildingRole *self, int unused)
{
    int r = self->ReturnZeroSlot13(unused);
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL void S4R_CStorageBuildingRole_NoOpSlot17(game::roles::buildings::CStorageBuildingRole *self, int unused)
{
    self->NoOpSlot17(unused);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CStorageBuildingRole_NoOpSlot23(game::roles::buildings::CStorageBuildingRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL int S4R_CStorageBuildingRole_KindSlot28(game::roles::buildings::CStorageBuildingRole *self)
{
    int r = self->KindSlot28();
    __asm__ __volatile__("" ::: "memory");
    return r;
}
