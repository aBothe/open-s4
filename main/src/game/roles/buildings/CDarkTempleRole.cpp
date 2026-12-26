/* CDarkTempleRole.cpp - CDarkTempleRole (CDarkTempleRole.hpp): 0x42E900 (TypeId), 0x42E8F0 (Kind), 0x42E940 (ScalarDeleting),
   0x42E960 (Destruct, the body of the scalar deleting destructor), 0x42EC30 (SetTypeEntry, slot 7), 0x42E910 and 0x42E920
   (slots 10 and 11), 0x42E8B0 and 0x42E8C0 (slots 13 and 14), 0x42E8D0 (slot 17), 0x42E8E0 and 0x42E930 (slots 22 and 23).
   0x42EAF0 (Dump, slot 1).
   Also rebuilt: slot 5 (0x42F540, the base step and the building image; see StepAndDraw) and slot 6 (0x42EC90; see Slot6).
   Also rebuilt: slot 3 (0x42ED30; see Slot3) and slot 19 (0x42F440; see Slot19).
   Not rebuilt (original code): the constructor 0x42E7F0 and the stream constructor 0x42E9A0 (the istream reads),
   Rebuilt: 0x42EEE0 (ChooseAndSpendCounter), 0x42F630 (SearchPlayerKind35) and 0x42F650 (NotifyOwnerSettlers).
   Not rebuilt (original code): the constructor 0x42E7F0 and the stream constructor 0x42E9A0 (the istream reads),
   and the callee 0x42A660 (called by its address).
   Also rebuilt: 0x42EFF0 (CurseEnemies) and 0x42F360 (SpawnCurseSparks). */
#include "game/map/TileRecord.hpp"
#include "game/CellOffsetTable.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/ai/AIMaskTables.hpp"
#include "s4.h"
#include "game/GoalFinder.hpp"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CDarkTempleRole.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/statistics/PlayerCounterRecord.hpp"
#include "game/ai/CAIMain.hpp"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "util/DwordVector.hpp"
#include "resources/CGfxManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/states/CStateGame.hpp"
#include "game/CGameType.hpp"
#include "game/CPlayerManager.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/simulation/CLogic.hpp"

/* game globals and original functions */
#define DARK_KIND           0x12                        /* the kind number (slot 28), a guess */

using game::simulation::CObjectList;

namespace game {
namespace roles {
namespace buildings {

/* 0x42E900 (thiscall, no arguments; ret 0) */
int CDarkTempleRole::TypeId()
{
    return CDarkTempleRole::GlobalTypeId();
}

/* 0x42E8F0 (thiscall, no arguments; ret 0) */
int CDarkTempleRole::Kind()
{
    return DARK_KIND;
}

/* 0x42E960 (thiscall, no arguments; ret 0): the destructor body */
void CDarkTempleRole::Destruct()
{
    CALL_OPERATOR_DELETE(itemsBegin);
    itemsBegin = nullptr;
    itemsEnd = nullptr;
    itemsCap = nullptr;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x42E940 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CDarkTempleRole *CDarkTempleRole::ScalarDeleting(unsigned flags)
{
    CDarkTempleRole *self = this;
    self->Destruct();
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(self);
    return self;
}

/* 0x42EAF0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump is IBuildingRole::Dump (0x429070,
   rebuilt); then " 1 ", the six counters (+0x180), the fields +0x198, +0x19C and +0x1A0, the count of the int vector at +0x1A8
   (unsigned, (end - begin) / 4; 0 when the vector is null) and each of its ints. */
void CDarkTempleRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    for (int i = 0; i < 6; i++)
        s << (char)(' ') << (int)counters[i] << (char)(' ');
    s << (char)(' ') << (int)field198 << (char)(' ');
    s << (char)(' ') << (int)field19C << (char)(' ');
    s << (char)(' ') << (int)field1A0 << (char)(' ');
    unsigned count = itemsBegin ? (unsigned)(itemsEnd - itemsBegin) : 0u;
    s << (char)(' ') << count << (char)(' ');
    for (unsigned i = 0; i < count; i++)
        s << (char)(' ') << (int)itemsBegin[i] << (char)(' ');
}

/* 0x42F540 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. The base step (slot 4) on the
   object, then the building image (0x586370, the job counters at +0x4C) with the object's tribe nibble (byte +0x20 & 0xF),
   its word +0x0C and the value 1. */
void game::roles::buildings::CDarkTempleRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    DrawBuilding(building, record);
}

/* 0x42EC30 (thiscall, one argument: the building; ret 4): virtual slot 7. The index t = 83 * (playerAndRace & 0xF) + word0C; the entry is
   0x68CFB0 + 848 * t. The key is (the high word of point48 as a signed value << 16) + the low word + 0x10001. */
void CDarkTempleRole::SetTypeEntry(game::simulation::CBuilding *building)
{
    const game::RaceKind low = building->Race();
    uint32_t index = static_cast<unsigned>(low) * 83u + building->type;
    typeEntry = BuildingTypeEntry(index);

    uint32_t point = static_cast<uint32_t>(building->point48);
    uint32_t high = static_cast<uint32_t>(static_cast<int32_t>(point) >> 16) << 16;
    typeKey = high + (point & 0xFFFF) + 0x10001u;
}

/* 0x42E910 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CDarkTempleRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x42E920 (thiscall, no arguments; ret 0): virtual slot 11 */
bool CDarkTempleRole::ReturnTrueSlot11()
{
    return true;
}

/* 0x42E8B0 (thiscall, one argument; ret 4): virtual slot 13 */
bool CDarkTempleRole::ReturnFalseSlot13(int unused)
{
    (void)unused;
    return false;
}

/* 0x42E8C0 (thiscall, one argument; ret 4): virtual slot 14 */
bool CDarkTempleRole::ReturnFalseSlot14(int unused)
{
    (void)unused;
    return false;
}

/* 0x42E8D0 (thiscall, one argument; ret 4): virtual slot 17, empty */
void CDarkTempleRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x42E8E0 (thiscall, two arguments; ret 8): virtual slot 22, empty */
void CDarkTempleRole::NoOpSlot22(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x42E930 (thiscall, two arguments; ret 8): virtual slot 23, empty */
void CDarkTempleRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

}
}
}

bool CC_STDCALL S4R_CDarkTempleRole_IsPlaceable(uint32_t x, uint32_t y, uint32_t owner)
{
    bool result = game::roles::buildings::CDarkTempleRole::IsPlaceable(x, y, owner);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_STDCALL S4R_CDarkTempleRole_FindPlaceNear(uint32_t *x, uint32_t *y, uint32_t key, uint32_t mask)
{
    bool result = game::roles::buildings::CDarkTempleRole::FindPlaceNear(x, y, key, mask);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL int S4R_CDarkTempleRole_TypeId(game::roles::buildings::CDarkTempleRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CDarkTempleRole_Kind(game::roles::buildings::CDarkTempleRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CDarkTempleRole *S4R_CDarkTempleRole_ScalarDeleting(game::roles::buildings::CDarkTempleRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CDarkTempleRole_Dump(game::roles::buildings::CDarkTempleRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkTempleRole_Destruct(game::roles::buildings::CDarkTempleRole *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkTempleRole_SetTypeEntry(game::roles::buildings::CDarkTempleRole *self, game::simulation::CBuilding *building)
{
    self->SetTypeEntry(building);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CDarkTempleRole_ReturnTrueSlot10(game::roles::buildings::CDarkTempleRole *self)
{
    bool r = self->ReturnTrueSlot10();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CDarkTempleRole_ReturnTrueSlot11(game::roles::buildings::CDarkTempleRole *self)
{
    bool r = self->ReturnTrueSlot11();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CDarkTempleRole_ReturnFalseSlot13(game::roles::buildings::CDarkTempleRole *self, int unused)
{
    bool r = self->ReturnFalseSlot13(unused);
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CDarkTempleRole_ReturnFalseSlot14(game::roles::buildings::CDarkTempleRole *self, int unused)
{
    bool r = self->ReturnFalseSlot14(unused);
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CDarkTempleRole_NoOpSlot17(game::roles::buildings::CDarkTempleRole *self, int unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkTempleRole_NoOpSlot22(game::roles::buildings::CDarkTempleRole *self, int a, int b)
{
    self->NoOpSlot22(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkTempleRole_NoOpSlot23(game::roles::buildings::CDarkTempleRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    S4R_NO_TAIL_JUMP();
}

/* 0x42F360 (four arguments, ret 0x10; ecx is not read): see the header. The offsets come from the table at 0x66E6EC
   (two signed bytes per entry of 4), the range of entry indices from the two words at 0x66E5BC + tableIdx * 4. */
void game::roles::buildings::CDarkTempleRole::SpawnCurseSparks(int32_t count, int32_t x, int32_t y, uint32_t tableIdx)
{
    const uint32_t first = reinterpret_cast<const uint16_t *>(0x0066E5BC)[tableIdx * 2];
    const uint32_t range = reinterpret_cast<const uint16_t *>(0x0066E5BC)[tableIdx * 2 + 1] - first;
    int32_t n = count * 3;
    if (n > 0x28)
        n = 0x28;
    for (int32_t i = 0; i < n; ++i) {
        const uint32_t draw = game::CGameType::Current()->random.Step();
        const uint32_t idx = first + (draw >> 16) % range;
        const int8_t *entry = game::movement::WalkTables::Spiral() + idx * 4;
        void *effects = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(game::simulation::CLogic::Current()) + 0x24);
        ((void (CC_THISCALL *)(void *, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t))VFUNC(effects, 4))(
            effects, 0x4E, i % count == 0 ? 0x30 : 0, x + entry[0], y + entry[1], i * 2, 0, 0);
    }
}

/* 0x42EFF0 (thiscall, one argument: the temple object; ret 4): see the header. Steps, as the original:
   1. The player's number n of finished buildings of type 0x31 (CountOf mode 1); nothing when n <= 0. From n: the limit of
      cells examined (16 n^2, at most 0x4000), the hit chance in 1/65536 (25 n percent, at most all) and the radius table.
   2. One random draw gives the largest number of hits (8 to 15), then SpawnCurseSparks.
   3. The cells of the radius table around the door (+1, +2) are walked. Only visible land cells of the temple's eco sector
      with an enemy settler (kind 1 or 4) on them count. */
void game::roles::buildings::CDarkTempleRole::CurseEnemies(game::simulation::ObjectBase *obj)
{
    const int32_t localPlayer = game::CPlayerManager::LocalPlayer();
    const uint32_t pos = *reinterpret_cast<const uint32_t *>(&obj->pos);
    const int32_t x = static_cast<int32_t>(pos & 0xFFFFu) + 1;
    const int32_t y = (static_cast<int32_t>(pos) >> 16) + 2;
    const uint32_t player = obj->Player();
    const int32_t n = game::buildings::CBuildingLists::Instance().CountOf(static_cast<int>(player), 0x31, 1);
    if (n <= 0)
        return;
    const int32_t limit = n < 4 ? n * n * 16 : 0x4000;
    const uint32_t chance = n < 4 ? (static_cast<uint32_t>(n * 25) << 16) / 100u : 0x10000u;
    const uint32_t tableIdx = n < 4 ? static_cast<uint32_t>(n * 2 + 0x10) : 0x18u;

    const int32_t maxHits = static_cast<int32_t>((game::CGameType::Running().random.Step() >> 16) & 7u) + 8;
    const uint32_t templeCell = static_cast<uint32_t>(static_cast<game::simulation::CBuilding *>(obj)->CellOfPoint4C());
    const uint32_t sectorKey = game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[templeCell]).SectorKey();

    SpawnCurseSparks(n, x, y, 0x10);

    const uint32_t mask = game::ai::AIMaskTables::SearchMasks()[player];
    int32_t size = game::map::Landscape::Get().Size();
    const int32_t last = reinterpret_cast<const uint16_t *>(0x0066E5BC)[tableIdx * 2 + 1];
    int32_t i = 0;
    int32_t examined = 0;
    int32_t hits = 0;
    for (;;) {
        int32_t cx, cy;
        do {
            if (i > last)
                return;
            const int8_t *entry = game::movement::WalkTables::Spiral() + i * 4;
            cx = x + entry[0];
            cy = y + entry[1];
            ++i;
        } while (static_cast<uint32_t>(cx) >= static_cast<uint32_t>(size) ||
                 static_cast<uint32_t>(cy) >= static_cast<uint32_t>(size));

        const int32_t cell = cy * size + cx;
        if ((game::map::Landscape::Get().CellFlags()[cell] & 5) != 4)
            continue;
        const uint32_t id = game::map::Landscape::Get().CellWords()[cell];
        if (id == 0)
            continue;
        if (game::map::TileRecord::At(game::map::Landscape::Get().TerritoryIndex()[cell]).SectorKey() != sectorKey) {
            size = game::map::Landscape::Get().Size();
            continue;
        }
        game::simulation::ObjectBase *victim = CObjectList::Instance()[id];
        if (victim == nullptr || (*reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(victim) + 4) & 0x20000000u) != 0 ||
            (mask & static_cast<uint32_t>(static_cast<int32_t>(1u << victim->Player()) >> 1)) == 0) {
            size = game::map::Landscape::Get().Size();
            continue;
        }
        const uint8_t kind = *(reinterpret_cast<const uint8_t *>(victim) + 0x0A);
        if ((kind != 1 && kind != 4) || (*(reinterpret_cast<const uint8_t *>(victim) + 0x14) & 0x0F) == 0) {
            size = game::map::Landscape::Get().Size();
            continue;
        }

        const bool lucky = (game::CGameType::Running().random.Step() >> 16) < chance;
        const uint32_t distance = *(reinterpret_cast<const uint8_t *>(0x0066E6EE) + i * 4);
        bool strike = lucky;
        if (distance > 0x10) {
            ++hits;
            if (hits > maxHits)
                return;
            if (lucky)
                strike = (game::CGameType::Running().random.Step() >> 16) < 0x10000u - (distance << 13);
        }
        if (strike) {
            const int32_t variant = static_cast<int32_t>((game::CGameType::Running().random.Step() >> 16) & 0x0Fu);
            void *effects = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(game::simulation::CLogic::Current()) + 0x24);
            ((void (CC_THISCALL *)(void *, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t))VFUNC(effects, 4))(
                effects, 0x4E, 0x30, cx, cy, variant, 0, 0);
            void *second = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(game::simulation::CLogic::Current()) + 0x20);
            ((void (CC_THISCALL *)(void *, int32_t, int32_t, uint32_t, int32_t, int32_t))VFUNC(second, 3))(
                second, 2, variant + 6, id, 0xFF, 0);
            if (static_cast<int32_t>(victim->Player()) == localPlayer) {
                obj->AddFlag(game::simulation::ObjectFlags::Bit21);
                obj->AddFlag(game::simulation::ObjectFlags::Stunned);
            }
        }
        if (++examined >= limit)
            return;
        size = game::map::Landscape::Get().Size();
    }
}

/* 0x42ED30 (thiscall, one argument: the object; ret 4): virtual slot 3 (see the header) */
void game::roles::buildings::CDarkTempleRole::Slot3(game::simulation::ObjectBase *obj)
{
    if (obj->HasFlag(game::simulation::ObjectFlags::Stunned))
        obj->RemoveFlag(game::simulation::ObjectFlags::Stunned);
    else
        obj->RemoveFlag(game::simulation::ObjectFlags::Bit21);

    /* 0x42EEE0 (thiscall, one argument: the object; ret 4; rebuilt as ChooseAndSpendCounter; its eax is not read here) */
    ChooseAndSpendCounter(obj);

    if (itemsBegin != nullptr && itemsEnd - itemsBegin != 0) {
        game::simulation::ObjectBase *target = CObjectList::Instance()[static_cast<unsigned>(itemsEnd[-1])];
        target->pos = game::map::MapPosition(static_cast<int>(typeKey));
        game::map::Landscape::Get().CellWords()[typeKey] = targetId;
        target->AddFlag(game::simulation::ObjectFlags::Visible);
        const game::RaceKind kind = target->Race();
        const uint32_t type = target->type;
        const int result = game::roles::GoalTable::Lookup(game::roles::GoalTable::Current(), kind, type);
        /* the target's slot 28 gets the answer and the type (its arguments, the answer first) */
        target->CallSetGoal(result, type);
        itemsEnd -= 1;
    }

    CurseEnemies(obj);    /* 0x42EFF0 */
    /* 0x42F650 (stdcall-like: the object on the stack, ret 4; rebuilt as NotifyOwnerSettlers; its eax is not read here) */
    NotifyOwnerSettlers(obj);
    obj->RegisterForLogicUpdate(0x1F);
}

/* 0x42F440 (thiscall, two arguments: the object and an id; ret 8; returns true): virtual slot 19 (see the header) */
bool game::roles::buildings::CDarkTempleRole::Slot19(game::simulation::ObjectBase *obj, uint32_t id)
{
    game::simulation::ObjectBase *target = CObjectList::Instance()[id];
    const uint32_t type = target->type;
    if (type == 0x37) {
        field1A0 += 1;
        /* 0x42A660 (thiscall, two arguments: the object and the id; ret 8; not rebuilt) */
        game::simulation::CBuilding::RemoveIdFromObjects(static_cast<game::simulation::CBuilding *>(static_cast<void *>(obj)), id);
        target->RemoveFlag(game::simulation::ObjectFlags::Visible);
        static_cast<game::simulation::CMapObjectMgr *>(static_cast<void *>(game::simulation::CMapObjectMgr::Current()))->Kill(id, 0);
        return true;
    }
    if (type == 0x35) {
        game::ai::CAIMain *ai = game::ai::CAIMain::Current();
        ai->CallForwardPlayerRecordField(obj->Player());   /* the AI's slot 12 */
        game::simulation::CBuilding::RemoveIdFromObjects(static_cast<game::simulation::CBuilding *>(static_cast<void *>(obj)), id);
        target->RemoveFlag(game::simulation::ObjectFlags::Visible);
        static_cast<game::simulation::CMapObjectMgr *>(static_cast<void *>(game::simulation::CMapObjectMgr::Current()))->Kill(id, 0);
        return true;
    }
    if (type == 0x34) {
        target->RemoveFlag(game::simulation::ObjectFlags::Visible);
        const uint32_t cell = target->CellIndex();
        game::map::Landscape::Get().CellWords()[cell] = 0;
        target->pos = obj->pos;
        uint32_t value = target->id;
        /* util::DwordVector::InsertN (0x42F6E0; the vector object is at +0x1A4, its begin at +0x1A8; ret 0xC; not rebuilt):
           the value is inserted at the end, one time */
        S4R_DwordVector_InsertN_42F6E0(reinterpret_cast<util::DwordVector *>(&mode), reinterpret_cast<uint32_t *>(itemsEnd), 1, &value);
    }
    return true;
}

/* 0x42F580 (thiscall, two arguments: the index and the value; ret 8; void). Not virtual; called from the command dispatch
   (CNetInputProcessor::Process, command 0x13B7). The index must be 1 to 0x42 (signed compares; else nothing). The counter k
   is the byte of the table at 0x72C2E4 at the index; k 0 does nothing. The original writes the counter through its address
   (k * 4 + 0x180); the header's counters array is indexed the same way, so an index past 5 writes what the original writes.
   Flow: value 10000 and more: value -= 10000 and the counter is 0; then value -100 and less: counter 0, return; value 100 and
   more: counter 100, return; counter 100 and more: counter 100, return; else counter += value; below 0 it is 0; 100 and more
   it is 99. */
void game::roles::buildings::CDarkTempleRole::UpdateCounter(int32_t index, int32_t value)
{
    if (index <= 0 || index >= 0x43)
        return;
    const uint8_t k = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(0x0072C2E4u))[index];
    if (k == 0)
        return;
    int32_t &counter = counters[k];
    if (value >= 10000) {
        value -= 10000;
        counter = 0;
    }
    if (value <= -100) {
        counter = 0;
        return;
    }
    if (value >= 100) {
        counter = 100;
        return;
    }
    if (counter >= 100) {
        counter = 100;
        return;
    }
    counter += value;
    if (counter < 0) {
        counter = 0;
        return;
    }
    if (counter >= 100)
        counter = 99;
}

/* 0x42EEE0 (thiscall, one argument: the object; ret 4). The original's eax at each exit, as the code leaves it:
   (1) the player's counter (dword at 0x7D1B6C + 144 * player, xor kManaKey) when it is below 10 (its value);
   (2) else the timer flag: 1 when the tick (+0x20 of the global object at 0xA32A04) minus the role's +0x19C is above 30 and
       counters[1] is above 0, else 0; the scan of at most six indices from the role's +0x198 (indices 0 and 1 are skipped,
       a counter above 0 is chosen, the index moves on as (index + 1) % 6); when nothing is chosen and the flag is 0 the
       exit eax is the quotient of the last step, (index + 1) / 6;
   (3) the chosen index (the flag's 1 counts as an index when nothing is chosen): the table entry of 0x72C32C gives the value
       (its dword at +8) for 0x4B7800 (cdecl: player, value; it spends the value from the counter of the player). When it fails,
       +0x198 becomes the index and eax is 0x4B7800's eax (the whole value, not only al);
   (4) on success: counters[index] drops by one when it is below 100, 0x42EE30 (not rebuilt) runs with (player, the key at
       0x5C53F0 + 4 * index, 1), CStatistic::CountPlayerSlot (player, key), +0x19C takes the tick when index is 1, +0x198
       becomes (index + 1) % 6, and eax is (index + 1) / 6. */
uint32_t game::roles::buildings::CDarkTempleRole::ChooseAndSpendCounter(game::simulation::ObjectBase *obj)
{
    const uint32_t player = obj->Player();
    const uint32_t cnt = game::statistics::PlayerCounterRecord::Of(player).encodedMana04 ^ game::statistics::PlayerCounterRecord::kManaKey;
    int32_t count = static_cast<int32_t>(cnt);
    uint32_t eax = cnt;
    if (count < 10)
        return eax;

    /* the tick of the global object at 0xA32A04 (the dword at +0x20), read before the scan as the original does */
    const uint32_t tick = *reinterpret_cast<const uint32_t *>(static_cast<const uint8_t *>(static_cast<void *>(game::states::game::CStateGame::Current())) + 0x20);
    int32_t timer = 0;
    if (static_cast<int32_t>(tick - static_cast<uint32_t>(field19C)) > 0x1E && counters[1] > 0)
        timer = 1;

    int32_t index = field198;
    bool chosen = false;
    for (int step = 0; step < 6; ++step) {
        if (index != 0 && index != 1) {
            eax = static_cast<uint32_t>(counters[index]);
            if (static_cast<int32_t>(eax) > 0) {
                timer = index;
                chosen = true;
                break;
            }
        }
        eax = static_cast<uint32_t>((index + 1) / 6);
        index = (index + 1) % 6;
    }
    if (!chosen) {
        if (timer == 0)
            return eax;
    }

    /* the table of entries at 0x72C32C: the value at +8 of the entry of the timer's index */
    void *const entry = reinterpret_cast<void *const *>(0x0072C32Cu)[timer];
    const uint32_t value = *reinterpret_cast<const uint32_t *>(static_cast<const uint8_t *>(entry) + 8);
    /* eax is kept whole, as the original leaves it (the flag is its low byte) */
    eax = game::statistics::CStatistic::TrySubtractMana(player, value);
    if (static_cast<uint8_t>(eax) == 0) {
        field198 = timer;
        return eax;
    }

    if (counters[timer] < 100)
        counters[timer] -= 1;
    const uint32_t key = *reinterpret_cast<const uint32_t *>(0x005C53F0u + 4u * static_cast<uint32_t>(timer));
    PlaceSettler(player, key, 1);
    game::statistics::CStatistic::Instance().CountPlayerSlot(player, key);
    if (timer == 1)
        field19C = static_cast<int32_t>(tick);
    eax = static_cast<uint32_t>((timer + 1) / 6);
    field198 = (timer + 1) % 6;
    return eax;
}

/* 0x42F630 (thiscall on the role, one stack argument: the building; ret 4). The building's player and the kinds 0x35 and 0
   go to 0x42EE30 (not rebuilt; thiscall on this with (player, 0x35, 0); ret 0xC), whose eax is the result. */
uint32_t game::roles::buildings::CDarkTempleRole::SearchPlayerKind35(game::simulation::ObjectBase *building)
{
    const uint32_t player = building->Player();
    return PlaceSettler(player, 0x35, 0);
}

/* 0x42E610 (thiscall, two arguments: the building and the settler id; ret 8). See the header. */
int32_t game::roles::buildings::CDarkTempleRole::CountVisit(game::simulation::ObjectBase *building, uint32_t settlerId)
{
    /* the building's virtual slot 29 (0x74) with the settler id; the callee cleans its argument */
    ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(building, 29))(building, settlerId);
    return ++counters[3];
}

/* 0x457D50 (stdcall, three stack arguments: x, y and owner; ret 0xC; the answer is al). See the header. The cell (x, y) must be
   on the map (both coordinates below the width, unsigned). It is blocked when its flag byte has bit 0 or its cell word is not 0.
   An owner other than 0 must be the owning player of the cell's tile record (the territory word of the cell). */
bool game::roles::buildings::CDarkTempleRole::IsPlaceable(uint32_t x, uint32_t y, uint32_t owner)
{
    const game::map::Landscape land = game::map::Landscape::Get();
    const uint32_t width = static_cast<uint32_t>(land.Size());
    if (x >= width || y >= width)
        return false;
    const uint32_t cell = width * y + x;
    if ((land.CellFlags()[cell] & 1u) != 0)
        return false;
    if (land.CellWords()[cell] != 0)
        return false;
    if (owner != 0 && game::map::TileRecord::At(land.TerritoryIndex()[cell]).OwningPlayer() != owner)
        return false;
    return true;
}

/* 0x457DE0 (stdcall, four stack arguments: x and y by pointer, key and mask; ret 0x10; the answer is al). See the header.
   The start is (*x, *y), read once. The ring steps 0 .. NeighbourLastStep() are tried in order; the step's dx is the byte
   before its 4-byte entry, dy the first byte of it (CellOffsetTable). A key of -1 is replaced by the sector of the start
   cell's tile (TileIds), with no bounds check, as the original. A key that is not positive (signed) gives false. */
bool game::roles::buildings::CDarkTempleRole::FindPlaceNear(uint32_t *x, uint32_t *y, uint32_t key, uint32_t mask)
{
    const game::map::Landscape land = game::map::Landscape::Get();
    const uint32_t width = static_cast<uint32_t>(land.Size());
    const uint32_t startX = *x;
    const uint32_t startY = *y;
    if (key == 0xFFFFFFFFu)
        key = game::map::TileRecord::At(land.TileIds()[width * startY + startX]).SectorKey();
    if (static_cast<int32_t>(key) <= 0)
        return false;

    const uint8_t blockMask = static_cast<uint8_t>(mask | 1u);
    const int8_t *steps = game::CellOffsetTable::Steps();
    const uint32_t lastStep = game::CellOffsetTable::NeighbourLastStep();
    for (uint32_t i = 0; i <= lastStep; ++i) {
        const int8_t *step = steps + 4 * i;
        const uint32_t nx = startX + static_cast<uint32_t>(static_cast<int32_t>(step[-1]));
        const uint32_t ny = startY + static_cast<uint32_t>(static_cast<int32_t>(step[0]));
        if (nx >= width || ny >= width)
            continue;
        const uint32_t cell = width * ny + nx;
        if ((land.CellFlags()[cell] & blockMask) != 0)
            continue;
        if (land.CellWords()[cell] != 0)
            continue;
        if (game::map::TileRecord::At(land.TerritoryIndex()[cell]).SectorKey() != key)
            continue;
        *x = nx;
        *y = ny;
        return true;
    }
    return false;
}

/* 0x42EE30 (thiscall, three arguments: the player, the kind and the flag; ret 0xC). See the header. The cell is
   W * y + x from typeKey (y is the signed high word); the cell word selects a 20-byte record whose low word is the key.
   IsPlaceable (0x457D50) is tested; when it is false, FindPlaceNear (0x457DE0; x and y by pointer, so they can move)
   decides, and its false returns 0 without a settler. */
uint32_t game::roles::buildings::CDarkTempleRole::PlaceSettler(uint32_t player, uint32_t kind, uint32_t flag)
{
    uint32_t x = typeKey & 0xFFFFu;
    uint32_t y = static_cast<uint32_t>(static_cast<int32_t>(typeKey) >> 16);
    const int32_t width = game::map::Landscape::Get().Size();
    const uint32_t cell = static_cast<uint32_t>(width * static_cast<int32_t>(y) + static_cast<int32_t>(x));
    const uint16_t tile = game::map::Landscape::Get().TileIds()[cell];
    const uint32_t key = game::map::TileRecord::At(tile).SectorKey();

    if (!IsPlaceable(x, y, 0u)) {
        if (!FindPlaceNear(&x, &y, key, 0x22u))
            return 0;
    }
    return game::simulation::CSettlers::Instance().AddSettler(x, y, player, kind, static_cast<int>(flag));
}

/* 0x42F650 (stdcall-like: one stack argument, the object; ret 4; the caller's ecx is not read). The settler lookup of the
   object's player for the kind 0x37 (CSettlers::Lookup, rebuilt); then, while the id is not 0, the object of the id gets the
   virtual call of slot 29 (no arguments, eax kept); when its al is not 0, the global object at 0x64F0C0 gets its slot 2 with
   the id, and after three such calls the loop ends with that eax. Otherwise the id becomes the word at +0x2A of the object.
   The eax at the ret is the last call's: the lookup when the id is 0, else the slot 2 result or the slot 29 result. */
uint32_t game::roles::buildings::CDarkTempleRole::NotifyOwnerSettlers(game::simulation::ObjectBase *obj)
{
    uint32_t eax = game::simulation::CSettlers::Instance().Lookup(obj->Player(), 0x37);
    uint32_t id = eax;
    if (id == 0)
        return eax;
    uint32_t hits = 0;
    do {
        game::simulation::ObjectBase *target = CObjectList::Instance()[id];
        void **vt = *reinterpret_cast<void ***>(target);
        eax = ((uint32_t(CC_THISCALL *)(void *))vt[0x74 / 4])(target);
        if (static_cast<uint8_t>(eax) != 0) {
            void *global = game::GoalFinder::Current();
            void **gvt = *reinterpret_cast<void ***>(global);
            eax = ((uint32_t(CC_THISCALL *)(void *, uint32_t))gvt[8 / 4])(global, id);
            ++hits;
            if (hits >= 3)
                return eax;
        }
        id = *reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(target) + 0x2A);
    } while (id != 0);
    return eax;
}

/* 0x42EC90 (thiscall, one argument: the object; ret 4): virtual slot 6, the reset of the building's state. */
void game::roles::buildings::CDarkTempleRole::Slot6(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);                                      /* 0x42A160 */
    byte1D = 1;
    const uint32_t first = static_cast<uint32_t>(static_cast<game::simulation::CBuilding *>(obj)->point48);
    typeKey = first + 0x10001u;
    for (int i = 0; i < 6; ++i)
        counters[i] = 0;
    field198 = 0;
    field19C = -1024;
    field1A0 = 0;
    /* the original copies the list from its end to its end, which copies nothing, and then sets the end to the begin */
    itemsEnd = itemsBegin;
    obj->RegisterForLogicUpdate(0x1F);
}

CC_THISCALL void S4R_CDarkTempleRole_Slot6(game::roles::buildings::CDarkTempleRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkTempleRole_StepAndDraw(game::roles::buildings::CDarkTempleRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkTempleRole_Slot3(game::roles::buildings::CDarkTempleRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot3(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CDarkTempleRole_Slot19(game::roles::buildings::CDarkTempleRole *self, game::simulation::ObjectBase *obj, uint32_t id)
{
    bool r = self->Slot19(obj, id);
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CDarkTempleRole_UpdateCounter(game::roles::buildings::CDarkTempleRole *self, int32_t index, int32_t value)
{
    self->UpdateCounter(index, value);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_CDarkTempleRole_ChooseAndSpendCounter(game::roles::buildings::CDarkTempleRole *self, game::simulation::ObjectBase *obj)
{
    uint32_t result = self->ChooseAndSpendCounter(obj);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CDarkTempleRole_SearchPlayerKind35(game::roles::buildings::CDarkTempleRole *self, game::simulation::ObjectBase *building)
{
    uint32_t result = self->SearchPlayerKind35(building);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_STDCALL uint32_t S4R_CDarkTempleRole_NotifyOwnerSettlers(game::simulation::ObjectBase *obj)
{
    uint32_t result = game::roles::buildings::CDarkTempleRole::NotifyOwnerSettlers(obj);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x42E610: thunk to CDarkTempleRole::CountVisit (thiscall, ret 8; returns the new counter as the original's eax) */
CC_THISCALL int32_t S4R_CDarkTempleRole_CountVisit(game::roles::buildings::CDarkTempleRole *self, game::simulation::ObjectBase *building, uint32_t settlerId)
{
    int32_t result = self->CountVisit(building, settlerId);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x42EE30: thunk to CDarkTempleRole::PlaceSettler (thiscall, ret 0xC; returns the eax of the original) */
CC_THISCALL uint32_t S4R_CDarkTempleRole_PlaceSettler(game::roles::buildings::CDarkTempleRole *self, uint32_t player, uint32_t kind, uint32_t flag)
{
    uint32_t result = self->PlaceSettler(player, kind, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x42EFF0 (thiscall, one argument: the object; ret 4) */
void CC_THISCALL S4R_CDarkTempleRole_CurseEnemies(game::roles::buildings::CDarkTempleRole *self, game::simulation::ObjectBase *obj)
{
    self->CurseEnemies(obj);
    S4R_NO_TAIL_JUMP();
}

/* 0x42F360 (four arguments on the stack, ret 0x10; ecx is not read) */
void CC_STDCALL S4R_CDarkTempleRole_SpawnCurseSparks(int32_t count, int32_t x, int32_t y, uint32_t tableIdx)
{
    game::roles::buildings::CDarkTempleRole::SpawnCurseSparks(count, x, y, tableIdx);
    S4R_NO_TAIL_JUMP();
}

/* 0x42E9A0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream (0x428D70)
   runs first; the unwind action of the rest (state 0) is IBuildingRole::SetVtableOnly (0x41D840). Then: the byte of +0x1A4 (the low
   byte of the stream argument slot, the uninitialized std::allocator byte of the int vector) is stored as 0 here and never read; the
   vector's three pointers are cleared; the vptr (0x5C540C); the version (must be 1, else the invalid-map exception); the six counters
   (+0x180..+0x194), the ints +0x198, +0x19C, +0x1A0; the count and then the ints of the vector at +0x1A8. The original writes these
   ints through the vector's begin without a resize, so a count above 0 writes through the null begin, as the original does.
   Then for each of the six keys of 0x5C53F0 that is above 0: the byte at 0x72C2E4 + key gets the index, and the AI manager's
   virtual slot 13 (0x34) with the key gives the entry of the table 0x72C32C at the index. */
game::roles::buildings::CDarkTempleRole *game::roles::buildings::CDarkTempleRole::ConstructForLoad(msvc6::IStream &stream)
{
    LoadFromStream(stream);

    msvc6::UnwindGuard onBase([this] { IBuildingRole::SetVtableOnly(); });
    mode = 0; /* the original stores the uninitialized allocator byte here; it is never read */
    itemsBegin = nullptr;
    itemsEnd = nullptr;
    itemsCap = nullptr;
    *reinterpret_cast<uintptr_t *>(this) = 0x005C540Cu;

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();

    for (int32_t &counter : counters)
        stream >> (&counter);
    stream >> (&field198);
    stream >> (&field19C);
    stream >> (&field1A0);

    unsigned count = 0;
    stream >> (&count);
    for (unsigned i = 0; i < count; ++i)
        stream >> (itemsBegin + i);

    for (int32_t i = 0; i < 6; ++i) {
        const int32_t key = reinterpret_cast<const int32_t *>(0x005C53F0u)[i];
        if (key > 0) {
            *reinterpret_cast<uint8_t *>(0x0072C2E4u + static_cast<uintptr_t>(key)) = static_cast<uint8_t>(i);
            game::ai::CAIMain *const ai = game::ai::CAIMain::Current();
            void *const entry = reinterpret_cast<void *(CC_THISCALL *)(void *, int32_t)>(VFUNC(ai, 13))(ai, key);
            reinterpret_cast<void **>(0x0072C32Cu)[i] = entry;
        }
    }
    onBase.Dismiss();
    return this;
}

/* 0x42E9A0 (thiscall, one argument: the stream; ret 4; returns this): thunk to CDarkTempleRole::ConstructForLoad */
game::roles::buildings::CDarkTempleRole *CC_THISCALL S4R_CDarkTempleRole_ConstructForLoad(game::roles::buildings::CDarkTempleRole *self, void *stream)
{
    game::roles::buildings::CDarkTempleRole *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
