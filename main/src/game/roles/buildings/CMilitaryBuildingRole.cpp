/* CMilitaryBuildingRole.cpp - CMilitaryBuildingRole (CMilitaryBuildingRole.hpp): 0x425390 (ScalarDeleting), 0x4253B0 (ReleaseBuffers),
   0x425380 (TypeId), 0x425370 (Kind), 0x432230 (SetEntry).
   0x431F90 (Dump, slot 1).
   0x433120 (Slot27).
   Also here: 0x432C00 (Slot3), 0x432F80 (Slot10), 0x432FD0 (Slot11), 0x433340 (Slot20), 0x4341C0 (Slot23), 0x433000 (Slot25),
   0x433070 (Slot29), 0x434750 (Slot31), all shared with CCastleRole.
   Also here: 0x432270 (Slot6, the setup), 0x432790 (Slot19) and 0x434300 (Slot22). Also here: the members AssignSlot (0x4329F0),
   AdjustLevel (0x432AE0), SeekGarrisonTarget (0x433E70), UpdateGarrisonCounters (0x4338D0) and FindGarrisonSlot (0x434680).
   Also here: ReleaseBuildingObjects (0x4347D0), TryReservePlace (0x433180), ReleaseIdToSettler (0x4335C0) and ApproachSettler
   (0x432430), the members called by the raw address before.
   Not rebuilt yet (original code): 0x432CA0 (slot 5) and the factory 0x424E52 (the allocation and the constructor's stores). */
#include "game/info/CMilitaryBuildingInfo.hpp"
#include "CFutureEvents.hpp"
#include "game/map/TileRecord.hpp"
#include "game/objects/TypeByteTable.hpp"
#include "game/roles/SettlerTypeEntry.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/ai/AIMaskTables.hpp"
#include "s4.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CMilitaryBuildingRole.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/CPlayerManager.hpp"
#include "resources/CGfxManager.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/HexDistance.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/NeighbourWalk.hpp"
#include "util/CRandom.hpp"
#include "util/SUShortVector.hpp"
#include "engine/IEventEngine.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/objects/CSettler.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/settlers/CTowerSoldier.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/CTextMsgHandler.hpp"
#include "CInputProcessor.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/simulation/ObjectIdList.hpp"
#include "game/info/CInfoExchange.hpp"
#include "game/CGameType.hpp"
#include "game/states/CStateGame.hpp"
#include "BBSupportImports.h"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"

using game::simulation::ObjectFlags;
using game::simulation::CObjectList;

/* game globals and original functions */
#define MILITARY_KIND        0xA                                     /* the military building's kind number (slot 28) */

/* the building type table: 0x350-byte entries; the index is 83 * (the low nibble of +0x20) + the word at +0x0C */

namespace game {
namespace roles {
namespace buildings {

namespace {

}

/* 0x425390 (thiscall, one argument: the flags; ret 4) */
CMilitaryBuildingRole *CMilitaryBuildingRole::ScalarDeleting(unsigned flags)
{
    this->CMilitaryBuildingRole::~CMilitaryBuildingRole();
    if (flags & 1)
        CALL_OPERATOR_DELETE(this);
    return this;
}

/* 0x4253B0 (thiscall, no arguments; ret 0) */
CMilitaryBuildingRole::~CMilitaryBuildingRole()
{
    CALL_OPERATOR_DELETE(idsBegin);
    idsBegin = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
    CALL_OPERATOR_DELETE(buffer19C);
    buffer19C = nullptr;
    buffer19CEnd = 0;
    buffer19CCap = 0;
}

/* 0x425380 (thiscall, no arguments; ret 0) */
int CMilitaryBuildingRole::TypeId()
{
    return CMilitaryBuildingRole::GlobalTypeId();
}

/* 0x425370 (thiscall, no arguments; ret 0) */
int CMilitaryBuildingRole::Kind()
{
    return MILITARY_KIND;
}

/* 0x431F90 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump is IBuildingRole::Dump (0x429070);
   then " 3 ", the bytes +0x17C to +0x181, the words +0x182 and +0x184, the dword +0x188 (unsigned), the bool byte +0x190, the
   ints +0x194 and +0x18C, and the two 16-bit vectors (begin +0x19C with end +0x1A0; begin +0x1AC with end +0x1B0), each printed as
   its count (unsigned, (end - begin) / 2, 0 for a null begin) and its values. */
void CMilitaryBuildingRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(3) << (char)(' ');
    s << (char)(' ') << (int)count << (char)(' ');
    s << (char)(' ') << (int)class2SlotCounter << (char)(' ');
    s << (char)(' ') << (int)class3ClassCounter << (char)(' ');
    s << (char)(' ') << (int)class2ClassCounter << (char)(' ');
    s << (char)(' ') << (int)class3Capacity << (char)(' ');
    s << (char)(' ') << (int)class2Capacity << (char)(' ');
    s << (char)(' ') << (unsigned short)targetSettlerId << (char)(' ');
    s << (char)(' ') << (unsigned short)garrisonSettlerId << (char)(' ');
    s << (char)(' ') << (unsigned)field188 << (char)(' ');
    s.OutBoolByte(levelActive) << (char)(' ');
    s << (char)(' ') << (int)levelPeriod << (char)(' ');
    s << (char)(' ') << (int)levelIndex << (char)(' ');
    {
        int32_t n = buffer19C ? ((buffer19CEnd - (int32_t)(uintptr_t)buffer19C) >> 1) : 0;
        s << (char)(' ') << (unsigned)n << (char)(' ');
        for (int32_t i = 0; i < n; i++)
            s << (char)(' ') << (unsigned short)((uint16_t *)buffer19C)[i] << (char)(' ');
    }
    {
        int32_t n = idsBegin ? (((int32_t)(uintptr_t)idsEnd - (int32_t)(uintptr_t)idsBegin) >> 1) : 0;
        s << (char)(' ') << (unsigned)n << (char)(' ');
        for (int32_t i = 0; i < n; i++)
            s << (char)(' ') << (unsigned short)idsBegin[i] << (char)(' ');
    }
}

/* 0x432F40 (thiscall, one argument: the building; ret 4): virtual slot 4, shared with CCastleRole. The base step 0x429E00 first;
   then, when ticks (+0x0A) is not 0 and levelActive (+0x190) is set, the cycle byte (+0x167) becomes (cycle + 1) % levelPeriod (+0x194)
   (signed 32-bit remainder, stored as its low byte, as the original's idiv and `mov [esi+0x167], dl`). */
void CMilitaryBuildingRole::BaseStep(game::simulation::CBuilding *building)
{
    IBuildingRole::BaseStep(building);
    if (ticks == 0 || levelActive == 0)
        return;
    const int32_t next = static_cast<int32_t>(cycle) + 1;
    cycle = static_cast<uint8_t>(next % levelPeriod);
}

/* 0x432230 (thiscall, one argument: the object; ret 4) */
void CMilitaryBuildingRole::SetEntry(game::simulation::ObjectBase *obj)
{
    typeEntry = BuildingTypeEntryOf(obj);
}

/* 0x432270 (thiscall, one argument: the object; ret 4): virtual slot 6. The two 16-bit vectors are the one at +0x19C (begin
   +0x19C, end +0x1A0, the words of the buffer) and the id list (+0x1AC begin, +0x1B0 end, the capacity +0x1B4 not touched).
   Both are emptied the way the original does it: the copy loop before 0x434930 has begin == end (no words), so only the call
   of 0x434930 (a bare ret 8 on disk) and end = begin remain. The id list is then filled with zero ids up to the limit byte
   +0xDC of the type entry (0x41E3F0 at the end), or cut to the limit when it is larger (0x4348D0 gives the size, 0x4348F0 cuts). */
void CMilitaryBuildingRole::Slot6(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);                                           /* 0x42A160: the base init, the object as the argument */

    /* the object's flags: the low two bits are cleared, then 0x0203000C is or-ed in */
    /* the class becomes Building (the original clears bits 0 and 1, then sets 0xC) */
    obj->RemoveFlag(ObjectFlags::ClassMask);
    obj->AddFlag(game::simulation::ClassValue(game::simulation::ObjectClass::Building) | ObjectFlags::Bit16 | ObjectFlags::Bit17 | ObjectFlags::Bit25);

    count = 0;
    class2SlotCounter = 0;
    class3ClassCounter = 0;
    class2ClassCounter = 0;
    class3Capacity = 0;
    class2Capacity = 0;
    targetSettlerId = 0;
    garrisonSettlerId = 0;
    levelPeriod = 0;
    levelIndex = 0;
    levelActive = 0;
    field188 = 0;

    /* the vector at +0x198 (begin at +0x19C, end at +0x1A0): emptied */
    S4R_SUShortVector_DestroyRange(reinterpret_cast<util::SUShortVector *>(reinterpret_cast<uint8_t *>(this) + 0x198),
                                   reinterpret_cast<uint16_t *>(buffer19C),
                                   reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(buffer19CEnd)));
    buffer19CEnd = static_cast<int32_t>(reinterpret_cast<uintptr_t>(buffer19C));

    /* the id list at +0x1A8 (begin +0x1AC, end +0x1B0): emptied the same way */
    uint8_t *const idVector = reinterpret_cast<uint8_t *>(this) + 0x1A8;
    S4R_SUShortVector_DestroyRange(reinterpret_cast<util::SUShortVector *>(idVector), idsBegin, idsEnd);
    idsEnd = idsBegin;

    /* the fill: the count of the list (0 for a null begin) against the type entry's limit (byte +0xDC, unsigned) */
    const uint8_t limit = static_cast<uint8_t *>(typeEntry)[0xDC];
    const uint32_t size = (idsBegin == nullptr)
                              ? 0u
                              : static_cast<uint32_t>(static_cast<int32_t>(reinterpret_cast<uintptr_t>(idsEnd) -
                                                                           reinterpret_cast<uintptr_t>(idsBegin)) >> 1);
    if (size < limit) {
        /* the missing zero ids are inserted at the end of the list (the count is recomputed, as the original does) */
        const uint32_t missing = static_cast<uint32_t>(limit) - size;
        const uint16_t zero = 0;
        S4R_SUShortVector_InsertN(reinterpret_cast<util::SUShortVector *>(idVector), idsEnd, missing, &zero);
    } else {
        /* 0x4348D0 gives the size of the list; a list longer than the limit is cut to it (0x4348F0: the end moves to begin + limit) */
        util::SUShortVector *const list = reinterpret_cast<util::SUShortVector *>(idVector);
        const uint32_t listSize = list->Size();
        if (static_cast<uint32_t>(limit) < listSize)
            list->CopyDown(idsBegin + limit, idsEnd);
    }

    /* the object's flag 0x200: the role's slot 22 with (object, 0) */
    if (obj->HasFlag(ObjectFlags::Selected))
        CallSlot22(obj, 0);

    /* the cell ring of the object: its cell is split by the map width (0x6829A8); the column gets the entry's +0x28 and the row
       its +0x29, and the tiling object's slot 5 (x, y) runs with them */
    const uint8_t *const entry = static_cast<const uint8_t *>(typeEntry);
    const int32_t width = game::map::Landscape::Get().Size();
    const int32_t column = static_cast<int32_t>(obj->CellIndex()) % width + static_cast<int8_t>(entry[0x28]);
    const int32_t row = static_cast<int32_t>(obj->CellIndex()) / width + static_cast<int8_t>(entry[0x29]);
    game::map::CTiling *const tiling = game::map::CTiling::Current();
    tiling->ClearExcludedCellRing(column, row);                                   /* vtable slot 5 (no subclass of CTiling) */

    /* 0x433CF0 (thiscall, the building and a zero; ret 8): the object is a building (its point48 is read there) */
    AssignField182Target(static_cast<game::simulation::CBuilding *>(obj), 0);

    obj->RegisterForLogicUpdate(0x10);
}

/* 0x425340 (thiscall, one argument; ret 4; slot 13): returns 0. The argument is not read. */
int32_t CMilitaryBuildingRole::Slot13(int32_t unused)
{
    (void)unused;
    return 0;
}

/* 0x425350 (thiscall, one argument; ret 4; slot 14): returns 0. The argument is not read. */
int32_t CMilitaryBuildingRole::Slot14(int32_t unused)
{
    (void)unused;
    return 0;
}

/* 0x425360 (thiscall, one argument; ret 4; slot 17): does nothing. The argument is not read. */
void CMilitaryBuildingRole::Slot17(int32_t unused)
{
    (void)unused;
}

/* 0x433271 (thiscall, one argument, unused; ret 4): returns the byte at +0x180, zero-extended. The argument is not read. */
uint8_t CMilitaryBuildingRole::ReturnField180(int32_t unused)
{
    (void)unused;
    return class3Capacity;
}

/* 0x432C00 (thiscall, one argument: the object; ret 4; slot 3). See the header. The first compare is signed (jge). */
void CMilitaryBuildingRole::Slot3(game::simulation::ObjectBase *obj)
{
    const uint32_t health = obj->CallGetHealth();                                       /* slot 10, no argument */
    const int32_t threshold = static_cast<uint8_t *>(typeEntry)[0x1F4];                /* the entry's byte +0x1F4 */
    if (static_cast<int32_t>(health) < threshold) {
        /* the generator: the pointer at 0xA32A04, its state at +0x4C (seed, then the draw counter) */
        util::CRandom *rng = &game::CGameType::Running().random;
        if ((rng->Step() & 0xFFFF0000u) < 0x547A0000u) {
            obj->CallAddHealthCapped(1);                                                /* slot 6 (AddHealth) with 1 */
            const uint32_t health2 = obj->CallGetHealth();
            /* the 10 pushed before the slot 10 call stays on the stack: it is the second argument here */
            AdjustLevel(static_cast<int32_t>(health2), 10);
        }
    }
    ReconcileGarrison(obj);
    UpdateGarrisonCounters(obj);
    if (obj->HasFlag(ObjectFlags::Selected))
        CallSlot22(obj, 1);
    obj->RegisterForLogicUpdate(0x0F);
}

/* 0x433C00 (thiscall, no arguments; ret 0). The type entry (+0x178) gives the two limit bytes: +0xDE goes to class3Capacity and +0xDD
   to class2Capacity. */
void CMilitaryBuildingRole::LoadBytesFromEntry()
{
    class3Capacity = static_cast<uint8_t *>(typeEntry)[0xDE];
    class2Capacity = static_cast<uint8_t *>(typeEntry)[0xDD];
}

/* 0x433290 (stdcall, one argument: the object; ret 4; static). The position of the object (the low word of +0x18 zero-extended,
   the high word signed) and its owner's player (the high nibble of +0x20) go to the area check 0x51CDB0 (cdecl, with 10 and 0x3C
   as the two middle arguments). The answer is the callee's al. */
uint8_t CMilitaryBuildingRole::AreaCheckOfObject(game::simulation::ObjectBase *obj)
{
    const uint32_t packed = static_cast<uint32_t>(static_cast<int>(obj->pos));
    const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const int32_t player = static_cast<int32_t>(obj->Player());
    return S4R_AIMapCell_EnemyInArea_51CDB0(x, y, 10, 0x3Cu, player);
}

/* 0x433E40 (thiscall, no arguments; ret 0). The word targetSettlerId, the byte of soundSlots[9] (+0x150) and jobs[9] (+0x94 and +0x98)
   are cleared, then SeekGarrisonTarget (0x433E70) runs. The original jumps there; here it is a call. */
void CMilitaryBuildingRole::ClearField182AndRunState()
{
    targetSettlerId = 0;
    soundSlots[9].active = 0;
    jobs[9].job = 0;
    jobs[9].counter = 0;
    SeekGarrisonTarget();
}

/* 0x433E60 (thiscall, no arguments; ret 0). The word garrisonSettlerId is cleared, then the state code at 0x433E70 runs (see
   ClearField182AndRunState). */
void CMilitaryBuildingRole::ClearField184AndRunState()
{
    garrisonSettlerId = 0;
    SeekGarrisonTarget();
}

/* 0x432F80 (thiscall, no arguments; ret 0; slot 10). See the header. */
bool CMilitaryBuildingRole::Slot10()
{
    game::simulation::ObjectBase *owner = CObjectList::Instance()[ownerId];
    if (!AreaCheckOfObject(owner))
        return true;
    const uint32_t player = owner->Player();
    if (player == static_cast<uint32_t>(game::CPlayerManager::LocalPlayer())) {
        /* 0x4F5E80 (cdecl): message 0x9F7 with the player, the x (low word) and the y (high word, signed) */
        game::CTextMsgHandler::ShowMessageAt(0x9F7, static_cast<int32_t>(player),
                                                                       owner->pos.X(), owner->pos.Y());
    }
    return false;
}

/* 0x432FD0 (thiscall, no arguments; ret 0; slot 11). See the header. */
bool CMilitaryBuildingRole::Slot11()
{
    game::simulation::ObjectBase *owner = CObjectList::Instance()[ownerId];
    UpdateTerritory(owner->pos.X(), owner->pos.Y());
    return true;
}

/* 0x433340 (thiscall, one argument: an id; ret 4; slot 20). See the header. */
void CMilitaryBuildingRole::Slot20(int32_t id)
{
    if (id == static_cast<int32_t>(targetSettlerId)) {
        ClearField182AndRunState();
        return;
    }
    const int32_t index = GarrisonIndexOf(id);
    if (index < 0) {
        game::simulation::ObjectBase *owner = CObjectList::Instance()[ownerId];
        const game::simulation::ObjectClass cls = CObjectList::Instance()[id]->FlagClass();
        if (cls == game::simulation::ObjectClass::Bowman) {
            class3ClassCounter = static_cast<uint8_t>(class3ClassCounter - 1);
        } else if (cls == game::simulation::ObjectClass::Swordsman) {
            class2ClassCounter = static_cast<uint8_t>(class2ClassCounter - 1);
        }
        owner->CallNotifyObjectReleased(id);
        return;
    }
    idsBegin[index] = 0;
    /* the entry's 12-byte records: the flag byte at +0xE9 of record index */
    const uint8_t recordFlag = static_cast<uint8_t *>(typeEntry)[0xE9 + 12 * index];
    if (recordFlag != 0) {
        count = static_cast<uint8_t>(count - 1);
        FillReservedSlot();
    } else {
        class2SlotCounter = static_cast<uint8_t>(class2SlotCounter - 1);
        RefillClassTwoSlots();
    }
    if (id == static_cast<int32_t>(garrisonSettlerId))
        ClearField184AndRunState();
}

/* 0x4341C0 (thiscall, two arguments: the object and a record; ret 8; slot 23). See the header. The record: +4 the selector,
   +8 and +0xC the values; the original reads them as dwords. */
uint32_t CMilitaryBuildingRole::Slot23(game::simulation::ObjectBase *obj, const int32_t *rec)
{
    const int32_t selector = rec[1];
    if (selector == 0x12) {
        LoadBytesFromEntry();
    } else if (selector == 0x13) {
        if (rec[3] < 0) {
            ReleaseBuildingObjects(static_cast<game::simulation::CBuilding *>(obj));
            if (class2SlotCounter > 0 || (class2ClassCounter > 0 && count == 0)) {
                class3Capacity = 0;
                class2Capacity = 1;
            } else if (count > 0 || class3ClassCounter > 0) {
                class3Capacity = 1;
                class2Capacity = 0;
            } else {
                class3Capacity = 0;
                class2Capacity = 0;
            }
        } else if (rec[2] != 0) {
            if (class3Capacity > 1 || (class3Capacity == 1 && class2Capacity > 0 && class2SlotCounter > 0))
                class3Capacity = static_cast<uint8_t>(class3Capacity - 1);
        } else {
            if (class2Capacity > 1 || (class2Capacity == 1 && class3Capacity > 0 && count > 0))
                class2Capacity = static_cast<uint8_t>(class2Capacity - 1);
        }
    }
    obj->AddFlag(ObjectFlags::EventPending);
    return Bits(obj->flags);
}

/* 0x433000 (thiscall, one argument; ret 4; slot 25). See the header. */
void CMilitaryBuildingRole::Slot25(int32_t value)
{
    if (garrisonSettlerId != 0)
        ReleaseField184Target(0);
    ReleaseField182Target(static_cast<uintptr_t>(value));
    int32_t n = 0;
    if (idsBegin != nullptr)
        n = (static_cast<int32_t>(reinterpret_cast<uintptr_t>(idsEnd) - reinterpret_cast<uintptr_t>(idsBegin))) >> 1;
    for (int32_t i = 0; i < n; i++) {
        if (idsBegin[i] != 0) {
            ReleaseIdToSettler(reinterpret_cast<game::simulation::CBuilding *>(static_cast<uintptr_t>(value)), i);
            idsBegin[i] = 0;
        }
    }
}

/* 0x433070 (thiscall, one argument: the object; ret 4; slot 29). See the header. */
void CMilitaryBuildingRole::Slot29(game::simulation::ObjectBase *obj)
{
    game::statistics::CStatistic::Instance().IncrementPlayerWordE40(obj->Player());
    if (garrisonSettlerId != 0)
        ReleaseField184Target(0);
    ReleaseField182Target(reinterpret_cast<uintptr_t>(obj));
    int32_t n = 0;
    if (idsBegin != nullptr)
        n = (static_cast<int32_t>(reinterpret_cast<uintptr_t>(idsEnd) - reinterpret_cast<uintptr_t>(idsBegin))) >> 1;
    for (int32_t i = 0; i < n; i++) {
        const uint32_t id = idsBegin[i];
        if (id == 0)
            continue;
        game::simulation::ObjectBase *target = CObjectList::Instance()[id];
        void *child = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(target) + 0x64);
        ((void (CC_THISCALL *)(void *, int32_t))VFUNC(child, 12))(child, 0);
        target->RemoveFlag(ObjectFlags::Visible);
        static_cast<game::simulation::CMapObjectMgr *>(static_cast<void *>(game::simulation::CMapObjectMgr::Current()))->Kill(id, 0);
        idsBegin[i] = 0;
    }
}

/* 0x434750 (thiscall, two arguments: the object and an id; ret 8; slot 31). See the header. */
void CMilitaryBuildingRole::Slot31(game::simulation::ObjectBase *obj, int32_t id)
{
    game::simulation::ObjectBase *other = CObjectList::Instance()[static_cast<uint32_t>(id)];
    if (other == nullptr)
        return;
    if (static_cast<uint8_t>(other->kind) != 1)
        return;
    const game::simulation::ObjectClass cls = other->FlagClass();
    if (cls == game::simulation::ObjectClass::Bowman) {
        if (class3ClassCounter > 0)
            class3ClassCounter = static_cast<uint8_t>(class3ClassCounter - 1);
    } else if (cls == game::simulation::ObjectClass::Swordsman) {
        if (class2ClassCounter > 0)
            class2ClassCounter = static_cast<uint8_t>(class2ClassCounter - 1);
    }
    if (other->Player() != obj->Player()) {
        ReleaseBuildingObjects(static_cast<game::simulation::CBuilding *>(obj));
        ArmField182Target(reinterpret_cast<uintptr_t>(obj));
    }
}

/* 0x433120 (thiscall, one argument: the count; ret 4; slot 27). Returns the count clamped by 0x4297D0, or 0 when it is not positive.
   For a positive count, the object of ownerId (CObjectList) is checked: when it is of kind 8 and the flag 0x4000000 of
   its field14 is clear, and the byte at +0x21 is above the count, 0x432AE0 is called with the difference and the flag 0. */
int32_t CMilitaryBuildingRole::Slot27(int32_t size)
{
    const int32_t count = game::roles::IBuildingRole::ScaledCount(size);
    if (count <= 0)
        return 0;
    game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[ownerId];
    if (object != nullptr && static_cast<int>(object->kind) == 8 && object->HasNoFlag(ObjectFlags::OutOfAction)) {
        const int32_t difference = static_cast<int32_t>(object->health) - count;
        if (difference > 0)
            AdjustLevel(difference, 0);
    }
    return count;
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL game::roles::buildings::CMilitaryBuildingRole *S4R_CMilitaryBuildingRole_ScalarDeleting(game::roles::buildings::CMilitaryBuildingRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMilitaryBuildingRole_ReleaseBuffers(game::roles::buildings::CMilitaryBuildingRole *self)
{
    self->game::roles::buildings::CMilitaryBuildingRole::~CMilitaryBuildingRole();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CMilitaryBuildingRole_TypeId(game::roles::buildings::CMilitaryBuildingRole *self)
{
    auto result = self->game::roles::buildings::CMilitaryBuildingRole::TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CMilitaryBuildingRole_Kind(game::roles::buildings::CMilitaryBuildingRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMilitaryBuildingRole_Dump(game::roles::buildings::CMilitaryBuildingRole *self, void *stream)
{
    self->game::roles::buildings::CMilitaryBuildingRole::Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMilitaryBuildingRole_BaseStep(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::CBuilding *building)
{
    self->game::roles::buildings::CMilitaryBuildingRole::BaseStep(building);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMilitaryBuildingRole_SetEntry(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->SetEntry(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int32_t S4R_CMilitaryBuildingRole_Slot13(game::roles::buildings::CMilitaryBuildingRole *self, int32_t unused)
{
    auto result = self->Slot13(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_CMilitaryBuildingRole_Slot27(game::roles::buildings::CMilitaryBuildingRole *self, int32_t size)
{
    auto result = self->Slot27(size);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_CMilitaryBuildingRole_Slot14(game::roles::buildings::CMilitaryBuildingRole *self, int32_t unused)
{
    auto result = self->Slot14(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMilitaryBuildingRole_Slot17(game::roles::buildings::CMilitaryBuildingRole *self, int32_t unused)
{
    self->Slot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int32_t S4R_CMilitaryBuildingRole_ReturnField180(game::roles::buildings::CMilitaryBuildingRole *self, int32_t unused)
{
    const int32_t result = self->ReturnField180(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x434860 (thiscall, one argument: the time; ret 4). See the header. The message goes to the logic's object at +0x20 with
   the arguments in the original's order: 1, time, the id, 0x10000, 0 (the slot 3 callee pops five). */
void game::roles::buildings::CMilitaryBuildingRole::StartShield(int32_t time)
{
    if (targetSettlerId == 0)
        return;
    game::simulation::ObjectBase *const shielded = game::simulation::CObjectList::Instance()[targetSettlerId];
    shielded->RemoveFlag(game::simulation::ObjectFlags::Bit16);
    game::simulation::CLogic::Current()->futureEvents->CallSchedule(FutureEventKind::Slot1, static_cast<uint32_t>(time), static_cast<uint32_t>(shielded->id), 0x00010000u, 0u);
}

/* the hook entry of CMilitaryBuildingRole::StartShield (0x434860, ret 4) */
CC_THISCALL void S4R_CMilitaryBuildingRole_StartShield(game::roles::buildings::CMilitaryBuildingRole *self, int32_t time)
{
    self->StartShield(time);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMilitaryBuildingRole_Slot3(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot3(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CMilitaryBuildingRole_Slot10(game::roles::buildings::CMilitaryBuildingRole *self)
{
    const uint8_t result = self->Slot10() ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMilitaryBuildingRole_LoadBytesFromEntry(game::roles::buildings::CMilitaryBuildingRole *self)
{
    self->LoadBytesFromEntry();
    S4R_NO_TAIL_JUMP();
}

CC_STDCALL uint8_t S4R_CMilitaryBuildingRole_AreaCheckOfObject(game::simulation::ObjectBase *obj)
{
    const uint8_t result = game::roles::buildings::CMilitaryBuildingRole::AreaCheckOfObject(obj);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMilitaryBuildingRole_ClearField182AndRunState(game::roles::buildings::CMilitaryBuildingRole *self)
{
    self->ClearField182AndRunState();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMilitaryBuildingRole_ClearField184AndRunState(game::roles::buildings::CMilitaryBuildingRole *self)
{
    self->ClearField184AndRunState();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CMilitaryBuildingRole_Slot11(game::roles::buildings::CMilitaryBuildingRole *self)
{
    const uint8_t result = self->Slot11() ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMilitaryBuildingRole_Slot20(game::roles::buildings::CMilitaryBuildingRole *self, int32_t id)
{
    self->Slot20(id);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_CMilitaryBuildingRole_Slot23(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj, const int32_t *rec)
{
    const uint32_t result = self->Slot23(obj, rec);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMilitaryBuildingRole_Slot25(game::roles::buildings::CMilitaryBuildingRole *self, int32_t value)
{
    self->Slot25(value);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMilitaryBuildingRole_Slot29(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot29(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMilitaryBuildingRole_Slot31(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj, int32_t id)
{
    self->Slot31(obj, id);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMilitaryBuildingRole_Slot6(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

/* 0x4261D0 (thiscall on the table at 0x6E4F80; three stack arguments: the player, the word, the mode; ret 0xC): a table value of
   the building type. Slot 22 stores its low byte. The mode is the last argument, as the original pushes it first. */
static uint32_t MilitaryTableValue(uint32_t player, uint32_t word, uint32_t mode)
{
    return static_cast<uint32_t>(S4R_CBuildingLists_CountOf((&game::buildings::CBuildingLists::Instance()), static_cast<int>(player),
                                                            static_cast<int>(word), static_cast<int>(mode)));
}

/* the pair k of a list: the type byte at base[2k - 1] and the value at base[2k] (the list's first pair starts one byte before its base) */
static void MilitarySetPair(uint8_t *base, int32_t k, uint8_t type, uint8_t value)
{
    base[2 * k - 1] = type;
    base[2 * k] = value;
}

/* 0x434300 (thiscall, two arguments: the object and the flag, of which only the low byte counts; ret 8): virtual slot 22. The
   original's EH frame (fs:[0], FuncInfo 0x60EE40, no try block) is NOT reproduced: it only unwinds. The record at 0x794250 (cleared
   by 0x4A95A0 first) and the two lists at 0x794265 (flagged ids) and 0x794279 (the others) are written from the id list at +0x1AC,
   the per-index flag at +0xE9 of the 12-byte entries of typeEntry, and the health percent of each object. Then the event 0x25C
   (flag) or 0x25A goes to the event engine with the lParam 0x794250. */
void game::roles::buildings::CMilitaryBuildingRole::Slot22(game::simulation::ObjectBase *object, uint8_t flag)
{
    ::game::info::CMilitaryBuildingInfo::Instance().Reset();
    game::roles::buildings::CMilitaryBuildingRole::StatKind() = 4;

    const uint32_t player = object->Player();
    const uint32_t type = object->type;
    const uint32_t race = static_cast<uint32_t>(object->Race());
    game::roles::buildings::CMilitaryBuildingRole::StatRace() = static_cast<uint8_t>(race);
    game::roles::buildings::CMilitaryBuildingRole::StatTypeLow() = static_cast<uint8_t>(type);
    game::roles::buildings::CMilitaryBuildingRole::StatByteB() = 0;
    game::roles::buildings::CMilitaryBuildingRole::StatByteD() = 0;
    game::roles::buildings::CMilitaryBuildingRole::StatWorking() = object->HasFlag(game::simulation::ObjectFlags::Working) ? 1 : 0;
    game::roles::buildings::CMilitaryBuildingRole::StatCount0() = static_cast<uint8_t>(MilitaryTableValue(player, type, 0));
    game::roles::buildings::CMilitaryBuildingRole::StatCount1() = static_cast<uint8_t>(MilitaryTableValue(player, type, 1));
    game::roles::buildings::CMilitaryBuildingRole::StatByteA() = hasTarget;

    uint8_t *const listA = reinterpret_cast<uint8_t *>((reinterpret_cast<uintptr_t>(&::game::info::CMilitaryBuildingInfo::Instance()) + 0x29u));
    uint8_t *const listB = reinterpret_cast<uint8_t *>((reinterpret_cast<uintptr_t>(&::game::info::CMilitaryBuildingInfo::Instance()) + 0x15u));
    /* the lists start with class2Capacity and class3Capacity entries of type 0xFE and value 0 */
    for (int32_t k = 0; k < static_cast<int32_t>(class2Capacity); ++k)
        MilitarySetPair(listA, k, 0xFE, 0);
    for (int32_t k = 0; k < static_cast<int32_t>(class3Capacity); ++k)
        MilitarySetPair(listB, k, 0xFE, 0);

    int32_t countA = 0;
    int32_t countB = 0;
    for (int32_t i = 0; idsBegin != nullptr && i < static_cast<int32_t>(idsEnd - idsBegin); ++i) {
        const uint32_t word = idsBegin[i];
        if (word == 0)
            continue;
        game::simulation::ObjectBase *listed = game::simulation::CObjectList::Instance()[word];
        const uint32_t listedRace = static_cast<uint32_t>(listed->Race());
        const uint32_t index = listed->type + 70u * listedRace;
        const int32_t maxHealth = game::roles::SettlerTypeEntry::At(index).maxHealth;
        int32_t percent = 100;
        if (maxHealth > 0) {
            const int32_t current = static_cast<int32_t>(listed->CallGetHealth());
            if (current < maxHealth)
                percent = current * 100 / maxHealth;
        }
        const uint8_t listedType = static_cast<uint8_t>(listed->type);
        const uint8_t recordFlag = static_cast<uint8_t *>(typeEntry)[0xE9 + 12 * i];
        if (recordFlag != 0) {
            MilitarySetPair(listB, countB, listedType, static_cast<uint8_t>(percent));
            ++countB;
        } else {
            MilitarySetPair(listA, countA, listedType, static_cast<uint8_t>(percent));
            ++countA;
        }
    }

    /* the tails: list A runs to class2ClassCounter + class2SlotCounter, list B to class3ClassCounter + count, with type 0xFF and value 0 */
    for (int32_t k = countA; k < static_cast<int32_t>(class2ClassCounter) + static_cast<int32_t>(class2SlotCounter); ++k)
        MilitarySetPair(listA, k, 0xFF, 0);
    for (int32_t k = countB; k < static_cast<int32_t>(class3ClassCounter) + static_cast<int32_t>(count); ++k)
        MilitarySetPair(listB, k, 0xFF, 0);

    /* the event: 0x25C when the flag's low byte is set, else 0x25A; wParam 0; lParam the record at 0x794250 */
    const unsigned eventType = (flag != 0) ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    engine::CEvn_Event event(eventType, 0, reinterpret_cast<uintptr_t>(&::game::info::CMilitaryBuildingInfo::Instance()));
    engine::IEventEngine::Current()->SendAMessage(event);
}

/* 0x432790 (thiscall, two arguments: the object and the id; ret 8; bool in al): virtual slot 19, see the header. The original's
   EH frame (its states 0 and 1 mark the allocated role; the handler only deletes the temporary of an exception) is not
   reproduced: on the normal path the role goes to AssignFleeRole, which owns it. The original's stores into the argument
   slots of its frame (the id and the role pointer) are stack artifacts, not reproduced. */
bool game::roles::buildings::CMilitaryBuildingRole::Slot19(game::simulation::ObjectBase *obj, uint32_t id)
{
    game::simulation::ObjectBase *other = CObjectList::Instance()[id];
    if (other->Player() != obj->Player() && static_cast<uint32_t>(garrisonSettlerId) == id) {
        /* the settler tried to turn into an enemy guard: its id is released, the trace line, and false */
        game::simulation::CMapObjectMgr::ReleaseId(static_cast<int>(id));
        BBSupportTracePrintF(1, "[MM] Settler tried to turn into enemy guard!");   /* "[MM] Settler tried to turn into enemy guard!" */
        return false;
    }

    /* 0x432800: a free settler of the same owner (or any object not at the garrisonSettlerId id) with byte +0x1D zero goes through 0x432430 */
    if (hasTarget == 0) {
        const bool probe = ApproachSettler(static_cast<game::simulation::CBuilding *>(obj), id);
        if (probe) {
            game::simulation::CMapObjectMgr::ReleaseId(static_cast<int>(id));
            obj->CallSubHealth(10000);
            return true;
        }
    }

    /* 0x432831: the object of the id is read again */
    other = CObjectList::Instance()[id];
    if (static_cast<uint32_t>(garrisonSettlerId) == id) {
        ReleaseField184Target(1);
        return true;
    }

    game::simulation::CBuilding::RemoveIdFromObjects(static_cast<game::simulation::CBuilding *>(obj), id);
    /* the role: a new 0x34-byte CTowerSoldier (the operator new 0x5B0242, then its constructor 0x45E820, which returns this) */
    void *block = msvc6::OperatorNew(0x34u);
    game::roles::settlers::CTowerSoldier *role = nullptr;
    if (block != nullptr)
        role = ::new (block) game::roles::settlers::CTowerSoldier(game::roles::ISettlerRole::Created{});
    const unsigned owned = role != nullptr ? 1u : 0u;   /* setne of the pointer; the owned flag of the auto_ptr */

    /* CSettler::AssignFleeRole (0x453AF0, ret 8; the ecx is the object of the id; the auto_ptr goes by value) */
    game::simulation::CSettler *settler = static_cast<game::simulation::CSettler *>(other);
    settler->AssignFleeRole(owned, role);

    /* the settler's role (the pointer at +0x64, the new one now) gets slot 12 with the object's id */
    game::roles::ISettlerRole *settlerRole = settler->role;
    settlerRole->CallSetWord20(static_cast<uint32_t>(obj->id));

    /* the object of the id takes the position of obj, then its goal is sent (GoalTable::SendOwnGoal, 0x454010 with ecx = other) */
    other->pos = obj->pos;
    game::roles::GoalTable::SendOwnGoal(other);

    /* the flags lose the bit 0x20 and the bits 0x30000 */
    other->RemoveFlag(ObjectFlags::Bit5 | ObjectFlags::Bit16 | ObjectFlags::Bit17);

    /* the per-type byte table at 0x72E0B4 (indexed by the type word, zero-extended) picks the list */
    const uint8_t listKind = game::simulation::TypeByteTable::Entries()[other->type];
    if (listKind == static_cast<uint8_t>(game::simulation::ObjectClass::Bowman)) {
        /* class 3: the first record of the type entry with its flag byte set (+0xE9, 12-byte records) and a zero id slot */
        const uint8_t *entry = static_cast<const uint8_t *>(typeEntry);
        const int limit = entry[0xDC];
        int index = 0;
        if (limit > 0) {
            const uint8_t *record = entry + 0xE9;
            while (index < limit) {
                if (*record != 0 && idsBegin[index] == 0) {
                    idsBegin[index] = static_cast<uint16_t>(other->id);
                    AssignSlot(other, index, -1, 0);
                    break;
                }
                ++index;
                record += 12;
            }
        }
        count = static_cast<uint8_t>(count + 1);
        class3ClassCounter = static_cast<uint8_t>(class3ClassCounter - 1);
    } else if (listKind == static_cast<uint8_t>(game::simulation::ObjectClass::Swordsman)) {
        /* class 2: the first record with its flag byte clear and a zero id slot */
        const uint8_t *entry = static_cast<const uint8_t *>(typeEntry);
        const int limit = entry[0xDC];
        int index = 0;
        if (limit > 0) {
            const uint8_t *record = entry + 0xE9;
            while (index < limit) {
                if (*record == 0 && idsBegin[index] == 0) {
                    idsBegin[index] = static_cast<uint16_t>(other->id);
                    AssignSlot(other, index, -1, 0);
                    break;
                }
                ++index;
                record += 12;
            }
        }
        class2SlotCounter = static_cast<uint8_t>(class2SlotCounter + 1);
        class2ClassCounter = static_cast<uint8_t>(class2ClassCounter - 1);
    }
    return true;
}

/* 0x432790 (thiscall, two arguments: the object and the id; ret 8; bool in al): the thunk of CMilitaryBuildingRole::Slot19 */
CC_THISCALL uint8_t S4R_CMilitaryBuildingRole_Slot19(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj, uint32_t id)
{
    const uint8_t result = self->Slot19(obj, id) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x434300 (thiscall, two arguments: the object and the flag; ret 8): the thunk of CMilitaryBuildingRole::Slot22 (virtual slot 22) */
void CC_THISCALL S4R_CMilitaryBuildingRole_Slot22(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *object, int32_t flag)
{
    self->Slot22(object, static_cast<uint8_t>(flag));
    S4R_NO_TAIL_JUMP();
}

/* 0x432CA0: see the header */
void game::roles::buildings::CMilitaryBuildingRole::StepAndDraw(game::simulation::CBuilding &building,
                                                                game::simulation::DrawRecord &record)
{
    const uintptr_t GARRISON_IMAGES = 0x00628E60u;  /* [race][type][5] */
    constexpr game::simulation::ObjectFlags FLAG_NO_EXTRA_STEP = game::simulation::ObjectFlags::Bit16;  /* of the object of targetSettlerId; meaning not known */
    constexpr uint16_t  TYPE_SECOND = 0x2F, TYPE_THIRD = 0x30; /* the other military types count as the first */
    constexpr uint32_t  DRAW_FLAGS = 9;
    constexpr size_t    ENTRY_FLAG_X = 0x2C, ENTRY_FLAG_Y = 0x30; /* of the building type record */

    const game::RaceKind race = building.Race();

    if (soundSlots[9].active != 0) {
        jobs[9].job = soundSlots[9].job;
        if (game::simulation::CObjectList::Instance()[targetSettlerId]->HasNoFlag(FLAG_NO_EXTRA_STEP))
            ++jobs[9].job;
    }
    RunBaseStep(building);
    GetBuildingImage(resources::CGfxManager::Current(), &record, race, building.type, DRAW_FLAGS, &jobs[0]);
    StorePlayerColour(record, building.Player());

    if (levelActive != 0) {
        const uint32_t typeIndex = building.type == TYPE_SECOND ? 1u : building.type == TYPE_THIRD ? 2u : 0u;
        const GarrisonImage *entry = reinterpret_cast<const GarrisonImage *>(GARRISON_IMAGES) + 5 * (3 * static_cast<unsigned>(race) + typeIndex);
        for (int32_t i = 0; i < levelIndex && entry->id != 0; ++i, ++entry) {
            uintptr_t image[2] = {0, 0};
            S4R_GfxGetResourceImage(resources::CGfxManager::Current(), image, entry->id, 0, cycle);
            record.levels[i].image[0] = image[0];
            record.levels[i].image[1] = image[1];
            record.levels[i].x = entry->x;
            record.levels[i].y = entry->y;
        }
    }

    StorePlayerColour(record, building.Player()); /* a second time, as the original does */

    game::simulation::DrawRecord::TargetImage *place = record.targets;
    for (uint32_t i = 0; idsBegin != nullptr && i < static_cast<uint32_t>(idsEnd - idsBegin); ++i, ++place) {
        const uint16_t id = idsBegin[i];
        if (id != 0 && id != garrisonSettlerId)
            static_cast<game::simulation::CSettler *>(game::simulation::CObjectList::Instance()[id])->StoreTargetImage(place);
    }

    if (hasTarget == 0)
        return;

    uint32_t image;
    switch (static_cast<unsigned>(building.Race())) {
    case 0: image = 0x21D; break;   /* Roman */
    case 1: image = 0x21F; break;   /* Viking */
    case 2:
    case 4: image = 0x21E; break;   /* Maya, Trojan */
    default:
        record.raceImage[0] = 0;
        record.raceImage[1] = 0;
        record.ownerImage[0] = 0;
        record.ownerImage[1] = 0;
        return;
    }
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    uint32_t raceImage[2];
    S4R_GfxGetObjectImage(gfx, reinterpret_cast<resources::GfxImage *>(raceImage), image, 0, 1);
    uint32_t ownerImage[8];
    gfx->CallGetGuiImage2(ownerImage, building.Player(), 0);
    record.raceImage[0] = raceImage[0];
    record.raceImage[1] = raceImage[1];
    const uint8_t *entry = static_cast<const uint8_t *>(typeEntry);
    record.flagX = *reinterpret_cast<const int32_t *>(entry + ENTRY_FLAG_X);
    record.flagY = *reinterpret_cast<const int32_t *>(entry + ENTRY_FLAG_Y);
    record.ownerImage[0] = ownerImage[0];
    record.ownerImage[1] = ownerImage[1];
}

/* 0x434700 (thiscall, one argument: the id; ret 4; not virtual): the index of the id in the id vector at +0x1AC (begin, end +0x1B0),
   or -1. An id of zero or less gives -1 at once (signed). The count is the vector's size in words (0 when begin is null). Each
   word is zero-extended and compared with the id; the first equal word gives its index. */
int32_t game::roles::buildings::CMilitaryBuildingRole::GarrisonIndexOf(int32_t id)
{
    if (id <= 0)
        return -1;
    const uint16_t *begin = idsBegin;
    const int32_t count = begin != nullptr ? static_cast<int32_t>(idsEnd - begin) : 0;
    for (int32_t index = 0; index < count; ++index) {
        if (static_cast<int32_t>(begin[index]) == id)
            return index;
    }
    return -1;
}

CC_THISCALL int32_t S4R_CMilitaryBuildingRole_GarrisonIndexOf(game::roles::buildings::CMilitaryBuildingRole *self, int32_t id)
{
    const int32_t r = self->GarrisonIndexOf(id);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x401CF0 (cdecl, ret 0): thunk to CMilitaryBuildingRole::RangeOfType. The original writes both outs on every path. */
CC_CDECL void S4R_CMilitaryBuildingRole_RangeOfType(uint32_t type, int32_t *count, int32_t *second)
{
    game::roles::buildings::CMilitaryBuildingRole::RangeOfType(type, count, second);
    S4R_NO_TAIL_JUMP();
}

/* 0x401E30 (cdecl, ret 0): thunk to CMilitaryBuildingRole::UpdateTerritory */
CC_CDECL void S4R_CMilitaryBuildingRole_UpdateTerritory(int32_t x, int32_t y)
{
    game::roles::buildings::CMilitaryBuildingRole::UpdateTerritory(x, y);
    S4R_NO_TAIL_JUMP();
}

/* 0x401D60 (cdecl, ret 0): thunk to CMilitaryBuildingRole::MarkOwnedSpiral */
CC_CDECL void S4R_CMilitaryBuildingRole_MarkOwnedSpiral(int32_t x, int32_t y, uint32_t type, uint32_t player)
{
    game::roles::buildings::CMilitaryBuildingRole::MarkOwnedSpiral(x, y, type, player);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMilitaryBuildingRole_StepAndDraw(game::roles::buildings::CMilitaryBuildingRole *self,
    game::simulation::CBuilding *building, game::simulation::DrawRecord *record)
{
    self->game::roles::buildings::CMilitaryBuildingRole::StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

/* 0x401CF0 (cdecl, three arguments; ret 0; static). See the header. Both outs are written on every path. */
void game::roles::buildings::CMilitaryBuildingRole::RangeOfType(uint32_t type, int32_t *count, int32_t *second)
{
    switch (type) {
    case 0x2E: *count = 0xDAB;  *second = 0x25; return;
    case 0x2F: *count = 0xF9F;  *second = 0x28; return;
    case 0x30: *count = 0x1387; *second = 0x2C; return;
    default:   *count = 0;      *second = 0;    return;
    }
}

/* 0x401D60 (cdecl, four arguments; ret 0; static). See the header. The original's EH-free stack slots (the loop counter in the
   caller's argument area) are not reproduced. */
void game::roles::buildings::CMilitaryBuildingRole::MarkOwnedSpiral(int32_t x, int32_t y, uint32_t type, uint32_t player)
{
    int32_t count = 0;
    int32_t second = 0;
    RangeOfType(type, &count, &second);
    if (count <= 0)
        return;
    const int32_t width = game::map::Landscape::Get().Size();
    const int8_t *const spiral = game::movement::WalkTables::Spiral();
    const uint16_t *const cellWords = game::map::Landscape::Get().TerritoryIndex();
    uint8_t *const flags = game::map::Landscape::Get().CellFlags();
    for (int32_t k = 0; k <= count; ++k) {            /* inclusive: count is the last index of the spiral */
        const int32_t px = x + spiral[4 * k];          /* dx at +0 */
        const int32_t py = y + spiral[4 * k + 1];      /* dy at +1 */
        if (static_cast<uint32_t>(py) >= static_cast<uint32_t>(width) || static_cast<uint32_t>(px) >= static_cast<uint32_t>(width))
            continue;
        const int32_t cell = width * py + px;
        const uint16_t word = cellWords[cell];
        const game::map::TileRecord &record = game::map::TileRecord::At(word);
        if (record.OwningPlayer() == player)
            flags[cell] = static_cast<uint8_t>(flags[cell] | 0x80u);
    }
}

namespace {
/* one cell of UpdateTerritory's window, 11 bytes in the original */
struct TerritoryCell {
    static constexpr int kStrongest = 0; /* the largest strength of any player */
    static constexpr int kInfo = 9;      /* the owner, with kKnown (on the map) and kReserved (tile word below 10) */
    static constexpr int kClaimant = 10; /* the player of the largest strength */
    uint8_t value[11];                   /* bytes 1 to 8: the strength of each player */
};
static_assert(sizeof(TerritoryCell) == 11, "TerritoryCell is 11 bytes");

constexpr int32_t kWindowRadius = 50;
constexpr int32_t kWindowSize = 2 * kWindowRadius + 1;
constexpr int32_t kSearchRadius = 100;       /* the buildings looked for around the position */
constexpr int32_t kStrengthBase = 50;        /* the strength at distance 0, and the margin of a building's reach */
constexpr uint32_t kStrengthMax = 0xFE;
constexpr uint32_t kChangeRing = 40;         /* the ring whose cells may change */
constexpr uint8_t kKnown = 0x80;
constexpr uint8_t kReserved = 0x40;
constexpr uint32_t kReservedTiles = 10;
constexpr uint8_t kPlayerBits = 0x3F;
constexpr uint8_t kCellClaimed = 0x80;       /* cell flag: a player has strength on the cell */
constexpr uint8_t kCellSiteFlag = 8;         /* cell flag that makes a change of owner look for a manakopter site */

/* the offsets from the position that stay inside the map's cells 1 .. size - 2 */
int32_t LowOffset(int32_t value, int32_t radius)
{
    return value - radius >= 1 ? -radius : 1 - value;
}

int32_t HighOffset(int32_t value, int32_t radius, int32_t size)
{
    return value + radius <= size - 2 ? radius : size - value - 2;
}
}

/* 0x401E30 (cdecl, x and y; ret 0; static). See the header. The original keeps the window (0x1B653 bytes) in its stack
   frame; here it is a heap block, because the DLL has no stack probe for a frame of that size. */
void game::roles::buildings::CMilitaryBuildingRole::UpdateTerritory(int32_t x, int32_t y)
{
    TerritoryCell *const window = static_cast<TerritoryCell *>(
        HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(TerritoryCell) * kWindowSize * kWindowSize));
    if (window == nullptr)
        return;
    msvc6::UnwindGuard freeWindow([window] { HeapFree(GetProcessHeap(), 0, window); });
    constexpr int32_t kCentre = kWindowRadius * kWindowSize + kWindowRadius;

    const int32_t width = game::map::Landscape::Get().Size();
    const int8_t *const spiral = game::movement::WalkTables::Spiral();

    /* the strengths of the buildings around */
    const int32_t searchLowX = LowOffset(x, kSearchRadius);
    const int32_t searchHighX = HighOffset(x, kSearchRadius, width);
    const int32_t searchHighY = HighOffset(y, kSearchRadius, width);
    for (int32_t dy = LowOffset(y, kSearchRadius); dy <= searchHighY; ++dy) {
        for (int32_t dx = searchLowX; dx <= searchHighX; ++dx) {
            const uint32_t word = game::map::Landscape::Get().CellWords()[(y + dy) * width + x + dx];
            if (word == 0)
                continue;
            const uint32_t id = game::simulation::CObjectList::KindEightIdOrZero(word);
            if (id == 0)
                continue;
            game::simulation::CBuilding *const building =
                static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[id]);
            if (building->role->hasTarget == 0)
                continue;
            int32_t count = 0;
            int32_t reach = 0;
            RangeOfType(building->type, &count, &reach);
            if (count <= 0 || reach + kStrengthBase < game::map::HexDistance(dx, dy))
                continue;
            const uint32_t player = building->Player();
            const int32_t column = dx + kWindowRadius;
            const int32_t row = dy + kWindowRadius;
            if (static_cast<uint32_t>(column) < static_cast<uint32_t>(kWindowSize) && static_cast<uint32_t>(row) < static_cast<uint32_t>(kWindowSize)) {
                TerritoryCell &cell = window[row * kWindowSize + column];
                cell.value[TerritoryCell::kStrongest] = 0xFF;
                cell.value[player] = 0xFF;
                cell.value[TerritoryCell::kClaimant] = static_cast<uint8_t>(player);
            }
            for (int32_t i = 1; i <= count; ++i) {
                const int32_t cellColumn = spiral[4 * i] + column;
                const int32_t cellRow = spiral[4 * i + 1] + row;
                if (static_cast<uint32_t>(cellColumn) >= static_cast<uint32_t>(kWindowSize) || static_cast<uint32_t>(cellRow) >= static_cast<uint32_t>(kWindowSize))
                    continue;
                TerritoryCell &cell = window[cellRow * kWindowSize + cellColumn];
                /* the third byte of the spiral entry is taken off; a result below 0 wraps and counts as the largest */
                uint32_t strength = static_cast<uint32_t>(cell.value[player]) - static_cast<uint8_t>(spiral[4 * i + 2]) + kStrengthBase;
                if (strength > kStrengthMax)
                    strength = kStrengthMax;
                cell.value[player] = static_cast<uint8_t>(strength);
                if (strength > cell.value[TerritoryCell::kStrongest]) {
                    cell.value[TerritoryCell::kStrongest] = static_cast<uint8_t>(strength);
                    cell.value[TerritoryCell::kClaimant] = static_cast<uint8_t>(player);
                }
            }
        }
    }

    /* the present owners of the window's cells that are on the map */
    const int32_t lowX = LowOffset(x, kWindowRadius);
    const int32_t highX = HighOffset(x, kWindowRadius, width);
    const int32_t highY = HighOffset(y, kWindowRadius, width);
    const uint16_t *const tileWords = game::map::Landscape::Get().TerritoryIndex();
    for (int32_t dy = LowOffset(y, kWindowRadius); dy <= highY; ++dy) {
        for (int32_t dx = lowX; dx <= highX; ++dx) {
            const uint32_t word = tileWords[(y + dy) * width + x + dx];
            const uint32_t owner = game::map::TileRecord::At(word).OwningPlayer();
            window[kCentre + dy * kWindowSize + dx].value[TerritoryCell::kInfo] =
                static_cast<uint8_t>(owner | (word < kReservedTiles ? kKnown | kReserved : kKnown));
        }
    }

    /* the changes */
    const int32_t last = game::ai::RingOffsetCount(kChangeRing);
    for (int32_t i = 0; i <= last; ++i) {
        const int32_t dx = spiral[4 * i];
        const int32_t dy = spiral[4 * i + 1];
        const TerritoryCell &cell = window[kCentre + dy * kWindowSize + dx];
        if ((cell.value[TerritoryCell::kInfo] & kKnown) == 0)
            continue;
        const uint32_t owner = cell.value[TerritoryCell::kInfo] & kPlayerBits;
        const uint32_t claimant = cell.value[TerritoryCell::kClaimant] & kPlayerBits;
        const int32_t mapX = x + dx;
        const int32_t mapY = y + dy;
        uint8_t &flags = game::map::Landscape::Get().CellFlags()[mapY * game::map::Landscape::Get().Size() + mapX];
        if (claimant == 0) {
            flags = static_cast<uint8_t>(flags & ~kCellClaimed);
            continue;
        }
        flags = static_cast<uint8_t>(flags | kCellClaimed);
        if ((owner != 0 && cell.value[owner] != 0) || owner == claimant)
            continue;
        if (owner != 0 && (flags & kCellSiteFlag) != 0)
            game::buildings::CBuildingLists::Instance().FindManakopterSite(mapX, mapY, 0);
        game::map::CTiling::Current()->ChangeCellOwner(mapX, mapY, claimant);
    }
}

/* 0x433DA0 (thiscall, one argument, not read; ret 4). See the header. */
void game::roles::buildings::CMilitaryBuildingRole::ReleaseField182Target(uintptr_t unused)
{
    (void)unused;
    const uint32_t id = targetSettlerId;
    if (id == 0)
        return;
    targetSettlerId = 0;
    soundSlots[9].active = 0;
    jobs[9].job = 0;
    jobs[9].counter = 0;
    game::simulation::ObjectBase *const target = game::simulation::CObjectList::Instance()[id];
    target->RemoveFlag(ObjectFlags::Visible);
    void *const child = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(target) + 0x64);
    ((void (CC_THISCALL *)(void *, int32_t))VFUNC(child, 12))(child, 0);
    /* CMapObjectMgr::Kill (thiscall on the manager at 0xA32A2C; the id and 0) */
    static_cast<game::simulation::CMapObjectMgr *>(static_cast<void *>(game::simulation::CMapObjectMgr::Current()))->Kill(id, 0);
}

/* 0x433E00 (thiscall, one argument, not read; ret 4). See the header. */
void game::roles::buildings::CMilitaryBuildingRole::ArmField182Target(uintptr_t unused)
{
    (void)unused;
    if (targetSettlerId == 0)
        return;
    game::simulation::ObjectBase *const target = game::simulation::CObjectList::Instance()[targetSettlerId];
    target->AddFlag(ObjectFlags::Bit16);
    const uint32_t job = soundSlots[9].job;
    soundSlots[9].active = 1;
    jobs[9].job = job;
    jobs[9].counter = 0;
}

/* 0x4336F0 (thiscall, no arguments; ret 0). See the header. The reserved index is the signed byte +0xDF of the type entry. */
void game::roles::buildings::CMilitaryBuildingRole::FillReservedSlot()
{
    const uint8_t *const entry = static_cast<const uint8_t *>(typeEntry);
    const int32_t reserved = static_cast<int8_t>(entry[0xDF]);
    if (reserved < 0)
        return;
    uint16_t *const ids = idsBegin;
    if (ids[reserved] != 0)
        return;
    const int32_t limit = entry[0xDC];
    int32_t best = -1;
    uint32_t bestType = 0;
    for (int32_t i = limit - 1; i >= 0; --i) {
        if (entry[0xE9 + 12 * i] == 0)
            continue;
        const uint32_t id = ids[i];
        if (id == 0)
            continue;
        const uint32_t type = game::simulation::CObjectList::Instance()[id]->type;
        if (type > bestType) {
            bestType = type;
            best = i;
        }
    }
    if (best < 0)
        return;
    const uint16_t moved = ids[best];
    ids[best] = 0;
    ids[reserved] = moved;
    AssignSlot(game::simulation::CObjectList::Instance()[moved], reserved, -2, 0);
}

/* 0x433CF0 (thiscall, the building and the flag; ret 8). See the header. The original reads the building's point48 (+0x48), so
   the argument is a building (CBuilding) and not only an ObjectBase. */
void game::roles::buildings::CMilitaryBuildingRole::AssignField182Target(game::simulation::CBuilding *building, uint8_t flag)
{
    const uint32_t packed = static_cast<uint32_t>(building->point48);
    const uint32_t x = packed & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const uint32_t player = building->Player();
    const uint16_t found = static_cast<uint16_t>(game::simulation::CSettlers::Instance().CreateDoorSettler(x, y, player));
    targetSettlerId = found;
    game::simulation::ObjectBase *const target = game::simulation::CObjectList::Instance()[found];
    void *const role = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(target) + 0x64);
    ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(role, 12))(role, static_cast<uint32_t>(ownerId));
    /* the flags are read after the virtual call, as the original does */
    if (flag == 0) {
        target->AddFlag(ObjectFlags::Bit16);
        const uint32_t job = soundSlots[9].job;
        soundSlots[9].active = 1;
        jobs[9].job = job;
        jobs[9].counter = 0;
    } else {
        target->RemoveFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
        soundSlots[9].active = 0;
        jobs[9].job = 0;
        jobs[9].counter = 0;
    }
}

/* 0x4337C0 (thiscall, no arguments; ret 0). See the header. The cursor is the original's esi (it starts at 0 and is kept across
   the ids); the index i is the loop of the id list. */
void game::roles::buildings::CMilitaryBuildingRole::RefillClassTwoSlots()
{
    const uint8_t *const entry = static_cast<const uint8_t *>(typeEntry);
    const int32_t limit = entry[0xDC];
    int32_t cursor = 0;
    for (int32_t i = 0;; ++i) {
        if (idsBegin == nullptr)
            break;
        const int32_t count = static_cast<int32_t>(idsEnd - idsBegin);
        if (i >= count)
            break;
        const uint16_t id = idsBegin[i];
        if (id == 0)
            continue;
        game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[id];
        if (game::simulation::TypeByteTable::Entries()[obj->type] != 2)
            continue;
        if (cursor >= limit)
            continue;
        int32_t k = cursor;
        bool found = false;
        do {
            const uint8_t flag = entry[0xE9 + 12 * k];
            ++cursor;
            if (flag == 0) {
                found = true;
                break;
            }
            ++k;
        } while (k < limit);
        if (!found)
            continue;
        /* the id is zeroed in its old slot among the first limit words */
        if (limit > 0) {
            for (int32_t m = 0; m < limit; ++m) {
                if (idsBegin[m] == id) {
                    idsBegin[m] = 0;
                    break;
                }
            }
        }
        idsBegin[k] = id;
        AssignSlot(obj, k, -1, 0);
    }
}

/* 0x432710 (thiscall, one argument: a flag byte; ret 4). See the header. */
void game::roles::buildings::CMilitaryBuildingRole::ReleaseField184Target(uint8_t flag)
{
    game::simulation::ObjectBase *const target = game::simulation::CObjectList::Instance()[garrisonSettlerId];
    game::simulation::ObjectBase *const owner = game::simulation::CObjectList::Instance()[ownerId];
    target->CallUnregisterAndHold();
    ((void (CC_THISCALL *)(void *))VFUNC(target, 26))(target);
    target->UnregisterFromLogicUpdate();
    game::roles::GoalTable::SendOwnGoal(target);
    target->RemoveFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
    AssignSlot(target, -1, -1, 0);
    garrisonSettlerId = 0;
    if (flag != 0)
        AssignField182Target(static_cast<game::simulation::CBuilding *>(owner), 0);
}

/* 0x4332C0 (thiscall, one argument: the object; ret 4). See the header. The object is a building in the callers (Slot3). */
void game::roles::buildings::CMilitaryBuildingRole::ReconcileGarrison(game::simulation::ObjectBase *obj)
{
    if (AreaCheckOfObject(obj) != 0)
        return;
    int32_t index = -1;
    bool first = false;
    if (class2SlotCounter > class2Capacity) {
        index = FindGarrisonSlot(0, 1);
        first = index >= 0;
    }
    if (!first && count > class3Capacity)
        index = FindGarrisonSlot(1, 1);
    if (index < 0)
        return;
    ReleaseIdToSettler(static_cast<game::simulation::CBuilding *>(obj), index);
    if (first)
        RefillClassTwoSlots();
    else
        FillReservedSlot();
}

/* the settler table at 0x72C450: 0x455B50 (thiscall, two arguments: the owner id and a number; ret 8), rebuilt as
   CSettlers::ReleasePairedSettler; the answer is the settler's id or 0, and the callers test it against zero. The name is a guess. */
static int32_t SettlerTableCheck(uint32_t ownerId, int32_t number)
{
    return static_cast<int32_t>(game::simulation::CSettlers::ReleasePairedSettler(ownerId, number));
}

/* the settler table at 0x72C450: 0x4558E0 (thiscall, three arguments: the owner id, then a and b; ret 0xC). The original pushes b
   first, so b is the third argument. The name is a guess. */
static int32_t SettlerTableCheckPair(uint32_t ownerId, int32_t a, int32_t b)
{
    return static_cast<int32_t>(game::simulation::CSettlers::Instance().TakeNearestSettler(ownerId, static_cast<uint32_t>(a), static_cast<uint32_t>(b)));
}

/* 0x4329F0 (thiscall, four arguments: the object, an index, a mode and a flag byte; ret 0x10). The name is a guess. The x87 code of
   the original is a single int32 to float store (fild, fstp dword), which is a plain conversion here. The answer is the eax of the
   0x45F540 call that ends the function. See the header. */
int32_t game::roles::buildings::CMilitaryBuildingRole::AssignSlot(game::simulation::ObjectBase *obj, int32_t index, int32_t mode, uint8_t flag)
{
    game::simulation::CSettler *const settler = static_cast<game::simulation::CSettler *>(obj);
    game::roles::ISettlerRole *const role = settler->role;
    const int32_t idx = index >= 0 ? index : static_cast<int32_t>(role->byte2C);
    uint8_t *const entry = static_cast<uint8_t *>(typeEntry);
    uint8_t *const record = entry + 12u * static_cast<uint32_t>(idx);
    if (flag != 0) {
        role->walkX = 0.0f;
        role->walkY = 0.0f;
    } else {
        role->walkX = static_cast<float>(*reinterpret_cast<const int32_t *>(record + 0xE0));
        role->walkY = static_cast<float>(*reinterpret_cast<const int32_t *>(record + 0xE4));
    }
    const int32_t b = mode >= 0 ? mode : static_cast<int32_t>(record[0xE8]);
    if (mode != -2 || role->state == 0x11)
        settler->heading = static_cast<game::map::Heading>(static_cast<uint8_t>(b));
    /* the garrison settler's role is a tower soldier: SetAssignment writes its +0x2C..+0x2E bytes and its lastEventTick */
    game::roles::settlers::CTowerSoldier *const soldier = static_cast<game::roles::settlers::CTowerSoldier *>(role);
    if (flag != 0)
        return static_cast<int32_t>(soldier->SetAssignment(static_cast<uint8_t>(idx), 3u, static_cast<uint8_t>(b)));
    if (record[0xE9] == 0)
        return static_cast<int32_t>(soldier->SetAssignment(static_cast<uint8_t>(idx), 0u, static_cast<uint8_t>(b)));
    const int32_t limit = static_cast<int8_t>(entry[0xDF]);
    return static_cast<int32_t>(soldier->SetAssignment(static_cast<uint8_t>(idx), idx == limit ? 1u : 2u, static_cast<uint8_t>(b)));
}

/* 0x432AE0 (thiscall, two arguments: a value and an unused argument; ret 8). The name is a guess. The jump table at 0x432BE4 has
   five cases (levelIndex - 1 unsigned: 0 to 4) and a default; each gives the low and the high limit (before the factor). */
void game::roles::buildings::CMilitaryBuildingRole::AdjustLevel(int32_t value, int32_t unused)
{
    (void)unused;
    uint8_t *const entry = static_cast<uint8_t *>(typeEntry);
    const int32_t factor = static_cast<int32_t>(entry[0x1F4]);
    const int32_t level100 = static_cast<int32_t>(static_cast<uint32_t>(value) * 100u);
    int32_t low = 0x50;
    int32_t high = 0x64;
    switch (static_cast<uint32_t>(levelIndex - 1)) {
    case 0: low = 0x41; high = 0x64; break;
    case 1: low = 0x32; high = 0x50; break;
    case 2: low = 0x23; high = 0x41; break;
    case 3: low = 0x14; high = 0x32; break;
    case 4: low = 0x00; high = 0x23; break;
    default: break;
    }
    if (level100 < low * factor)
        ++levelIndex;
    if (level100 >= high * factor)
        --levelIndex;
    if (levelActive == 0 && levelIndex != 0) {
        levelActive = 1;
        levelPeriod = static_cast<int32_t>(S4R_GfxResourceFrames(resources::CGfxManager::Current(), 0x4Fu));
        cycle = 0;
        level = 0;
    }
    if (level100 >= 100 * factor) {
        levelActive = 0;
        levelIndex = 0;
    }
}

/* 0x434680 (thiscall, two arguments: a record flag and a flag that skips garrisonSettlerId; ret 8; returns the index or -1). The name is a
   guess. Walks the id list from its last index (the count is the byte count over 2) down to 0. */
int32_t game::roles::buildings::CMilitaryBuildingRole::FindGarrisonSlot(uint8_t recordFlag, uint8_t skipField184)
{
    const uint8_t *const entry = static_cast<const uint8_t *>(typeEntry);
    int32_t count = 0;
    if (idsBegin != nullptr)
        count = static_cast<int32_t>(idsEnd - idsBegin);
    for (int32_t i = count - 1; i >= 0; --i) {
        if (entry[0xE9 + 12 * i] == recordFlag && idsBegin[i] != 0) {
            if (skipField184 == 0 || idsBegin[i] != garrisonSettlerId)
                return i;
        }
    }
    return -1;
}

/* 0x4338D0 (thiscall, one argument: the object; ret 4). The name is a guess. See the header. The cond flags are read in the order of
   the original: the first counters are read once, then the checks run. */
void game::roles::buildings::CMilitaryBuildingRole::UpdateGarrisonCounters(game::simulation::ObjectBase *obj)
{
    const uint32_t id = ownerId;
    const bool c1 = (static_cast<int32_t>(count) + class2SlotCounter) == 0;
    const bool b1 = (static_cast<int32_t>(class3ClassCounter) + class2ClassCounter) == 0;
    const bool b2 = (static_cast<int32_t>(class3Capacity) + class2Capacity) == 0;
    const bool bl = b1 && b2 && c1;
    if ((static_cast<int32_t>(class2ClassCounter) + class2SlotCounter < class2Capacity) || bl) {
        const bool fail = SettlerTableCheck(id, 2) != 0 || SettlerTableCheckPair(id, 0x1F, 0x14) != 0
            || SettlerTableCheckPair(id, 0x1E, 0x14) != 0 || SettlerTableCheckPair(id, 0x1D, 0x14) != 0
            || SettlerTableCheckPair(id, 0x1F, 0x28) != 0 || SettlerTableCheckPair(id, 0x1E, 0x28) != 0
            || SettlerTableCheckPair(id, 0x1D, 0x28) != 0 || SettlerTableCheckPair(id, 0x1F, 0x50) != 0
            || SettlerTableCheckPair(id, 0x1E, 0x50) != 0 || SettlerTableCheckPair(id, 0x1D, 0x50) != 0;
        if (fail) {
            ++class2ClassCounter;
            if (bl)
                class2Capacity = 1;
        }
    }
    const bool bl2 = (class2ClassCounter == 0) && bl;
    if ((static_cast<int32_t>(class3ClassCounter) + count < class3Capacity) || bl2) {
        const bool fail2 = SettlerTableCheck(id, 3) != 0 || SettlerTableCheckPair(id, 0x22, 0x14) != 0
            || SettlerTableCheckPair(id, 0x21, 0x14) != 0 || SettlerTableCheckPair(id, 0x20, 0x14) != 0
            || SettlerTableCheckPair(id, 0x22, 0x28) != 0 || SettlerTableCheckPair(id, 0x21, 0x28) != 0
            || SettlerTableCheckPair(id, 0x20, 0x28) != 0 || SettlerTableCheckPair(id, 0x22, 0x50) != 0
            || SettlerTableCheckPair(id, 0x21, 0x50) != 0 || SettlerTableCheckPair(id, 0x20, 0x50) != 0;
        if (fail2) {
            ++class3ClassCounter;
            if (bl2)
                class3Capacity = 1;
        }
    }
    if (c1 && (static_cast<int32_t>(class2ClassCounter) + class3ClassCounter == 0)) {
        if (static_cast<uint32_t>(obj->Player()) == static_cast<uint32_t>(game::CPlayerManager::LocalPlayer())) {
            const uint32_t packed = static_cast<uint32_t>(static_cast<int>(obj->pos));
            const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
            const int32_t y = static_cast<int32_t>(packed) >> 16;
            game::CTextMsgHandler::ShowMessageAt(0x99D, static_cast<int32_t>(obj->Player()), x, y);
        }
    }
}

/* 0x433E70 (thiscall, no arguments; ret 0). The name is a guess. Two searches of the id list (the records with flag 0 first, then
   the records with flag 1, which also clear field17C when nothing is found) pick the id and the index; garrisonSettlerId takes the id.
   Phase B (an id found) sends the object of the id to the free direction (AssignSlot with flag 1). Phase A (no id) walks the
   NeighbourWalk cells around the owner's point48 and takes the first settler of class 2 or 3 with the flag 0x2000 whose player
   bit is in the owner's word at 0x807724. The walk object and the cell reads follow the original's frame. See the header. */
void game::roles::buildings::CMilitaryBuildingRole::SeekGarrisonTarget()
{
    game::simulation::ObjectBase *const owner = game::simulation::CObjectList::Instance()[ownerId];
    const uint8_t *const entry = static_cast<const uint8_t *>(typeEntry);
    const int32_t limit = static_cast<int32_t>(entry[0xDC]);
    int32_t index = -1;
    uint32_t id = 0;
    bool found = false;
    for (int32_t i = limit - 1; i >= 0; --i) {
        if (entry[0xE9 + 12 * i] == 0 && idsBegin[i] > 0) {
            id = idsBegin[i];
            index = i;
            found = true;
            break;
        }
    }
    if (!found) {
        class2SlotCounter = 0;
        for (int32_t i = limit - 1; i >= 0; --i) {
            if (entry[0xE9 + 12 * i] != 0 && idsBegin[i] > 0) {
                id = idsBegin[i];
                index = i;
                found = true;
                break;
            }
        }
        if (!found)
            count = 0;
    }
    garrisonSettlerId = static_cast<uint16_t>(id);

    game::simulation::CBuilding *const building = static_cast<game::simulation::CBuilding *>(owner);
    const int32_t point48 = building->point48;
    const uint32_t owner48 = static_cast<uint32_t>(point48);
    const int32_t width = game::map::Landscape::Get().Size();

    if (static_cast<int32_t>(id) > 0) {
        /* Phase B */
        game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[id];
        const int32_t cell = (point48 >> 16) * width + static_cast<int32_t>(owner48 & 0xFFFFu);
        uint8_t *const flagMap = game::map::Landscape::Get().CellFlags();
        int32_t dir = 2;
        for (int32_t j = 5; j >= 0; --j) {
            const int32_t offset = game::movement::WalkTables::NearOffsets()[j];
            if ((flagMap[cell + offset] & 1) == 0) {
                dir = j;
                break;
            }
        }
        ((void (CC_THISCALL *)(void *))VFUNC(obj, 26))(obj);
        obj->UnregisterFromLogicUpdate();
        obj->RemoveFlag(ObjectFlags::ClassMask | ObjectFlags::Bit17);
        obj->AddFlag(game::simulation::ClassValue(game::simulation::ObjectClass::Garrison) | ObjectFlags::Visible | ObjectFlags::Bit16);
        obj->CallSetPosAndRegister(static_cast<int32_t>(owner48));
        game::roles::GoalTable::SendOwnGoal(obj);
        AssignSlot(obj, index, dir, 1);
        return;
    }

    /* Phase A */
    hasTarget = 0;
    const uint32_t ownerPlayer = static_cast<uint32_t>(owner->Player());
    const uint32_t P = game::ai::AIMaskTables::SearchMasks()[ownerPlayer];
    game::map::NeighbourWalk walk = {0, static_cast<int32_t>(owner48 & 0xFFFFu), point48 >> 16,
                                     static_cast<int32_t>(game::roles::buildings::CMilitaryBuildingRole::NeighbourWalkLimit())};
    const uint16_t *const objectIds = game::map::Landscape::Get().CellWords();
    int32_t x = 0;
    int32_t y = 0;
    while (walk.Step(&x, &y)) {
        const uint16_t cellId = objectIds[y * width + x];
        const uint32_t settlerId = cellId > 0 ? game::simulation::CObjectList::KindOneIdOrZero(cellId) : 0u;
        if (settlerId == 0)
            continue;
        game::simulation::ObjectBase *const settler = game::simulation::CObjectList::Instance()[settlerId];
        const game::simulation::ObjectClass cls = settler->FlagClass();
        if (cls != game::simulation::ObjectClass::Swordsman && cls != game::simulation::ObjectClass::Bowman)
            continue;
        if (settler->HasNoFlag(ObjectFlags::SettlerGoal) || settler->HasFlag(ObjectFlags::Bit5))
            continue;
        const int32_t settlerBit = static_cast<int32_t>(1u << static_cast<uint32_t>(settler->Player())) >> 1;
        if ((P & static_cast<uint32_t>(settlerBit)) == 0)
            continue;
        if (cls == game::simulation::ObjectClass::Civilian) {
            /* not reached: the class is 2 or 3 here; kept as the original's branch */
            AssignField182Target(building, 0);
            return;
        }
        AssignField182Target(building, 1);
        ReleaseBuildingObjects(building);
        class3Capacity = 0;
        class2Capacity = 0;
        TryReservePlace(static_cast<int32_t>(cls), 0);
        game::simulation::CSettlers::ReleaseSettlerToBuilding(ownerId, settlerId);
        return;
    }
    AssignField182Target(building, 0);
}

/* 0x4347D0 (thiscall, one argument: the building; ret 4). See the header. */
void game::roles::buildings::CMilitaryBuildingRole::ReleaseBuildingObjects(game::simulation::CBuilding *building)
{
    game::tasks::CEntityEvent event;
    event.event = 9;
    event.type = 0;
    event.data0 = static_cast<int>(ownerId);
    event.data1 = 0;
    event.data2 = 0;
    building->objects.NotifyEach(reinterpret_cast<uint32_t>(&event));
    game::simulation::NotifyObjectIdsAndClear(&building->objects);
    class3ClassCounter = 0;
    class2ClassCounter = 0;
}

/* 0x433180 (thiscall, two arguments: the class and the flag byte; ret 8; bool in al). See the header. */
bool game::roles::buildings::CMilitaryBuildingRole::TryReservePlace(int32_t cls, uint8_t testOnly)
{
    const uint8_t *const entry = static_cast<const uint8_t *>(typeEntry);
    if (cls == static_cast<int32_t>(game::simulation::ObjectClass::Bowman)) {
        const int32_t limit = entry[0xDE];
        if (class3Capacity >= limit || static_cast<int32_t>(count) + class3ClassCounter >= limit)
            return false;
        if (testOnly == 0) {
            class3Capacity = static_cast<uint8_t>(class3Capacity + 1);
            class3ClassCounter = static_cast<uint8_t>(class3ClassCounter + 1);
        }
        return true;
    }
    if (cls == static_cast<int32_t>(game::simulation::ObjectClass::Swordsman)) {
        const int32_t limit = entry[0xDD];
        if (class2Capacity >= limit || static_cast<int32_t>(class2SlotCounter) + class2ClassCounter >= limit)
            return false;
        if (testOnly == 0) {
            class2Capacity = static_cast<uint8_t>(class2Capacity + 1);
            class2ClassCounter = static_cast<uint8_t>(class2ClassCounter + 1);
        }
        return true;
    }
    return false;
}

/* 0x4335C0 (thiscall, two arguments: the building and the index in the id list; ret 8; void). See the header. */
void game::roles::buildings::CMilitaryBuildingRole::ReleaseIdToSettler(game::simulation::CBuilding *building, int32_t index)
{
    const uint16_t id = idsBegin[index];
    idsBegin[index] = 0;
    if (static_cast<const uint8_t *>(typeEntry)[0xE9 + 12 * index] == 0)
        class2SlotCounter = static_cast<uint8_t>(class2SlotCounter - 1);
    else
        count = static_cast<uint8_t>(count - 1);

    game::simulation::ObjectBase *const settler = game::simulation::CObjectList::Instance()[id];
    /* the byte table at 0x72E0B4 (no name yet) gives the class of the settler's type; it goes to the low nibble of the flags */
    const uint32_t cls = game::simulation::TypeByteTable::Entries()[settler->type];
    ((void (CC_THISCALL *)(void *))VFUNC(settler, 26))(settler);
    settler->UnregisterFromLogicUpdate();
    settler->RemoveFlag(ObjectFlags::ClassMask);
    settler->AddFlag(static_cast<ObjectFlags>(cls) | ObjectFlags::Bit16 | ObjectFlags::Bit17);

    /* a new role of the settler's race and type; the settler takes it (AssignFleeRole owns it) */
    void *const role = game::simulation::CSettlers::CreateRole(static_cast<int32_t>(settler->Race()), static_cast<int32_t>(settler->type));
    static_cast<game::simulation::CSettler *>(settler)->AssignFleeRole(role != nullptr ? 1u : 0u,
                                                                      reinterpret_cast<game::roles::ISettlerRole *>(role));

    const int32_t point48 = building->point48;
    game::simulation::CSettlers::Instance().Report(static_cast<int32_t>(id), point48 & 0xFFFF, point48 >> 16);
    settler->Reregister();
    settler->RemoveFlag(ObjectFlags::Held);
    settler->AddFlag(ObjectFlags::Visible | ObjectFlags::Selectable);
    game::ai::CAIMain::Current()->Event(0x15, static_cast<int>(settler->Player()), static_cast<int>(id), static_cast<int>(building->id));
}

/* 0x432430 (thiscall, two arguments: the building and the settler's id; ret 8; bool in al). See the header. */
bool game::roles::buildings::CMilitaryBuildingRole::ApproachSettler(game::simulation::CBuilding *building, uint32_t id)
{
    game::simulation::ObjectBase *const other = game::simulation::CObjectList::Instance()[id];
    if (other->Race() == game::RaceKind::DarkTribe)
        return true;
    hasTarget = 1;
    const int32_t x = building->pos.X();
    const int32_t y = building->pos.Y();
    if (game::roles::buildings::CMilitaryBuildingRole::DebugTraceFlag() != 0) {
        /* the debug trace: x, y, the type and the player of the building (0x401D60, cdecl) */
        MarkOwnedSpiral(x, y, building->type, building->Player());
        return false;
    }

    ReleaseField182Target(reinterpret_cast<uintptr_t>(building));
    const uint32_t player = building->Player();
    const uint32_t local = static_cast<uint32_t>(game::CPlayerManager::LocalPlayer());
    if (player == other->Player()) {
        /* the same owner: the AI manager's slot 11 (10, the owner, the building's id, 0), then the event 0x2BD */
        game::ai::CAIMain::Current()->Event(0x0A, static_cast<int>(player), static_cast<int>(building->id), 0);
        engine::CEvn_Logic event(0x2BDu, building->id, static_cast<uint8_t>(player));
        engine::IEventEngine *const events = engine::IEventEngine::Current();
        if (events != nullptr)
            events->SendAMessage(event);
    } else {
        /* another owner: the building's id is marked (0x476030, cdecl), the message 0x99E for the local player, the event 0x2BF */
        game::simulation::CObjectList::AssignSerialIfUnmarked(static_cast<int>(building->id));
        if (player == local)
            game::CTextMsgHandler::ShowMessageAt(0x99E, static_cast<int>(player), x, y);
        engine::CEvn_Logic event(0x2BFu, building->id, static_cast<uint8_t>(player));
        engine::IEventEngine *const events = engine::IEventEngine::Current();
        if (events != nullptr)
            events->SendAMessage(event);

        const uint32_t otherPlayer = other->Player();
        if (player == local)
            game::CInputProcessor::Instance().RemoveId(static_cast<int>(building->id));
        /* the building lists (CBuildingLists, 0x6E4F80) give the building to the other player (0x4282D0, ChangeOwner) */
        game::buildings::CBuildingLists::Instance().ChangeOwner(static_cast<uint32_t>(building->id), static_cast<int32_t>(otherPlayer));

        /* the footprint is walked and marked again; the cell of the position gets the building's id */
        const int32_t cell = y * game::map::Landscape::Get().Size() + x;
        game::map::Landscape::Get().CellWords()[cell] = 0;
        building->FootprintWalk();
        UpdateTerritory(x, y);
        building->MarkFootprint();
        game::map::Landscape::Get().CellWords()[cell] = building->id;

        /* the statistic 0x4BA2A0 (thiscall on 0x795938: the other player, the player, the type) and the AI slot 11 (3, ...) */
        game::statistics::CStatistic::Instance().CountPlayerKindPair(otherPlayer, player, building->type);
        game::ai::CAIMain::Current()->Event(0x03, static_cast<int>(otherPlayer), static_cast<int>(building->id), static_cast<int>(player));
    }

    UpdateTerritory(x, y);
    AssignField182Target(building, 0);
    return false;
}

CC_THISCALL void S4R_CMilitaryBuildingRole_ReleaseBuildingObjects(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->ReleaseBuildingObjects(static_cast<game::simulation::CBuilding *>(obj));
}

CC_THISCALL bool S4R_CMilitaryBuildingRole_ReserveClassPlace(game::roles::buildings::CMilitaryBuildingRole *self, int32_t cls)
{
    const bool result = self->ReserveClassPlace(cls);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL bool S4R_CMilitaryBuildingRole_TryReservePlace(game::roles::buildings::CMilitaryBuildingRole *self, int32_t cls, uint8_t testOnly)
{
    return self->TryReservePlace(cls, testOnly);
}

CC_THISCALL void S4R_CMilitaryBuildingRole_ReleaseIdToSettler(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj, int32_t index)
{
    self->ReleaseIdToSettler(static_cast<game::simulation::CBuilding *>(obj), index);
}

CC_THISCALL bool S4R_CMilitaryBuildingRole_ApproachSettler(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj, uint32_t id)
{
    return self->ApproachSettler(static_cast<game::simulation::CBuilding *>(obj), id);
}

CC_THISCALL int32_t S4R_CMilitaryBuildingRole_AssignSlot(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj, int32_t index, int32_t mode, uint8_t flag)
{
    const int32_t result = self->AssignSlot(obj, index, mode, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMilitaryBuildingRole_AdjustLevel(game::roles::buildings::CMilitaryBuildingRole *self, int32_t value, int32_t unused)
{
    self->AdjustLevel(value, unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int32_t S4R_CMilitaryBuildingRole_FindGarrisonSlot(game::roles::buildings::CMilitaryBuildingRole *self, uint8_t recordFlag, uint8_t skipField184)
{
    const int32_t r = self->FindGarrisonSlot(recordFlag, skipField184);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CMilitaryBuildingRole_UpdateGarrisonCounters(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->UpdateGarrisonCounters(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMilitaryBuildingRole_SeekGarrisonTarget(game::roles::buildings::CMilitaryBuildingRole *self)
{
    self->SeekGarrisonTarget();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMilitaryBuildingRole_ReleaseField182Target(game::roles::buildings::CMilitaryBuildingRole *self, uintptr_t unused)
{
    self->ReleaseField182Target(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMilitaryBuildingRole_ArmField182Target(game::roles::buildings::CMilitaryBuildingRole *self, uintptr_t unused)
{
    self->ArmField182Target(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMilitaryBuildingRole_FillReservedSlot(game::roles::buildings::CMilitaryBuildingRole *self)
{
    self->FillReservedSlot();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMilitaryBuildingRole_AssignField182Target(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::CBuilding *building, uint8_t flag)
{
    self->AssignField182Target(building, flag);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMilitaryBuildingRole_RefillClassTwoSlots(game::roles::buildings::CMilitaryBuildingRole *self)
{
    self->RefillClassTwoSlots();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMilitaryBuildingRole_ReleaseField184Target(game::roles::buildings::CMilitaryBuildingRole *self, uint8_t flag)
{
    self->ReleaseField184Target(flag);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMilitaryBuildingRole_ReconcileGarrison(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->ReconcileGarrison(obj);
    S4R_NO_TAIL_JUMP();
}

/* 0x431D70 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream (0x428D70)
   runs first (state -1 to 0; no guard yet). Then the allocator byte of the vector at +0x198 (the low byte of the stream argument slot,
   uninitialized) is stored as 0 here and never read; the vectors at +0x198 and +0x1A8 are cleared, and their guards (state 2 of the
   original: the id vector, then the buffer, each freed as the original's vector destructor 0x41E3C0 does) are set before the vptr
   (0x5C4B9C). The version must be at least 1 (else the invalid-map exception). Then the bytes +0x17C to +0x181 (each read as a short,
   the low byte kept), the words +0x182 and +0x184; the dword +0x188 when the version is 2 or more; the bool +0x190, the int +0x194 and the
   int +0x18C when it is 3 or more. The first vector: the count (unsigned) and that many words written through its begin (the original
   has no resize before this loop, so a count above 0 writes through the null begin, as the original does). The second vector: the count,
   then each word is appended at its end (SUShortVector::InsertN with one value, 0x41E3F0). */
game::roles::buildings::CMilitaryBuildingRole *game::roles::buildings::CMilitaryBuildingRole::ConstructForLoad(msvc6::IStream &stream)
{
    LoadFromStream(stream);

    ctorFlag = 0; /* the uninitialized allocator byte of the buffer vector; never read */
    buffer19C = nullptr;
    buffer19CEnd = 0;
    buffer19CCap = 0;
    ctorFlag2 = 0; /* the uninitialized allocator byte of the id vector; never read */
    idsBegin = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
    msvc6::UnwindGuard onBuffer([this] {
        CALL_OPERATOR_DELETE(buffer19C);
        buffer19C = nullptr;
        buffer19CEnd = 0;
        buffer19CCap = 0;
    });
    msvc6::UnwindGuard onIds([this] {
        CALL_OPERATOR_DELETE((void *)idsBegin);
        idsBegin = nullptr;
        idsEnd = nullptr;
        idsCap = nullptr;
    });

    unsigned version = 0;
    stream >> (&version);
    if (version < 1)
        game::persistence::ThrowInvalidEntityVersion();

    short value = 0;
    stream >> (&value);
    count = static_cast<uint8_t>(value);
    stream >> (&value);
    class2SlotCounter = static_cast<uint8_t>(value);
    stream >> (&value);
    class3ClassCounter = static_cast<uint8_t>(value);
    stream >> (&value);
    class2ClassCounter = static_cast<uint8_t>(value);
    stream >> (&value);
    class3Capacity = static_cast<uint8_t>(value);
    stream >> (&value);
    class2Capacity = static_cast<uint8_t>(value);
    stream >> (&targetSettlerId);
    stream >> (&garrisonSettlerId);

    if (version >= 2) {
        unsigned dword = 0;
        stream >> (&dword);
        field188 = static_cast<int32_t>(dword);
    }
    if (version >= 3) {
        bool flag = false;
        stream >> (&flag);
        levelActive = flag ? 1 : 0;
        stream >> (&levelPeriod);
        stream >> (&levelIndex);
    }

    unsigned n1 = 0;
    stream >> (&n1);
    for (unsigned i = 0; i < n1; ++i)
        stream >> (static_cast<uint16_t *>(buffer19C) + i);

    unsigned n2 = 0;
    stream >> (&n2);
    for (unsigned i = 0; i < n2; ++i) {
        uint16_t id = 0;
        stream >> (&id);
        InsertOneWord(&ctorFlag2, idsEnd, id);
    }

    onIds.Dismiss();
    onBuffer.Dismiss();
    return this;
}

/* 0x431D70 (thiscall, one argument: the stream; ret 4; returns this): thunk to CMilitaryBuildingRole::ConstructForLoad */
game::roles::buildings::CMilitaryBuildingRole *CC_THISCALL S4R_CMilitaryBuildingRole_ConstructForLoad(game::roles::buildings::CMilitaryBuildingRole *self, void *stream)
{
    game::roles::buildings::CMilitaryBuildingRole *result = (::new (self) game::roles::buildings::CMilitaryBuildingRole)->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
