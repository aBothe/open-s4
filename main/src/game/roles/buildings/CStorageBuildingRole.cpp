/* CStorageBuildingRole.cpp - CStorageBuildingRole (CStorageBuildingRole.hpp): 0x439DE0 (slot 2, the scalar deleting destructor),
   0x439E00 (its body), 0x439D90 (slot 0), 0x43A3D0 (slot 3), 0x439DC0 (slot 10), 0x439DB0 (slot 13), 0x43A790 (slot 17),
   0x439DD0 (slot 23), 0x439DA0 (slot 28), 0x43A020 (slot 1, the dump), 0x43A400 (slot 5). Not rebuilt: see the header. */
#include "s4.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CStorageBuildingRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"

/* game globals and original functions */
#define STORAGE_TYPE_ID        GAME_VAR(int, 0x006293E0)                /* the role's type id (slot 0) */
#define STORAGE_KIND           0xC                                      /* the kind number of the storage (slot 28) */
#define STORAGE_TASK_FLAG      0x200                                    /* bit of the object's flag word (+0x14) that runs slot 22 */
#define STORAGE_TASK_SLOT22    22                                       /* the role's virtual slot called by slot 3 */
#define STORAGE_OBJECT_TASK    14                                       /* the task the object gets from slot 3 */
#define STORAGE_FOOTPRINTS     ((uint8_t *)0x0068CFB0)                  /* the footprint table, 0x350-byte records */
#define STORAGE_FOOTPRINT_SIZE 0x350u                                   /* the size of a footprint record */
#define STORAGE_GFX()          static_cast<::resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C))  /* the graphics manager */
#define STORAGE_RECORDS        0x218u                                   /* the out block's offset of the records of slot 5 */
#define STORAGE_FOOTPRINT_KIND 83u                                      /* the index step of the object's kind (byte +0x20 & 0xF) */

namespace game {
namespace roles {
namespace buildings {

/* 0x439E00 (thiscall, no arguments; ret 0): the destructor body */
void CStorageBuildingRole::DestructorBody()
{
    CALL_OPERATOR_DELETE((void *)ids);
    ids = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x439DE0 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2 */
game::roles::IBuildingRole *CStorageBuildingRole::ScalarDeleting(unsigned flags)
{
    DestructorBody();
    if (flags & 1)
        CALL_OPERATOR_DELETE((void *)this);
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
    object->RegisterForLogicUpdate(STORAGE_OBJECT_TASK); /* 0x470C70 */
}

/* 0x439DC0 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CStorageBuildingRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x439E40 (thiscall, no arguments; ret 0): virtual slot 11. An owner id of 0 gives true at once. Otherwise the owner object
   (table 0x738A4C) gives its sector through 0x4202D0, the cell is the entry of 0x7798A4, and 0x49B2D0 gets (the owner id, j) for
   j = 1 to 42; its results are not used. Returns true. */
bool CStorageBuildingRole::Slot11()
{
    if (ownerId == 0)
        return true;
    void *object = GAME_VAR(void **, 0x00738A4C)[ownerId];
    const uint32_t sector = ((uint32_t (CC_THISCALL *)(void *))0x004202D0)(object);
    void *cell = GAME_VAR(void **, 0x007798A4)[sector];
    for (int j = 1; j < 0x2B; ++j)
        ((uint8_t (CC_THISCALL *)(void *, int, int))0x0049B2D0)(cell, ownerId, j);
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

/* 0x43A020 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump is IBuildingRole::Dump (0x429070);
   then " 1 ", the int at +0x17C, " 1 ", the count 43 (unsigned), the 43 bytes at +0x180 (ints), and the id vector (begin +0x1B0,
   end +0x1B4): its count (unsigned, (end - begin) / 2; 0 for a null begin) and its values. */
void CStorageBuildingRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    s << (char)(' ') << (int)field17C << (char)(' ');
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    s << (char)(' ') << (unsigned)(0x2B) << (char)(' ');
    for (int i = 0; i < 0x2B; i++)
        s << (char)(' ') << (int)field180[i] << (char)(' ');
    int32_t n = ids ? (int32_t)(idsEnd - ids) : 0;
    s << (char)(' ') << (unsigned)n << (char)(' ');
    for (int32_t i = 0; i < n; i++)
        s << (char)(' ') << (unsigned short)ids[i] << (char)(' ');
}

/* 0x439DA0 (thiscall, no arguments; ret 0): virtual slot 28 */
int CStorageBuildingRole::KindSlot28()
{
    return STORAGE_KIND;
}

/* 0x43A400 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. The base step (slot 4) on the
   object; the building image into the out block (0x586370: the kind is the object's low nibble at +0x20, the word at +0x0C,
   the flags 1, the role's job counters at +0x4C); then, for each id of the id vector (+0x1B0 to +0x1B4, 16-bit ids), the object
   of the table 0x738A4C at that index, when its byte +0x49 is 1, gets its record (0x41A2A0, the record pointer, then 0x10 more
   bytes) from +0x218 of the out block onward. The byte +0x49 and the out block's layout are not named yet. */
void CStorageBuildingRole::Slot5(game::simulation::ObjectBase *obj, uintptr_t *out)
{
    void **vt = *reinterpret_cast<void ***>(this);
    ((void (CC_THISCALL *)(void *, void *))vt[4])(this, obj);
    ORIG_GFX_JOBS(STORAGE_GFX(), out, obj->byte20 & 0xF, obj->word0C, 1, &jobs[0]);
    if (ids == nullptr)
        return;
    uint8_t *record = reinterpret_cast<uint8_t *>(out) + STORAGE_RECORDS;
    const int32_t count = static_cast<int32_t>(idsEnd - ids);
    for (int32_t i = 0; i < count; ++i) {
        game::simulation::ObjectBase *listed = GAME_VAR(game::simulation::ObjectBase **, 0x00738A4C)[ids[i]];
        if (reinterpret_cast<const uint8_t *>(listed)[0x49] == 1) {
            ((void (CC_STDCALL *)(void *))0x0041A2A0)(record);
            record += 0x10;
        }
    }
}

/* 0x43A2C0 (thiscall, one argument: the object; ret 4): virtual slot 7. Sets the footprint record (see the header); then the
   sector word of the object (0x4202D0) goes to 0x43AED0, the original that fills the id vector (not rebuilt). */
void CStorageBuildingRole::SelectFootprint(game::simulation::ObjectBase *obj)
{
    uint8_t kind = obj->byte20 & 0xF;
    uint16_t word0C = *reinterpret_cast<uint16_t *>(reinterpret_cast<uint8_t *>(obj) + 0x0C);
    uint32_t index = STORAGE_FOOTPRINT_KIND * kind + word0C;
    footprint = STORAGE_FOOTPRINTS + STORAGE_FOOTPRINT_SIZE * index;
    const uint32_t sector = ((uint32_t (CC_THISCALL *)(void *))0x004202D0)(obj);
    ((void (CC_THISCALL *)(void *, int))0x0043AED0)(this, (int)sector);
}

}
}
}

/* the hook thunks end in their own ret N (a forwarding call is followed by the barrier, so no tail jump is made) */
CC_THISCALL game::roles::IBuildingRole *S4R_CStorageBuildingRole_ScalarDeleting(game::roles::buildings::CStorageBuildingRole *self, unsigned flags)
{
    game::roles::IBuildingRole *r = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CStorageBuildingRole_DestructorBody(game::roles::buildings::CStorageBuildingRole *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CStorageBuildingRole_TypeId(game::roles::buildings::CStorageBuildingRole *self)
{
    int r = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CStorageBuildingRole_StartObjectTask(game::roles::buildings::CStorageBuildingRole *self, game::simulation::ObjectBase *object)
{
    self->StartObjectTask(object);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CStorageBuildingRole_Slot11(game::roles::buildings::CStorageBuildingRole *self)
{
    bool r = self->Slot11();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CStorageBuildingRole_ReturnTrueSlot10(game::roles::buildings::CStorageBuildingRole *self)
{
    bool r = self->ReturnTrueSlot10();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL int S4R_CStorageBuildingRole_ReturnZeroSlot13(game::roles::buildings::CStorageBuildingRole *self, int unused)
{
    int r = self->ReturnZeroSlot13(unused);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CStorageBuildingRole_NoOpSlot17(game::roles::buildings::CStorageBuildingRole *self, int unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CStorageBuildingRole_NoOpSlot23(game::roles::buildings::CStorageBuildingRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CStorageBuildingRole_Dump(game::roles::buildings::CStorageBuildingRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CStorageBuildingRole_KindSlot28(game::roles::buildings::CStorageBuildingRole *self)
{
    int r = self->KindSlot28();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CStorageBuildingRole_Slot5(game::roles::buildings::CStorageBuildingRole *self, game::simulation::ObjectBase *obj, uintptr_t *out)
{
    self->Slot5(obj, out);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CStorageBuildingRole_SelectFootprint(game::roles::buildings::CStorageBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->SelectFootprint(obj);
    S4R_NO_TAIL_JUMP();
}
