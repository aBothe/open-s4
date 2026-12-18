/* CDarkMushroomFarmRole.cpp - CDarkMushroomFarmRole (CDarkMushroomFarmRole.hpp): 0x425A10 (slot 2, the scalar deleting
   destructor), 0x425A30 (its body), 0x4259E0 (slot 0), 0x4259F0 (slot 10), 0x4259A0 (slot 13), 0x4259B0 (slot 14),
   0x4259C0 (slot 17), 0x42DDE0 (slot 19), 0x42E720 (slot 11), 0x42E190 (slot 22), 0x425A00 (slot 23), 0x4259D0 (slot 28), 0x42DC00 (slot 1, the dump), 0x42DD10 (slot 7, SetFrameTable), 0x42E120 (slot 5), 0x42DD70 (slot 6).
   Not rebuilt: see the header. */
#include "s4.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CDarkMushroomFarmRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/CObjectList.hpp"
#include "resources/CGfxManager.hpp"

using game::simulation::CObjectList;

/* game globals and original functions */
#define DARK_MUSHROOM_GFX()       static_cast<::resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C))  /* the graphics manager */
#define DARK_MUSHROOM_TYPE_ID     GAME_VAR(int, 0x00628A20)                /* the role's type id (slot 0) */
#define DARK_MUSHROOM_SLOT28_VALUE 0x14                                    /* the value of slot 28 */
#define DARK_MUSHROOM_FLAG_BIT    0x100u                                   /* bit of the object's flags cleared by slot 19 */
#define DARK_MUSHROOM_OWNER_COUNT_OFFSET 0x25                              /* the owner's byte past ObjectBase, read by slot 11 (name not known) */
#define DARK_MUSHROOM_RECORD_TABLE       0x007D1BD8u                       /* the records counted by slot 11 (table name not known) */
#define DARK_MUSHROOM_RECORD_STRIDE      0x90                              /* the size of one record of that table */

namespace game {
namespace roles {
namespace buildings {

/* 0x425A30 (thiscall, no arguments; ret 0): the destructor body (the role owns no blocks) */
void CDarkMushroomFarmRole::DestructorBody()
{
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x425A10 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2 */
game::roles::IBuildingRole *CDarkMushroomFarmRole::ScalarDeleting(unsigned flags)
{
    DestructorBody();
    if (flags & 1)
        CALL_OPERATOR_DELETE((void *)this);
    return this;
}

/* 0x4259E0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CDarkMushroomFarmRole::TypeId()
{
    return DARK_MUSHROOM_TYPE_ID;
}

/* 0x4259F0 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CDarkMushroomFarmRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x4259A0 (thiscall, one argument; ret 4): virtual slot 13 */
int CDarkMushroomFarmRole::ReturnZeroSlot13(int unused)
{
    (void)unused;
    return 0;
}

/* 0x4259B0 (thiscall, one argument; ret 4): virtual slot 14 */
int CDarkMushroomFarmRole::ReturnZeroSlot14(int unused)
{
    (void)unused;
    return 0;
}

/* 0x4259C0 (thiscall, one argument; ret 4): virtual slot 17 */
void CDarkMushroomFarmRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x42DDE0 (thiscall, two arguments; ret 8; returns false): virtual slot 19. The target id is the second argument. */
bool CDarkMushroomFarmRole::SetTarget(int unused, unsigned id)
{
    (void)unused;
    targetId = (uint16_t)id;
    CObjectList::Instance()[id]->field14 &= ~(int)DARK_MUSHROOM_FLAG_BIT;
    byte1D = 1;
    return false;
}

/* 0x42E720 (thiscall, no arguments; ret 0; returns true): virtual slot 11. The owner's object is the table entry ownerId; the
   byte at its +0x25 (beyond ObjectBase, not named) above zero selects the record at 0x7D1BD8 + 0x90 * byte, whose first dword is
   incremented. No null check on the table entry, as the original. */
bool CDarkMushroomFarmRole::CountOwnerRecord()
{
    game::simulation::ObjectBase *owner = CObjectList::Instance()[ownerId];
    uint8_t count = reinterpret_cast<uint8_t *>(owner)[DARK_MUSHROOM_OWNER_COUNT_OFFSET];
    if (count > 0)
        ++*reinterpret_cast<int *>(DARK_MUSHROOM_RECORD_TABLE + DARK_MUSHROOM_RECORD_STRIDE * count);
    return true;
}

/* 0x42E190 (thiscall, two arguments; ret 8): virtual slot 22 */
void CDarkMushroomFarmRole::NoOpSlot22(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x425A00 (thiscall, two arguments; ret 8): virtual slot 23 */
void CDarkMushroomFarmRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x4259D0 (thiscall, no arguments; ret 0): virtual slot 28 */
int CDarkMushroomFarmRole::ReturnConstSlot28()
{
    return DARK_MUSHROOM_SLOT28_VALUE;
}

}
}
}

/* the hook entries (thiscall; a forwarding call ends with its own ret, the barrier keeps the compiler from a jmp) */

/* 0x42DC00 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump is IBuildingRole::Dump (0x429070);
   then " 1 " and the seven dwords words180 (int each). */
void game::roles::buildings::CDarkMushroomFarmRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    for (int i = 0; i < 7; i++)
        s << (char)(' ') << (int)words180[i] << (char)(' ');
}

CC_THISCALL void S4R_CDarkMushroomFarmRole_Slot5(game::roles::buildings::CDarkMushroomFarmRole *self, game::simulation::ObjectBase *obj, uintptr_t *out)
{
    self->Slot5(obj, out);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkMushroomFarmRole_Slot6(game::roles::buildings::CDarkMushroomFarmRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkMushroomFarmRole_Slot3(game::roles::buildings::CDarkMushroomFarmRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot3(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkMushroomFarmRole_Dump(game::roles::buildings::CDarkMushroomFarmRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::IBuildingRole *S4R_CDarkMushroomFarmRole_ScalarDeleting(game::roles::buildings::CDarkMushroomFarmRole *self, unsigned flags)
{
    game::roles::IBuildingRole *r = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CDarkMushroomFarmRole_DestructorBody(game::roles::buildings::CDarkMushroomFarmRole *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CDarkMushroomFarmRole_TypeId(game::roles::buildings::CDarkMushroomFarmRole *self)
{
    int r = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL uint8_t S4R_CDarkMushroomFarmRole_ReturnTrueSlot10(game::roles::buildings::CDarkMushroomFarmRole *self)
{
    bool r = self->ReturnTrueSlot10();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL int S4R_CDarkMushroomFarmRole_ReturnZeroSlot13(game::roles::buildings::CDarkMushroomFarmRole *self, int unused)
{
    int r = self->ReturnZeroSlot13(unused);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL int S4R_CDarkMushroomFarmRole_ReturnZeroSlot14(game::roles::buildings::CDarkMushroomFarmRole *self, int unused)
{
    int r = self->ReturnZeroSlot14(unused);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CDarkMushroomFarmRole_NoOpSlot17(game::roles::buildings::CDarkMushroomFarmRole *self, int unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CDarkMushroomFarmRole_SetTarget(game::roles::buildings::CDarkMushroomFarmRole *self, int unused, unsigned targetId)
{
    bool r = self->SetTarget(unused, targetId);
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CDarkMushroomFarmRole_NoOpSlot22(game::roles::buildings::CDarkMushroomFarmRole *self, int a, int b)
{
    self->NoOpSlot22(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkMushroomFarmRole_NoOpSlot23(game::roles::buildings::CDarkMushroomFarmRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CDarkMushroomFarmRole_CountOwnerRecord(game::roles::buildings::CDarkMushroomFarmRole *self)
{
    bool r = self->CountOwnerRecord();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL int S4R_CDarkMushroomFarmRole_ReturnConstSlot28(game::roles::buildings::CDarkMushroomFarmRole *self)
{
    int r = self->ReturnConstSlot28();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x42E120 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. The three sound entries 0 to 2
   get the rate 3, then the base step (slot 4, the interface base step) runs. The job counter jobs[2] takes the dword at
   +0xC8 and the frame count words180[2] - 1 (job 0 when the count is zero), then the building image (0x586370) with the object's
   tribe nibble, its word +0x0C as the job, flags 1 and the jobs table. */
void game::roles::buildings::CDarkMushroomFarmRole::Slot5(game::simulation::ObjectBase *obj, uintptr_t *out)
{
    for (int k = 0; k < 3; ++k)
        soundSlots[k].rate = 3;

    void **vt = *reinterpret_cast<void ***>(this);
    ((void (CC_THISCALL *)(void *, void *))vt[4])(this, obj);

    if (words180[2] != 0) {
        jobs[2].job = *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0xC8);
        jobs[2].counter = static_cast<uint32_t>(words180[2] - 1);
    } else {
        jobs[2].job = 0;
    }
    GetBuildingImage(DARK_MUSHROOM_GFX(), out, obj->byte20 & 0xF, obj->word0C, 1, &jobs[0]);
}

/* 0x42DD70 (thiscall, one argument: the object; ret 4): virtual slot 6. The base helper 0x42A160 runs on the role with
   the object; the flag byte +0x04 is set; the graphics job count 0x586140 (the object's tribe nibble, the dword at +0xC8)
   goes to framesResult; the seven dwords words180 are cleared; then 0x470C70 runs on the object with 1. The helpers are
   not rebuilt; they are called by address. */
void game::roles::buildings::CDarkMushroomFarmRole::Slot6(game::simulation::ObjectBase *obj)
{
    ((void (CC_THISCALL *)(void *, void *))0x0042A160)(this, obj);
    active = 1;
    const uint32_t kind = obj->byte20 & 0xFu;
    const uint32_t job = *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0xC8);
    framesResult = static_cast<int32_t>(((uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t))0x00586140)(DARK_MUSHROOM_GFX(), kind, job));
    for (int i = 0; i < 7; ++i)
        words180[i] = 0;
    ((void (CC_THISCALL *)(void *, uint32_t))0x00470C70)(obj, 1u);
}

/* file-local calls of the helpers (not rebuilt; called by address) */
typedef void (CC_THISCALL *MushroomObjVoidFn)(void *self, void *obj);
typedef uint8_t (CC_THISCALL *MushroomObjBoolFn)(void *self, void *obj);

static uint8_t MushroomHelper330(void *self, void *obj)  /* 0x42E330, one argument, returns al */
{
    return ((MushroomObjBoolFn)0x0042E330)(self, obj);
}

static void MushroomHelper670(void *self, void *obj)  /* 0x42E670, one argument */
{
    ((MushroomObjVoidFn)0x0042E670)(self, obj);
}

static uint8_t MushroomHelperDE10(void *self, void *obj)  /* 0x42DE10, one argument, returns al */
{
    return ((MushroomObjBoolFn)0x0042DE10)(self, obj);
}

static uint8_t MushroomHelperE1A0(void *self, void *obj)  /* 0x42E1A0, one argument, returns al */
{
    return ((MushroomObjBoolFn)0x0042E1A0)(self, obj);
}

/* the frame clock: the dword at +0x20 of the object at the global 0xA32A04 */
static uint32_t MushroomTick()
{
    return *reinterpret_cast<uint32_t *>(*reinterpret_cast<uint8_t **>(0x00A32A04u) + 0x20);
}

/* 0x470C70: the object's update with one value (thiscall on the object, ret 4) */
static void MushroomExec(void *obj, int32_t value)
{
    ((void (CC_THISCALL *)(void *, int32_t))0x00470C70)(obj, value);
}

/* 0x586140: the graphics count of a kind and a job (thiscall on the graphics manager, ret 0xC) */
static uint32_t MushroomGfxCount(uint32_t kind, uint32_t job)
{
    return ((uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t))0x00586140)(DARK_MUSHROOM_GFX(), kind, job);
}

/* 0x42DE70 (thiscall, one argument: the object; ret 4): virtual slot 3. First, when the object's flag 0x200 is set, the
   virtual slot 22 runs with (the object, 1). Then the state byte active selects the state:
     1: when 0x42DE10 is true, 0x470C70 gets 0x1F. Otherwise the manager's slot 0 gives a value for the object's id; when it
        is above zero, active becomes 3 and 0x470C70 gets 1, else 0x470C70 gets 0x1F.
     3: 0x42E670 runs first. When byte1D is set and the frame counter words180[2] is below framesResult, 0x42E330 and 0x42DE10
        must both allow the send (otherwise the counter is left alone); when it is not below, the counter is cleared and the
        send flag is 1. The send calls the target's slot 16 (with -1) and the manager's slot 1 (the target id, the flag), then
        active becomes 1, the target id 0, byte1D 0 and 0x470C70 gets 1. Otherwise, when the counter equals framesResult, or
        words180[5] + 0x118 is not below the tick, or 0x42E1A0 is false, 0x470C70 gets 1. Else the timer words180[5] takes
        the tick, active becomes 4, sound slot 0 is activated with limit = the graphics count (kind, its pad04 dword), and
        0x470C70 gets the limit.
     4: when byte1D is set, 0x42E330 runs. When the tick is below words180[6], 0x470C70 gets the graphics count. Otherwise
        0x42E670 runs, sound slot 0 is deactivated, slot 1 is activated, active becomes 5, and 0x470C70 gets (limit - 1).
     5: when byte1D is set, 0x42E330 runs; then 0x42E670; sound slot 1 is deactivated, words180[2] increases, active becomes 3,
        and 0x470C70 gets 1.
   Any other state logs the unknown update (0x4F69B0). The helpers are not rebuilt; they are called by address. */
void game::roles::buildings::CDarkMushroomFarmRole::Slot3(game::simulation::ObjectBase *obj)
{
    if (obj->field14 & 0x200) {
        void **vt = *reinterpret_cast<void ***>(this);
        ((void (CC_THISCALL *)(void *, void *, int))vt[22])(this, obj, 1);
    }

    switch (active) {
    case 1: {
        if (MushroomHelperDE10(this, obj)) {
            MushroomExec(obj, 0x1F);
            return;
        }
        void *mgr = *reinterpret_cast<void **>(0x0064F0C0u);
        void **mvt = *reinterpret_cast<void ***>(mgr);
        const int32_t r = ((int32_t (CC_THISCALL *)(void *, uint32_t))mvt[0])(mgr, obj->id);
        if (r > 0) {
            active = 3;
            MushroomExec(obj, 1);
        } else {
            MushroomExec(obj, 0x1F);
        }
        return;
    }
    case 3: {
        const uint32_t ticks = MushroomTick();
        MushroomHelper670(this, obj);
        if (byte1D != 0) {
            uint8_t flag = 0;
            bool send = true;
            if (static_cast<int32_t>(words180[2]) < framesResult) {
                if (MushroomHelper330(this, obj) != 0 || MushroomHelperDE10(this, obj) == 0)
                    send = false;
            } else {
                words180[2] = 0;
                flag = 1;
            }
            if (send) {
                const uint16_t tid = targetId;
                void *table = *reinterpret_cast<void **>(0x00738A4Cu + 4u * tid);
                uint8_t *sub = *reinterpret_cast<uint8_t **>(reinterpret_cast<uint8_t *>(table) + 0x64);
                void **svt = *reinterpret_cast<void ***>(sub);
                ((void (CC_THISCALL *)(void *, void *, int))svt[16])(sub, table, -1);
                void *mgr = *reinterpret_cast<void **>(0x0064F0C0u);
                void **mvt = *reinterpret_cast<void ***>(mgr);
                ((void (CC_THISCALL *)(void *, uint32_t, uint32_t))mvt[1])(mgr, tid, flag);
                active = 1;
                targetId = 0;
                byte1D = 0;
                MushroomExec(obj, 1);
                return;
            }
        }
        if (static_cast<int32_t>(words180[2]) == framesResult) {
            MushroomExec(obj, 1);
            return;
        }
        if (words180[5] + 0x118 >= static_cast<int32_t>(ticks)) {
            MushroomExec(obj, 1);
            return;
        }
        if (MushroomHelperE1A0(this, obj) == 0) {
            MushroomExec(obj, 1);
            return;
        }
        words180[5] = static_cast<int32_t>(ticks);
        active = 4;
        soundSlots[0].active = 1;
        const uint32_t job = *reinterpret_cast<uint32_t *>(soundSlots[0].pad04);
        const uint32_t kind = obj->byte20 & 0xFu;
        const uint8_t limit = static_cast<uint8_t>(MushroomGfxCount(kind, job));
        soundSlots[0].limit = limit;
        soundSlots[0].counter = 0;
        soundSlots[0].base = 0;
        soundSlots[0].rate = 0;
        jobs[0].counter = 0;
        MushroomExec(obj, limit);
        return;
    }
    case 4: {
        if (byte1D != 0)
            MushroomHelper330(this, obj);
        const uint32_t ticks = MushroomTick();
        if (ticks < static_cast<uint32_t>(words180[6])) {
            const uint32_t kind = obj->byte20 & 0xFu;
            const uint32_t job = *reinterpret_cast<uint32_t *>(soundSlots[0].pad04);
            MushroomExec(obj, static_cast<int32_t>(MushroomGfxCount(kind, job)));
            return;
        }
        MushroomHelper670(this, obj);
        const uint32_t job = *reinterpret_cast<uint32_t *>(soundSlots[1].pad04);
        soundSlots[0].active = 0;
        soundSlots[1].active = 1;
        active = 5;
        const uint32_t kind = obj->byte20 & 0xFu;
        const uint8_t limit = static_cast<uint8_t>(MushroomGfxCount(kind, job));
        soundSlots[1].limit = limit;
        soundSlots[1].counter = 0;
        soundSlots[1].base = 0;
        soundSlots[1].rate = 0;
        jobs[1].counter = 0;
        MushroomExec(obj, static_cast<int32_t>(limit) - 1);
        return;
    }
    case 5: {
        if (byte1D != 0)
            MushroomHelper330(this, obj);
        MushroomHelper670(this, obj);
        soundSlots[1].active = 0;
        words180[2] = words180[2] + 1;
        active = 3;
        MushroomExec(obj, 1);
        return;
    }
    default:
        /* 0x4F69B0 (cdecl, one format argument): the log line of the unknown state */
        ((void (CC_CDECL *)(const char *))0x004F69B0)(reinterpret_cast<const char *>(0x00628A24u));
        return;
    }
}

/* 0x42DD10 (thiscall, one argument: the object; ret 4): virtual slot 7. See the header. The fields at +0x178 (the table
   entry pointer) and +0x17C (the frames result) are named (tableEntry, framesResult) and written by name; the dword at +0xC8 (read
   here) is not named. The object is not null-checked, as in the original. */
void game::roles::buildings::CDarkMushroomFarmRole::SetFrameTable(game::simulation::ObjectBase &source)
{
    const uint32_t kind = source.byte20 & 0xFu;
    const uint32_t index = kind * 83u + static_cast<uint32_t>(source.word0C);
    const uint32_t tableEntry = 0x0068CFB0u + index * 848u;
    uint8_t *raw = reinterpret_cast<uint8_t *>(this);
    *reinterpret_cast<uint32_t *>(raw + 0x178) = tableEntry;
    const uint32_t job = *reinterpret_cast<uint32_t *>(raw + 0xC8);
    resources::CGfxManager *gfx = GAME_VAR(resources::CGfxManager *, 0x00A32A1C);
    const unsigned frames = S4R_GfxBuildingFrames(gfx, static_cast<int>(kind), job);
    *reinterpret_cast<uint32_t *>(raw + 0x17C) = frames;
}

CC_THISCALL void S4R_CDarkMushroomFarmRole_SetFrameTable(game::roles::buildings::CDarkMushroomFarmRole *self, game::simulation::ObjectBase *source)
{
    self->SetFrameTable(*source);
    S4R_NO_TAIL_JUMP();
}
