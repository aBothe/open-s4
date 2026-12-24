/* CDarkMushroomFarmRole.cpp - CDarkMushroomFarmRole (CDarkMushroomFarmRole.hpp): 0x425A10 (slot 2, the scalar deleting
   destructor), 0x425A30 (its body), 0x4259E0 (slot 0), 0x4259F0 (slot 10), 0x4259A0 (slot 13), 0x4259B0 (slot 14),
   0x4259C0 (slot 17), 0x42DDE0 (slot 19), 0x42E720 (slot 11), 0x42E190 (slot 22), 0x425A00 (slot 23), 0x4259D0 (slot 28), 0x42DC00 (slot 1, the dump), 0x42DD10 (slot 7, SetFrameTable), 0x42E120 (slot 5), 0x42DD70 (slot 6), and the slot 3 helper 0x42E330.
   Not rebuilt: see the header. */
#include "game/CGameClock.hpp"
#include "game/CGameType.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/map/MapCell.hpp"
#include "game/map/TileRecord.hpp"
#include "game/CellOffsetTable.hpp"
#include "game/roles/SettlerTypeEntry.hpp"
#include "s4.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/GoalFinder.hpp"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CDarkMushroomFarmRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"
#include "resources/CGfxManager.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/CSettler.hpp"
#include "game/states/CStateGame.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/map/Landscape.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/simulation/CLogic.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* game globals and original functions */
#define DARK_MUSHROOM_SLOT28_VALUE 0x14                                    /* the value of slot 28 */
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
    return CDarkMushroomFarmRole::GlobalTypeId();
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
    CObjectList::Instance()[id]->RemoveFlag(ObjectFlags::Visible);
    byte1D = 1;
    return false;
}

/* 0x42E720 (thiscall, no arguments; ret 0; returns true): virtual slot 11. The owner's object is the table entry ownerId; the
   byte25 of the building, when above zero, selects the record at 0x7D1BD8 + 0x90 * byte, whose first dword is
   incremented. No null check on the table entry, as the original. */
bool CDarkMushroomFarmRole::CountOwnerRecord()
{
    game::simulation::CBuilding *owner = static_cast<game::simulation::CBuilding *>(CObjectList::Instance()[ownerId]);
    uint8_t count = owner->byte25;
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

CC_THISCALL void S4R_CDarkMushroomFarmRole_StepAndDraw(game::roles::buildings::CDarkMushroomFarmRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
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
void game::roles::buildings::CDarkMushroomFarmRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    for (int k = 0; k < 3; ++k)
        soundSlots[k].rate = 3;

    RunBaseStep(building);

    if (words180[2] != 0) {
        jobs[2].job = soundSlots[2].job;
        jobs[2].counter = static_cast<uint32_t>(words180[2] - 1);
    } else {
        jobs[2].job = 0;
    }
    StoreBuildingImage(building, record, building.type);
}

/* 0x42DD70 (thiscall, one argument: the object; ret 4): virtual slot 6. The base helper 0x42A160 runs on the role with
   the object; the flag byte +0x04 is set; the graphics job count 0x586140 (the object's tribe nibble, the dword at +0xC8)
   goes to framesResult; the seven dwords words180 are cleared; then 0x470C70 runs on the object with 1. The helpers are
   not rebuilt; they are called by address. */
void game::roles::buildings::CDarkMushroomFarmRole::Slot6(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);                                      /* 0x42A160 */
    active = 1;
    const game::RaceKind kind = obj->Race();
    const uint32_t job = soundSlots[2].job;
    framesResult = static_cast<int32_t>(S4R_GfxBuildingFrames(resources::CGfxManager::Current(), static_cast<int>(kind), job));
    for (int i = 0; i < 7; ++i)
        words180[i] = 0;
    obj->RegisterForLogicUpdate(1);
}

/* the frame clock: the dword at +0x20 of the object at the global 0xA32A04 */
static uint32_t MushroomTick()
{
    return static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
}

/* 0x470C70: the object's update with one value (thiscall on the object, ret 4) */
static void MushroomExec(void *obj, int32_t value)
{
    S4R_ObjectBase_RegisterForLogicUpdate(static_cast<game::simulation::ObjectBase *>(obj), value);
}

/* 0x586140: the graphics count of a kind and a job (thiscall on the graphics manager, ret 0xC) */
static uint32_t MushroomGfxCount(game::RaceKind kind, uint32_t job)
{
    return S4R_GfxBuildingFrames(resources::CGfxManager::Current(), static_cast<int>(kind), job);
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
        the tick, active becomes 4, sound slot 0 is activated with limit = the graphics count (kind, its job dword), and
        0x470C70 gets the limit.
     4: when byte1D is set, 0x42E330 runs. When the tick is below words180[6], 0x470C70 gets the graphics count. Otherwise
        0x42E670 runs, sound slot 0 is deactivated, slot 1 is activated, active becomes 5, and 0x470C70 gets (limit - 1).
     5: when byte1D is set, 0x42E330 runs; then 0x42E670; sound slot 1 is deactivated, words180[2] increases, active becomes 3,
        and 0x470C70 gets 1.
   Any other state logs the unknown update (0x4F69B0). The helpers are rebuilt. */
void game::roles::buildings::CDarkMushroomFarmRole::Slot3(game::simulation::ObjectBase *obj)
{
    if (obj->HasFlag(ObjectFlags::Selected)) {
        void **vt = *reinterpret_cast<void ***>(this);
        ((void (CC_THISCALL *)(void *, void *, int))vt[22])(this, obj, 1);
    }

    switch (active) {
    case 1: {
        if (FlagGate(obj)) {
            MushroomExec(obj, 0x1F);
            return;
        }
        void *mgr = game::GoalFinder::Current();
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
        CounterEventSlot30(obj);
        if (byte1D != 0) {
            uint8_t flag = 0;
            bool send = true;
            if (static_cast<int32_t>(words180[2]) < framesResult) {
                if (SendTargetToPlant(obj) != 0 || FlagGate(obj) == false)
                    send = false;
            } else {
                words180[2] = 0;
                flag = 1;
            }
            if (send) {
                const uint16_t tid = targetId;
                game::simulation::CSettler *table = static_cast<game::simulation::CSettler *>(CObjectList::Instance()[tid]);
                void *sub = table->role;
                void **svt = *reinterpret_cast<void ***>(sub);
                ((void (CC_THISCALL *)(void *, void *, int))svt[16])(sub, table, -1);
                void *mgr = game::GoalFinder::Current();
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
        if (!SearchTargetCell(obj)) {
            MushroomExec(obj, 1);
            return;
        }
        words180[5] = static_cast<int32_t>(ticks);
        active = 4;
        soundSlots[0].active = 1;
        const uint32_t job = soundSlots[0].job;
        const game::RaceKind kind = obj->Race();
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
            SendTargetToPlant(obj);
        const uint32_t ticks = MushroomTick();
        if (ticks < static_cast<uint32_t>(words180[6])) {
            const game::RaceKind kind = obj->Race();
            const uint32_t job = soundSlots[0].job;
            MushroomExec(obj, static_cast<int32_t>(MushroomGfxCount(kind, job)));
            return;
        }
        CounterEventSlot30(obj);
        const uint32_t job = soundSlots[1].job;
        soundSlots[0].active = 0;
        soundSlots[1].active = 1;
        active = 5;
        const game::RaceKind kind = obj->Race();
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
            SendTargetToPlant(obj);
        CounterEventSlot30(obj);
        soundSlots[1].active = 0;
        words180[2] = words180[2] + 1;
        active = 3;
        MushroomExec(obj, 1);
        return;
    }
    default:
        /* 0x4F69B0 (cdecl, one format argument): the log line of the unknown state */
        S4R_Trace(reinterpret_cast<const char *>(0x00628A24u));
        return;
    }
}

/* 0x42DD10 (thiscall, one argument: the object; ret 4): virtual slot 7. See the header. The fields at +0x178 (the table
   entry pointer) and +0x17C (the frames result) are named (tableEntry, framesResult) and written by name; the dword at +0xC8 (read
   here) is not named. The object is not null-checked, as in the original. */
void game::roles::buildings::CDarkMushroomFarmRole::SetFrameTable(game::simulation::ObjectBase &source)
{
    const game::RaceKind kind = source.Race();
    const uint32_t index = static_cast<unsigned>(kind) * 83u + static_cast<uint32_t>(source.type);
    this->tableEntry = game::roles::buildings::BuildingTypeEntry(index);
    const uint32_t job = soundSlots[2].job;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    const unsigned frames = S4R_GfxBuildingFrames(gfx, static_cast<int>(kind), job);
    framesResult = static_cast<int32_t>(frames);
}

CC_THISCALL void S4R_CDarkMushroomFarmRole_SetFrameTable(game::roles::buildings::CDarkMushroomFarmRole *self, game::simulation::ObjectBase *source)
{
    self->SetFrameTable(*source);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CDarkMushroomFarmRole_FlagGate(game::roles::buildings::CDarkMushroomFarmRole *self, game::simulation::ObjectBase *obj)
{
    (void)self;
    const bool r = game::roles::buildings::CDarkMushroomFarmRole::FlagGate(obj);
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CDarkMushroomFarmRole_SearchTargetCell(game::roles::buildings::CDarkMushroomFarmRole *self, game::simulation::ObjectBase *obj)
{
    const bool r = self->SearchTargetCell(obj);
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CDarkMushroomFarmRole_CounterEventSlot30(game::roles::buildings::CDarkMushroomFarmRole *self, game::simulation::ObjectBase *obj)
{
    self->CounterEventSlot30(obj);
    S4R_NO_TAIL_JUMP();
}

/* 0x42DE10 (thiscall, one argument: the object; ret 4; the ecx is not read, so static): the flag gate. The six offsets at 0x681E20
   are added to the base pointer at 0x681CF0; the byte at base + offset + the footprint cell (CBuilding::FootprintCellIndex, 0x4202B0)
   must not have the masked value 4 (byte & 5). Otherwise the result is the inverse of bit 2 of the byte at base + the cell of the
   point +0x4C (CBuilding::CellOfPoint4C, 0x420290). */
bool game::roles::buildings::CDarkMushroomFarmRole::FlagGate(game::simulation::ObjectBase *obj)
{
    game::simulation::CBuilding *building = static_cast<game::simulation::CBuilding *>(obj);
    const uint32_t cell = building->FootprintCellIndex();
    const uint8_t *base = game::map::Landscape::Get().CellFlags();
    const int *offsets = game::movement::WalkTables::NearOffsets();
    for (int k = 0; k < 6; ++k) {
        const uint8_t *entry = base + offsets[k];
        if ((entry[cell] & 5) == 4)
            return false;
    }
    const int32_t cell2 = building->CellOfPoint4C();
    const uint8_t value = base[cell2];
    return (((~static_cast<int32_t>(value)) >> 2) & 1) != 0;
}

/* 0x42E1A0 (thiscall, one argument: the object; ret 4; returns al). See the header. The EH frame of the original is not used here
   (the function has none). The callback is the cdecl function whose address is the first dword of the record at 0x72E154. */
bool game::roles::buildings::CDarkMushroomFarmRole::SearchTargetCell(game::simulation::ObjectBase *obj)
{
    const int32_t race = static_cast<int32_t>(obj->Race());
    const uint8_t *entry = static_cast<const uint8_t *>(tableEntry);
    const int32_t sb = static_cast<int8_t>(entry[0x1DE]);
    const uint32_t typeIndex = static_cast<uint32_t>(sb + 70 * race);
    const uint32_t callbackAddr = *reinterpret_cast<const uint32_t *>(game::roles::SettlerTypeEntry::At(typeIndex).Record());
    if (callbackAddr == 0)
        return false;

    const uint32_t limitRow = *reinterpret_cast<const uint32_t *>(entry + 0x1EC);
    const int32_t limit = *reinterpret_cast<const uint16_t *>(static_cast<uintptr_t>(0x0066E5BEu) + 4u * limitRow);
    const uint32_t bound = static_cast<uint32_t>(game::map::Landscape::Get().Size());

    const uint32_t packedPos = static_cast<uint32_t>(static_cast<const game::simulation::CBuilding *>(obj)->point50);
    const int32_t x = static_cast<int32_t>(packedPos & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packedPos) >> 16;

    const int32_t end = words180[3] + 1 + words180[0];
    if (words180[0] >= end)
        return false;

    for (;;) {
        const int32_t i = words180[0];
        const int32_t dx = *reinterpret_cast<const int8_t *>(static_cast<uintptr_t>(0x0066E6ECu) + 4 * i);
        const int32_t dy = *reinterpret_cast<const int8_t *>(static_cast<uintptr_t>(0x0066E6EDu) + 4 * i);
        const int32_t xx = x + dx;
        const int32_t yy = y + dy;
        if (static_cast<uint32_t>(xx) < bound && static_cast<uint32_t>(yy) < bound) {
            const int32_t answer = ((int32_t(CC_CDECL *)(int32_t, int32_t, int32_t))callbackAddr)(xx, yy, 0);
            if (answer != 0) {
                const int32_t next = words180[0] + 1;
                words180[0] = next > limit ? 0 : next;
                const uint32_t packed = (static_cast<uint32_t>(yy) << 16) + static_cast<uint32_t>(xx);
                const uint32_t tick = MushroomTick();
                void *outer = static_cast<void *>(game::simulation::CLogic::Current());
                void *mgr = *reinterpret_cast<void **>(static_cast<uint8_t *>(outer) + 0x24);
                const uint32_t objWord18 = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(obj) + 0x18);
                void **mvt = *reinterpret_cast<void ***>(mgr);
                const uint32_t result = ((uint32_t(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))mvt[7])(mgr, packed, objWord18, 0u);
                words180[6] = static_cast<int32_t>(result + tick);
                return true;
            }
        }
        const int32_t next = words180[0] + 1;
        words180[0] = next;
        if (next > limit) {
            words180[0] = 0;
            return false;
        }
        if (next >= end)
            return false;
    }
}

/* 0x42E670 (thiscall, one argument: the object; ret 4). See the header. Only the normal path is ported. */
void game::roles::buildings::CDarkMushroomFarmRole::CounterEventSlot30(game::simulation::ObjectBase *obj)
{
    const int32_t next = words180[4] + 1;
    words180[4] = next;
    if (next <= 7)
        return;
    words180[4] = 0;

    /* the argument block of the original: a wrapper whose first dword is the vtable 0x5C5318, then the CEntityEvent (event 5,
       type 0, the data words zero) at +4; the virtual slot 30 gets the event first, then the wrapper */
    struct EventArg {
        void *wrapperVtbl;
        game::tasks::CEntityEvent event;
    };
    EventArg arg = {reinterpret_cast<void *>(0x005C5318u), {reinterpret_cast<void *>(0x005C2524u), 5, 0, 0, 0, 0}};
    void **vt = *reinterpret_cast<void ***>(obj);
    ((void(CC_THISCALL *)(void *, void *, void *))vt[30])(obj, &arg.event, &arg);
}

/* 0x42DB10 (thiscall, one argument: the stream; ret 4; returns this): the load constructor (see CDarkMushroomFarmRole.hpp). The
   base load IBuildingRole::LoadFromStream runs first; its unwind action is IBuildingRole::SetVtableOnly (0x41D840). */
game::roles::buildings::CDarkMushroomFarmRole *game::roles::buildings::CDarkMushroomFarmRole::ConstructForLoad(msvc6::IStream &stream)
{
    LoadFromStream(stream);

    msvc6::UnwindGuard onThrow([this] { IBuildingRole::SetVtableOnly(); });
    vtable = reinterpret_cast<void *>(0x005C4908u);

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    for (int32_t &word : words180)
        stream >> (&word);
    onThrow.Dismiss();
    return this;
}

game::roles::buildings::CDarkMushroomFarmRole *CC_THISCALL S4R_CDarkMushroomFarmRole_ConstructForLoad(game::roles::buildings::CDarkMushroomFarmRole *self, void *stream)
{
    game::roles::buildings::CDarkMushroomFarmRole *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

/* 0x42E330 (thiscall, ret 4; returns al). See the header. The event of the original is not destroyed (its destructor does
   nothing but store the vtable), so its EH frame is not reproduced. */
bool game::roles::buildings::CDarkMushroomFarmRole::SendTargetToPlant(game::simulation::ObjectBase *obj)
{
    game::simulation::CBuilding *const building = static_cast<game::simulation::CBuilding *>(obj);
    const uint32_t packedPos = static_cast<uint32_t>(building->point50);
    const int32_t x = static_cast<int32_t>(packedPos & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packedPos) >> 16;
    game::simulation::ObjectBase *const settler = CObjectList::Instance()[targetId];
    game::roles::SettlerTypeEntry &entry =
        game::roles::SettlerTypeEntry::At(settler->type + 70u * static_cast<unsigned>(settler->Race()));
    const game::roles::SettlerTypeEntry::PlantCellFn accepts = entry.PlantCellTest();
    if (accepts == nullptr)
        return false;

    const int32_t end = words180[1] + 10;
    if (words180[1] >= end)
        return false;

    for (;;) {
        if ((game::CGameType::Current()->NextRandom() & 0xFFFF0000u) >= 0x40000000u) {
            const int32_t step = words180[1];
            const int32_t xx = x + game::CellOffsetTable::Steps()[4 * step - 1];
            const int32_t yy = y + game::CellOffsetTable::Steps()[4 * step];
            const game::map::Landscape landscape = game::map::Landscape::Get();
            const uint32_t width = static_cast<uint32_t>(landscape.Size());
            bool found = false;
            if (static_cast<uint32_t>(yy) < width && static_cast<uint32_t>(xx) < width) {
                const uint16_t *tiles = landscape.TileIds();
                if (game::map::TileRecord::At(tiles[width * y + x]).Sector()
                    == game::map::TileRecord::At(tiles[width * yy + xx]).Sector()) {
                    found = accepts(xx - entry.RecordOffsetX(), yy - entry.RecordOffsetY(), 0) != 0;
                }
            }

            const int32_t next = words180[1] + 1;
            words180[1] = next;
            const bool wrapped = next > game::CellOffsetTable::LastStepOfRing(PlantRingRadius());
            if (found) {
                if (wrapped)
                    words180[1] = 0;
                field10 = static_cast<int32_t>((static_cast<uint32_t>(yy) << 16) + static_cast<uint32_t>(xx));
                break;
            }
            if (wrapped) {
                words180[1] = 0;
                return false;
            }
        }
        if (words180[1] >= end)
            return false;
    }

    const int32_t x3 = static_cast<int32_t>(static_cast<uint32_t>(field10) & 0xFFFFu) - entry.RecordOffsetX();
    const int32_t y3 = (field10 >> 16) - entry.RecordOffsetY();
    const uint32_t kind = static_cast<uint32_t>(
        game::map::Landscape::Get().Cells()[game::map::Landscape::Get().Size() * y3 + x3].kind);
    game::simulation::CDecoObjects &decos = game::simulation::CDecoObjects::Instance();
    const uint32_t code = game::simulation::CDecoObjects::ChooseCode(
        entry.pileSlotArg, static_cast<uint32_t>(settler->Race()), kind);
    decos.MarkKindCells(x3, y3, code, 0);

    settler->pos = game::map::MapPosition(building->point48);
    const uint16_t settlerId = targetId;
    game::map::Landscape::Get().CellWords()[building->FootprintCellIndex()] = settlerId;
    settler->AddFlag(ObjectFlags::Visible);

    game::tasks::CEntityEvent event = {ENTITY_EVENT_VTBL, 6, 0, 0,
                                       static_cast<int>(code), field10};
    CObjectList::Instance()[targetId]->CallPostEvent(&event);
    byte1D = 0;
    return true;
}

uint8_t CC_THISCALL S4R_CDarkMushroomFarmRole_SendTargetToPlant(game::roles::buildings::CDarkMushroomFarmRole *self, game::simulation::ObjectBase *obj)
{
    const uint8_t result = self->SendTargetToPlant(obj);
    S4R_NO_TAIL_JUMP();
    return result;
}
