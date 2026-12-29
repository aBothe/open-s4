/* CStorageBuildingRole.cpp - CStorageBuildingRole (CStorageBuildingRole.hpp): 0x439DE0 (slot 2, the scalar deleting destructor),
   0x439E00 (its body), 0x439D90 (slot 0), 0x43A3D0 (slot 3), 0x439DC0 (slot 10), 0x439DB0 (slot 13), 0x43A790 (slot 17),
   0x439DD0 (slot 23), 0x439DA0 (slot 28), 0x43A020 (slot 1, the dump), 0x43A400 (slot 5), 0x43A2C0 (slot 7),
   0x43A310 (slot 8, Slot8), 0x43A6F0 (slot 14, FindPileIdForKey), 0x43AE10 (SumForKey). Not rebuilt: see the header. */
#include "game/info/CStorageInfo.hpp"
#include "game/map/TileRecord.hpp"
#include "s4.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CStorageBuildingRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/CPile.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/roles/buildings/BuildingFootprintTable.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/buildings/BuildingFootprint.hpp"
#include "game/objects/CBuilding.hpp"
#include "resources/CGfxManager.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "engine/IEventEngine.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/info/CStorageSideBarInfo.hpp"
#include "game/roles/piles/CTradePileRole.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/tasks/TaskEntryList.hpp"
#include "game/CPlayerManager.hpp"
#include "util/ByteRanges.hpp"
#include "util/SUShortVector.hpp"
#include "game/map/Landscape.hpp"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"

using game::simulation::ObjectFlags;

/* game globals and original functions */
#define STORAGE_KIND           0xC                                      /* the kind number of the storage (slot 28) */
#define STORAGE_TASK_SLOT22    22                                       /* the role's virtual slot called by slot 3 */
#define STORAGE_OBJECT_TASK    14                                       /* the task the object gets from slot 3 */
#define STORAGE_FOOTPRINT_SIZE 0x350u                                   /* the size of a footprint record */
#define STORAGE_RECORDS        0x218u                                   /* the out block's offset of the records of slot 5 */
#define STORAGE_FOOTPRINT_KIND 83u                                      /* the index step of the object's kind (byte +0x20 & 0xF) */

namespace game {
namespace roles {
namespace buildings {

/* 0x439E00 (thiscall, no arguments; ret 0): the destructor body */
CStorageBuildingRole::~CStorageBuildingRole()
{
    CALL_OPERATOR_DELETE((void *)ids);
    ids = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
}

/* 0x439DE0 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2 */
game::roles::IBuildingRole *CStorageBuildingRole::ScalarDeleting(unsigned flags)
{
    this->CStorageBuildingRole::~CStorageBuildingRole();
    if (flags & 1)
        CALL_OPERATOR_DELETE((void *)this);
    return this;
}

/* 0x439D90 (thiscall, no arguments; ret 0): virtual slot 0 */
int CStorageBuildingRole::TypeId()
{
    return CStorageBuildingRole::GlobalTypeId();
}

/* 0x43A3D0 (thiscall, one argument: the object; ret 4): virtual slot 3 */
void CStorageBuildingRole::StartObjectTask(game::simulation::ObjectBase *object)
{
    if (object->HasFlag(ObjectFlags::Selected))
        CallSlot22(object, 1);
    object->RegisterForLogicUpdate(STORAGE_OBJECT_TASK); /* 0x470C70 */
}

/* 0x439DC0 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CStorageBuildingRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x439E40 (thiscall, no arguments; ret 0): virtual slot 11. An owner id of 0 gives true at once. Otherwise the owner object
   (CObjectList) gives its sector through 0x4202D0, the cell is the entry of 0x7798A4, and 0x49B2D0 gets (the owner id, j) for
   j = 1 to 42; its results are not used. Returns true. */
bool CStorageBuildingRole::Slot11()
{
    if (ownerId == 0)
        return true;
    void *object = game::simulation::CObjectList::Instance()[ownerId];
    const uint32_t sector = static_cast<game::simulation::CBuilding *>(object)->CellRecordHighWord();
    void *cell = game::ecosector::CEcoSectorManager::Instance().slots[sector];
    for (int j = 1; j < 0x2B; ++j)
        static_cast<game::ecosector::CEcoSector *>(cell)->RemoveOwnerKeyEntry(ownerId, static_cast<uint32_t>(j));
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
    s << (char)(' ') << (int)currentKey << (char)(' ');
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    s << (char)(' ') << (unsigned)(0x2B) << (char)(' ');
    for (int i = 0; i < 0x2B; i++)
        s << (char)(' ') << (int)keyStates[i] << (char)(' ');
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
   of CObjectList at that index, when its byte +0x49 is 1, gets its record (0x41A2A0, the record pointer, then 0x10 more
   bytes) from +0x218 of the out block onward. The byte +0x49 and the out block's layout are not named yet. */
void game::roles::buildings::CStorageBuildingRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    DrawBuilding(building, record);
    game::simulation::DrawRecord::PileImage *next = record.piles;
    AddListedRecords(ids, idsEnd, next);
}

/* 0x43A2C0 (thiscall, one argument: the object; ret 4): virtual slot 7. Sets the footprint record (see the header); then the
   sector word of the object (0x4202D0) goes to 0x43AED0, the original that fills the id vector (not rebuilt). */
void CStorageBuildingRole::SelectFootprint(game::simulation::ObjectBase *obj)
{
    const game::RaceKind kind = obj->Race();
    uint16_t word0C = obj->type;
    uint32_t index = STORAGE_FOOTPRINT_KIND * static_cast<unsigned>(kind) + word0C;
    footprint = BuildingFootprintTable::Records() + STORAGE_FOOTPRINT_SIZE * index;
    const uint32_t sector = static_cast<game::simulation::CBuilding *>(obj)->CellRecordHighWord();
    RefreshSectorEntries(sector);
}

/* 0x43A310 (thiscall, no arguments; ret 0): virtual slot 8. The base step 0x4295A0 runs on the role. The owner object (the table
   entry of ownerId, kept only when its kind is a building, else null) gives its cell through 0x420290. The sector of the cell
   (the table at 0x681DFC), the cell list (the entry of 0x9040FC for the sector, its high word indexes 0x7798A4) gets the
   clean-up 0x49C8A0 with ownerId. Then for each index 1 to 42 whose byte in keyStates is not 0, the cell list gets 0x49B0D0 when
   the owner has flag 0x1000 (Working), else 0x49B2D0, with (ownerId, index). A null owner crashes in 0x420290, as the original does. */
void CStorageBuildingRole::Slot8()
{
    BaseSlot8();

    game::simulation::ObjectBase *owner = game::simulation::CObjectList::Instance()[ownerId];
    if (owner == nullptr || owner->kind != game::simulation::ObjectKind::Building)
        owner = nullptr;
    const int32_t cell = static_cast<game::simulation::CBuilding *>(owner)->CellOfPoint4C();

    const uint16_t sector = game::map::Landscape::Get().TileIds()[cell];
    const game::map::TileRecord &record = game::map::TileRecord::At(sector);
    void *cellList = game::ecosector::CEcoSectorManager::SectorSlot(record.EcoSectorIndex());
    static_cast<game::ecosector::CEcoSector *>(cellList)->CleanUpBuildingNeed(ownerId);

    const bool bit12 = game::simulation::CObjectList::Instance()[ownerId]->HasFlag(ObjectFlags::Working);
    for (int32_t j = 1; j < 0x2B; ++j) {
        if (keyStates[j] == 0)
            continue;
        if (bit12)
            static_cast<game::ecosector::CEcoSector *>(cellList)->AddOwnerKeyEntry(ownerId, static_cast<uint32_t>(j));
        else
            static_cast<game::ecosector::CEcoSector *>(cellList)->RemoveOwnerKeyEntry(ownerId, static_cast<uint32_t>(j));
    }
}

/* 0x43A6F0 (thiscall, one argument: the key; ret 4): virtual slot 14. A key outside 0 to 42 gives 0. Each listed id (the vector at
   +0x1B0) is read in order while the footprint's count (byte +0x39, signed) allows: its object must be a pile (kind 0x10; a null
   or other object is used as null, which crashes, as the original does), its slot 15 must give the key, its slot 10 value must be
   below 8, and the pile's reservedRoomCount must be below 8 minus that value. The first such id is the answer; 0 when none. */
uint32_t CStorageBuildingRole::FindPileIdForKey(int32_t key)
{
    if (key < 0 || key >= 0x2B)
        return 0;
    for (int32_t i = 0; i < static_cast<int8_t>(static_cast<uint8_t *>(footprint)[0x39]); ++i) {
        game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[ids[i]];
        if (pile == nullptr || pile->kind != game::simulation::ObjectKind::Pile)
            pile = nullptr;
        const int32_t slot15 = static_cast<int32_t>(static_cast<game::simulation::CPile *>(pile)->GetPileKind());
        if (slot15 != key)
            continue;
        const int32_t health = static_cast<int32_t>(static_cast<game::simulation::CPile *>(pile)->GetAmountByte());
        if (health >= game::simulation::CPile::kCapacity)
            continue;
        if (static_cast<int32_t>(static_cast<game::simulation::CPile *>(pile)->reservedRoomCount) < game::simulation::CPile::kCapacity - health)
            return ids[i];
    }
    return 0;
}

/* 0x43AE10 (thiscall, one argument: the key; ret 4; not virtual). The loop is the one of FindPileIdForKey (the footprint count, the
   ids at +0x1B0, the kind 0x10 test). The role of the pile (+0x58) goes to 0x41CB60 once; state 0 adds 8 with no key test; states 1
   and 2 add 8 - reservedRoomCount - slot 10 (unsigned, wrapping as the original does) when slot 15 equals the key. The original's second call of
   0x41CB60 (for state 2) is a plain read and is not repeated here. The null pile is read at +0x58 (a crash, kept). */
uint32_t CStorageBuildingRole::SumForKey(int32_t key)
{
    uint32_t sum = 0;
    for (int32_t i = 0; i < static_cast<int8_t>(static_cast<uint8_t *>(footprint)[0x39]); ++i) {
        game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[ids[i]];
        if (pile == nullptr || pile->kind != game::simulation::ObjectKind::Pile)
            pile = nullptr;
        game::simulation::CPile *const cpile = static_cast<game::simulation::CPile *>(pile);
        /* 0x41CB60 (thiscall, no arguments; ret 0): the state of the pile role (the dword at +8 of the role) */
        const uint32_t state = reinterpret_cast<game::roles::piles::CTradePileRole *>(cpile->role)->State();
        if (state == 0) {
            sum += game::simulation::CPile::kCapacity;
        } else if (state == 1 || state == 2) {
            if (static_cast<int32_t>(static_cast<game::simulation::CPile *>(pile)->GetPileKind()) == key) {
                const uint32_t reservedRoomCount = static_cast<uint32_t>(cpile->reservedRoomCount);
                const uint32_t slot10 = static_cast<game::simulation::CPile *>(pile)->GetAmountByte();
                sum += game::simulation::CPile::kCapacity - reservedRoomCount - slot10;
            }
        }
    }
    return sum;
}

/* 0x43ADA0 (thiscall, no arguments; ret 0; returns eax): the first listed id whose pile's role state is 0 (see the header). The
 * object's kind is tested through the byte +0xA (ObjectKind::Pile); a missing pile reads the role at address 0x58 as the original does. */
uint32_t CStorageBuildingRole::FindIdWithStateZero()
{
    for (int32_t i = 0; i < static_cast<int8_t>(static_cast<uint8_t *>(footprint)[0x39]); ++i) {
        game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[ids[i]];
        if (pile == nullptr || pile->kind != game::simulation::ObjectKind::Pile)
            pile = nullptr;
        game::simulation::CPile *const cpile = static_cast<game::simulation::CPile *>(pile);
        /* 0x41CB60 (thiscall, no arguments; ret 0): the state of the pile role (the dword at +8 of the role) */
        const uint32_t state = reinterpret_cast<game::roles::piles::CTradePileRole *>(cpile->role)->State();
        if (state == 0)
            return ids[i];
    }
    return 0;
}

/* 0x43A9D0 (thiscall, no arguments; ret 0; returns eax): see the header */
int CStorageBuildingRole::CountKeysSet()
{
    int count = 0;
    for (int32_t i = 0; i < 0x2B; ++i) {
        if (keyStates[i] != 0)
            ++count;
    }
    return count;
}

/* 0x43A9F0 (thiscall, no arguments; ret 0; returns eax): see the header. The same walk over the listed ids as SumForKey */
int CStorageBuildingRole::CountPilesNotStateZero()
{
    int count = 0;
    for (int32_t i = 0; i < static_cast<int8_t>(static_cast<uint8_t *>(footprint)[0x39]); ++i) {
        game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[ids[i]];
        if (pile == nullptr || pile->kind != game::simulation::ObjectKind::Pile)
            pile = nullptr;
        game::simulation::CPile *const cpile = static_cast<game::simulation::CPile *>(pile);
        /* 0x41CB60 (thiscall, no arguments; ret 0): the state of the pile role (the dword at +8 of the role) */
        const uint32_t state = reinterpret_cast<game::roles::piles::CTradePileRole *>(cpile->role)->State();
        if (state != 0)
            ++count;
    }
    return count;
}

/* 0x43ABE0 (thiscall, one argument: the key; ret 4; returns eax): see the header. The original starts at key + 1 (1 after 42) and
   tests the byte; when it is zero and the index is not the key, it steps on. */
int CStorageBuildingRole::NextKeySet(int32_t key)
{
    int32_t index = key + 1;
    if (index == 0x2B)
        index = 1;
    for (;;) {
        if (keyStates[index] != 0)
            return index;
        if (index == key)
            return index;
        ++index;
        if (index == 0x2B)
            index = 1;
    }
}

/* 0x43AD30 (thiscall, two stack arguments: the kind, the id; ret 8; returns bool): see the header. The role's SetState(2) (0x41CAC0)
 * runs first, then the pile's kind (+0x44) takes the low byte of kind. A missing pile faults as the original does. */
bool CStorageBuildingRole::SetPileKindAndState(uint8_t kind, uint32_t id)
{
    const int32_t count = static_cast<int8_t>(static_cast<uint8_t *>(footprint)[0x39]);
    for (int32_t i = 0; i < count; ++i) {
        if (static_cast<uint32_t>(ids[i]) != id)
            continue;
        game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[ids[i]];
        if (pile == nullptr || pile->kind != game::simulation::ObjectKind::Pile)
            pile = nullptr;
        game::simulation::CPile *const cpile = static_cast<game::simulation::CPile *>(pile);
        reinterpret_cast<game::roles::piles::CTradePileRole *>(cpile->role)->SetState(2);
        cpile->pileKind = kind;
        return true;
    }
    return false;
}

/* 0x43A150 (thiscall, one argument: the object; ret 4): virtual slot 6. The base init, the 43 bytes at +0x180 cleared, the id vector
 * (+0x1AC: begin +0x1B0, end +0x1B4) emptied (0x434940 gives the new end), then for each trade pile record of the footprint (16 bytes
 * from +0x3C, the count is the byte +0x39) a pile is made at the object's cell plus the record's offsets (0x3C, 0x3D), with the kind
 * (+0x3E) and the role kind (+0x3F); it is owned by the object, its flag 0x100 is cleared when the byte +0x41 is 1, and its id goes
 * to the end of the id vector. Then slot 22 with (object, 0) when the flag 0x200 is set, the sector word of the object (0x4202D0)
 * goes to 0x43AED0, and the object is registered for the logic update (0x0E). */
void CStorageBuildingRole::Slot6(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);

    for (int k = 0; k < 0x2B; ++k) {
        keyStates[k] = 0;
    }

    /* the id vector: S4R_WordCopyUnchecked (0x434940; cdecl, three arguments: end, end, begin; the result is the new end),
       then S4R_SUShortVector_DestroyRange (0x434930) on the vector struct at +0x1AC */
    uint16_t *const end = idsEnd;
    uint16_t *const newEnd = S4R_WordCopyUnchecked(end, end, ids);
    S4R_SUShortVector_DestroyRange(reinterpret_cast<util::SUShortVector *>(reinterpret_cast<uint8_t *>(this) + 0x1AC), newEnd, end);
    idsEnd = newEnd;

    const auto *const fp = static_cast<const game::buildings::BuildingFootprint *>(footprint);
    const int32_t width = game::map::Landscape::Get().Size();
    const int32_t cell = static_cast<int32_t>(obj->CellIndex());
    for (int j = 0; j < fp->tradePileCount; ++j) {
        /* the record j at fp + 16 j + 0x3C: the cell offsets (+0, +1), the kind (+0x2), the role kind (+0x3), the byte +0x4 and the byte
           +0x5 (the flag test), the dword +0x8 and the dword +0xC (passed as the word arguments of the pile manager) */
        const uint8_t *const rec = reinterpret_cast<const uint8_t *>(fp) + 0x3C + 16 * j;
        const int32_t x = cell % width + static_cast<int8_t>(rec[0]);
        const int32_t y = cell / width + static_cast<int8_t>(rec[1]);

        /* 0x41B1D0 (the pile manager; thiscall, nine stack arguments: x, y, the kind, amount 0, the role kind, byte +0x4, byte +0x5, the
           dwords +0x8 and +0xC) */
        const int pileIndex = game::simulation::CPileManager::Instance()->Create(x, y, static_cast<uint8_t>(rec[2]), 0, static_cast<unsigned>(static_cast<int8_t>(rec[3])), static_cast<uint8_t>(rec[4]), static_cast<uint8_t>(rec[5]), static_cast<uint16_t>(*reinterpret_cast<const uint32_t *>(rec + 8)), static_cast<uint16_t>(*reinterpret_cast<const uint32_t *>(rec + 12)));
        game::simulation::ObjectBase *const pile = game::simulation::CObjectList::Instance()[pileIndex];
        GivePileToOwner(pile, obj->id);
        if (rec[5] == 1) {
            pile->RemoveFlag(ObjectFlags::Visible);
        }
        InsertOneWord(reinterpret_cast<uint8_t *>(this) + 0x1AC, idsEnd, pileIndex);
    }

    if (obj->HasFlag(game::simulation::ObjectFlags::Selected)) {
        CallSlot22(obj, 0);
    }

    /* 0x4202D0 (CBuilding::CellRecordHighWord, thiscall on the object) and 0x43AED0 (thiscall, the sector; ret 4) */
    const uint32_t sector = static_cast<game::simulation::CBuilding *>(obj)->CellRecordHighWord();
    RefreshSectorEntries(sector);

    obj->RegisterForLogicUpdate(0x0E);
}

namespace {

/* 0x4261D0 (thiscall on the table at 0x6E4F80; three stack arguments: the player, the word, the mode; ret 0xC): a value of the
   building table. Slot 22 stores its low byte. The mode is the last argument, as the original pushes it first. */
uint32_t BuildingTableValue(uint32_t player, uint32_t word, uint32_t mode)
{
    return static_cast<uint32_t>(S4R_CBuildingLists_CountOf((&game::buildings::CBuildingLists::Instance()), static_cast<int>(player),
                                                            static_cast<int>(word), static_cast<int>(mode)));
}

/* the count of a 16-bit id vector: (end - begin) shifted right by one (signed), as the original computes it */
uint32_t StorageListCount(const uint16_t *begin, const uint16_t *end)
{
    const int32_t bytes = static_cast<int32_t>(reinterpret_cast<uintptr_t>(end) - reinterpret_cast<uintptr_t>(begin));
    return static_cast<uint32_t>(bytes >> 1);
}

}

/* 0x43A480 (thiscall, two arguments: the object and the flag, of which only the low byte counts; ret 8): virtual slot 22. The
   original's EH frame (fs:[0], the unwind of a local CEvn_Event) is NOT reproduced: its FuncInfo (0x60F2E8) has no try blocks, and
   the normal path calls no destructor. The globals 0x7945A0 to 0x7945A9 are the object's fields and two table values. The pairs at
   0x7945AC (byte +0 = slot 15 of the listed object, byte +1 = slot 10) are zero for an object whose slot 10 is zero. The event is
   0x25C when the flag is set, else 0x25A, with the lParam 0x794598, sent to the event engine. */
void CStorageBuildingRole::Slot22(game::simulation::ObjectBase *object, uint8_t flag)
{
    game::roles::buildings::CStorageBuildingRole::StatKind() = 6;
    game::roles::buildings::CStorageBuildingRole::StatRace() = static_cast<uint8_t>(object->Race());
    game::roles::buildings::CStorageBuildingRole::StatTypeLow() = static_cast<uint8_t>(object->type);
    game::roles::buildings::CStorageBuildingRole::StatByteB() = 1;
    game::roles::buildings::CStorageBuildingRole::StatByteD() = 0;
    game::roles::buildings::CStorageBuildingRole::StatWorking() = object->HasFlag(game::simulation::ObjectFlags::Working) ? 1 : 0;
    const uint32_t player = static_cast<uint32_t>(object->Player());
    game::roles::buildings::CStorageBuildingRole::StatCount0() = static_cast<uint8_t>(BuildingTableValue(player, object->type, 0));
    game::roles::buildings::CStorageBuildingRole::StatCount1() = static_cast<uint8_t>(BuildingTableValue(player, object->type, 1));
    game::roles::buildings::CStorageBuildingRole::StatByteA() = 0;
    game::roles::buildings::CStorageBuildingRole::StatByte11() = 0;

    /* the listed objects (the id vector +0x1B0 to +0x1B4): both bytes of a pair are cleared when slot 10 gives zero */
    uint8_t *const pairs = reinterpret_cast<uint8_t *>((reinterpret_cast<uintptr_t>(&::game::info::CStorageInfo::Instance()) + 0x14u));
    for (uint32_t i = 0; ids != nullptr && i < StorageListCount(ids, idsEnd); ++i) {
        game::simulation::ObjectBase *listed = game::simulation::CObjectList::Instance()[ids[i]];
        if (((uint32_t (CC_THISCALL *)(void *))VFUNC(listed, 10))(listed) == 0) {
            pairs[2 * i] = 0;
            pairs[2 * i + 1] = 0;
            continue;
        }
        pairs[2 * i + 1] = static_cast<uint8_t>(((uint32_t (CC_THISCALL *)(void *))VFUNC(listed, 10))(listed));
        pairs[2 * i] = static_cast<uint8_t>(((uint32_t (CC_THISCALL *)(void *))VFUNC(listed, 15))(listed));
    }

    /* the event: 0x25C with the flag (its low byte), else 0x25A; the lParam is the address 0x794598; wParam 0 */
    const unsigned eventType = (flag != 0) ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    engine::CEvn_Event event(eventType, 0, reinterpret_cast<uintptr_t>(&::game::info::CStorageInfo::Instance()));
    engine::IEventEngine::Current()->SendAMessage(event);
}

/* 0x43AC20 (thiscall, one argument: the key; ret 4; returns eax). Over the listed ids (the vector at +0x1B0) for footprint count
   (byte +0x39, signed) entries: the pile (kind 0x10, else null) must give the key from slot 15 and zero from slot 10; the first such
   id (a word) is the answer, 0 when none. */
uint32_t CStorageBuildingRole::FindIdToRelease(uint32_t key)
{
    for (int32_t i = 0; i < static_cast<int8_t>(static_cast<uint8_t *>(footprint)[0x39]); ++i) {
        game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[ids[i]];
        if (pile == nullptr || pile->kind != game::simulation::ObjectKind::Pile)
            pile = nullptr;
        if (static_cast<game::simulation::CPile *>(pile)->GetPileKind() == key
            && static_cast<game::simulation::CPile *>(pile)->GetAmountByte() == 0)
            return ids[i];
    }
    return 0;
}

/* 0x43B040 (thiscall, one stack argument: the pile id; ret 4; void in its callers). See the header. The owner is not checked for its kind
   (the original passes the table entry to CellRecordHighWord as it is, so a null owner faults there). The EH frame of the original is
   not involved (no local object). The name is a guess. */
void game::roles::buildings::CStorageBuildingRole::ClearListedPile(uint32_t id)
{
    if (ownerId == 0)
        return;
    game::simulation::ObjectBase *const owner = game::simulation::CObjectList::Instance()[ownerId];
    const uint32_t sectorIndex = static_cast<game::simulation::CBuilding *>(owner)->CellRecordHighWord();
    game::ecosector::CEcoSector *const sector = game::ecosector::CEcoSectorManager::SectorSlot(sectorIndex);

    const int32_t count = static_cast<int32_t>(static_cast<game::buildings::BuildingFootprint *>(footprint)->tradePileCount);
    if (count <= 0)
        return;
    for (int32_t i = 0; i < count; ++i) {
        if (static_cast<uint32_t>(ids[i]) != id)
            continue;
        game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[ids[i]];
        if (pile == nullptr || pile->kind != game::simulation::ObjectKind::Pile)
            pile = nullptr;                /* a null pile faults at its role, as the original does */
        auto *const role = reinterpret_cast<game::roles::piles::CTradePileRole *>(static_cast<game::simulation::CPile *>(pile)->role);
        if (role->State() == 0) {
            sector->RemovePairV1A8(ownerId, id);
            return;
        }
        /* the State is read again: once for 1, and once more for 2 */
        if (role->State() != 1) {
            if (role->State() != 2)
                return;
        }
        const uint32_t value = static_cast<game::simulation::CPile *>(pile)->GetPileKind();
        sector->RemoveTripleV1B8(ownerId, id, value);
        return;
    }
}

/* 0x43B120 (thiscall, one argument: the pile id; ret 4; void). Nothing runs when the pile's slot 10 is not zero. Else the owner's
   sector (the owner is kept only when it is a building; its CellRecordHighWord) gives the cell (the entry of 0x7798A4); the cell gets
   0x49B010 (ownerId, id, the pile's slot 15 value) and 0x49AB10 (ownerId, id); the pile's kind (+0x44) becomes 0, and its trade role
   (+0x58) gets SetCounter(0) and SetState(0). The EH frame of the original is not reproduced (no catch, no destructor). */
void CStorageBuildingRole::ReleaseListedPile(uint32_t id)
{
    game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[id];
    if (pile == nullptr || pile->kind != game::simulation::ObjectKind::Pile)
        pile = nullptr;
    if (static_cast<game::simulation::CPile *>(pile)->GetAmountByte() != 0)
        return;

    game::simulation::ObjectBase *owner = game::simulation::CObjectList::Instance()[ownerId];
    if (owner == nullptr || owner->kind != game::simulation::ObjectKind::Building)
        owner = nullptr;
    const uint32_t sector = static_cast<game::simulation::CBuilding *>(owner)->CellRecordHighWord();
    void *cell = game::ecosector::CEcoSectorManager::SectorSlot(sector);

    const uint32_t value = static_cast<game::simulation::CPile *>(pile)->GetPileKind();
    static_cast<game::ecosector::CEcoSector *>(cell)->RemoveTripleV1B8(ownerId, id, value);
    static_cast<game::ecosector::CEcoSector *>(cell)->AddPairV1A8(ownerId, id);

    /* the pile is read again after the calls, as the original does */
    game::simulation::CPile *const cpile = static_cast<game::simulation::CPile *>(pile);
    cpile->pileKind = 0;
    game::roles::piles::CTradePileRole *const role = reinterpret_cast<game::roles::piles::CTradePileRole *>(cpile->role);
    role->SetCounter(0);
    role->SetState(0);
}

/* 0x43AED0 (thiscall, one argument: the sector index; ret 4; void). The sector of the index (the entry of 0x7798A4) gets, for each
   listed id (count: byte +0x39, signed, read on every pass): the pile (kind 0x10, else null) gives its slot 15 value as the key and its
   trade role (+0x58) the state; state 0 gets 0x49AB10 (ownerId, id), state 1 or 2 gets 0x49ADA0 (ownerId, id, key). Then for each index
   1 to 42 whose byte in keyStates is not zero, 0x49B0D0 (ownerId, index). The name is a guess from the calls. The original's header
   comment says it fills the id vector; it does not: it re-keys the listed piles of the sector. */
void CStorageBuildingRole::RefreshSectorEntries(uint32_t sectorIndex)
{
    void *cell = game::ecosector::CEcoSectorManager::SectorSlot(sectorIndex);
    for (int32_t i = 0; i < static_cast<int8_t>(static_cast<uint8_t *>(footprint)[0x39]); ++i) {
        game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[ids[i]];
        if (pile == nullptr || pile->kind != game::simulation::ObjectKind::Pile)
            pile = nullptr;
        const uint32_t key = static_cast<game::simulation::CPile *>(pile)->GetPileKind();
        game::roles::piles::CTradePileRole *const role
            = reinterpret_cast<game::roles::piles::CTradePileRole *>(static_cast<game::simulation::CPile *>(pile)->role);
        if (role->State() == 0)
            static_cast<game::ecosector::CEcoSector *>(cell)->AddPairV1A8(ownerId, ids[i]);
        else if (role->State() == 1 || role->State() == 2)
            static_cast<game::ecosector::CEcoSector *>(cell)->AddTripleV1B8(ownerId, ids[i], key);
    }
    for (int32_t j = 1; j < 0x2B; ++j) {
        if (keyStates[j] != 0)
            static_cast<game::ecosector::CEcoSector *>(cell)->AddOwnerKeyEntry(ownerId, static_cast<uint32_t>(j));
    }
}

/* 0x43A630 (thiscall, two stack arguments: the info record and the flag; ret 8; void). The record gets 0x0F as its first dword and,
   from +0x08, the 43 pairs (index, keyStates[index]). The event is 0x25E when the flag is nonzero, else 0x25F, with the record as its
   lParam (wParam 0), sent when the event engine exists. The original's EH frame is not reproduced (no catch; no destructor). */
void CStorageBuildingRole::SendSideBarInfo(game::info::CStorageSideBarInfo *info, uint8_t flag)
{
    info->firstDword = 0x0F;
    uint8_t *const pairs = reinterpret_cast<uint8_t *>(info) + 0x08;
    for (uint32_t i = 0; i < 0x2Bu; ++i) {
        pairs[2 * i] = static_cast<uint8_t>(i);
        pairs[2 * i + 1] = keyStates[i];
    }

    const unsigned eventType = (flag != 0) ? engine::EvnEventType::kInfoSubPanelRefresh : engine::EvnEventType::kInfoSubPanelOpen;
    engine::CEvn_Event event(eventType, 0, static_cast<unsigned>(reinterpret_cast<uintptr_t>(info)));
    if (engine::IEventEngine::Current() != nullptr)
        engine::IEventEngine::Current()->SendAMessage(event);
}

/* 0x43A7A0 (thiscall, two arguments: the key and the value; ret 8; void). Called from the command dispatch (CNetInputProcessor::Process,
   command 0x13B4). The owner object (the table entry of ownerId, kept only when its kind is a building, else null) gives its sector
   through 0x4202D0; the cell is the entry of 0x7798A4 for that sector. Value 0: the cell gets 0x49B2D0 (ownerId, key); each listed
   pile of the footprint (count: the signed byte +0x39) whose slot 15 gives the key gets 0x41A790; then 0x43AC20 (key) gives an id
   while it is not 0, and 0x43B120 (id) runs on each. Value not 0: when the owner's flag 0x1000 is set, the cell gets 0x49B0D0
   (ownerId, key). Both: keyStates[key] gets the low byte of the value. Then, when the owner (read again) is a building of the local
   player with flag 0x200, 0x43A630 (0x794078, 1) runs. The original's EH frame is not reproduced (no catch; no destructor). */
void game::roles::buildings::CStorageBuildingRole::SetKeyState(uint32_t key, uint32_t value)
{
    game::simulation::ObjectBase *owner = game::simulation::CObjectList::Instance()[ownerId];
    if (owner != nullptr && owner->kind != game::simulation::ObjectKind::Building)
        owner = nullptr;
    const uint32_t sector = static_cast<game::simulation::CBuilding *>(owner)->CellRecordHighWord();
    void *cell = game::ecosector::CEcoSectorManager::SectorSlot(sector);

    if (value == 0) {
        static_cast<game::ecosector::CEcoSector *>(cell)->RemoveOwnerKeyEntry(ownerId, key);
        /* the count is read again on every pass, as the original does (0x43A82E) */
        for (int32_t i = 0; i < static_cast<int8_t>(static_cast<uint8_t *>(footprint)[0x39]); ++i) {
            game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[ids[i]];
            if (pile == nullptr || pile->kind != game::simulation::ObjectKind::Pile)
                pile = nullptr;
            if (static_cast<uint32_t>(static_cast<game::simulation::CPile *>(pile)->GetPileKind()) == key)
                S4R_ReleaseTaskLists(pile);
        }
        uint32_t id = FindIdToRelease(key);
        while (id != 0) {
            ReleaseListedPile(id);
            id = FindIdToRelease(key);
        }
    } else {
        const game::simulation::ObjectBase *const o = game::simulation::CObjectList::Instance()[ownerId];
        if (o->HasFlag(ObjectFlags::Working))
            static_cast<game::ecosector::CEcoSector *>(cell)->AddOwnerKeyEntry(static_cast<uint32_t>(ownerId), static_cast<uint32_t>(key));
    }

    keyStates[key] = static_cast<uint8_t>(value);

    game::simulation::ObjectBase *ownerObj = game::simulation::CObjectList::Instance()[ownerId];
    if (ownerObj == nullptr || ownerObj->kind != game::simulation::ObjectKind::Building)
        return;
    const uint32_t localPlayer = static_cast<uint32_t>(game::CPlayerManager::LocalPlayer());
    if (static_cast<uint32_t>(ownerObj->Player()) != localPlayer)
        return;
    if (ownerObj->HasNoFlag(ObjectFlags::Selected))
        return;
    SendSideBarInfo(&game::info::CStorageSideBarInfo::Instance(), 1);
}

}
}
}

/* the hook thunks end in their own ret N (a forwarding call is followed by the barrier, so no tail jump is made) */
CC_THISCALL void S4R_CStorageBuildingRole_Slot6(game::roles::buildings::CStorageBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::IBuildingRole *S4R_CStorageBuildingRole_ScalarDeleting(game::roles::buildings::CStorageBuildingRole *self, unsigned flags)
{
    game::roles::IBuildingRole *r = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CStorageBuildingRole_DestructorBody(game::roles::buildings::CStorageBuildingRole *self)
{
    self->game::roles::buildings::CStorageBuildingRole::~CStorageBuildingRole();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CStorageBuildingRole_TypeId(game::roles::buildings::CStorageBuildingRole *self)
{
    int r = self->game::roles::buildings::CStorageBuildingRole::TypeId();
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
    self->game::roles::buildings::CStorageBuildingRole::Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CStorageBuildingRole_KindSlot28(game::roles::buildings::CStorageBuildingRole *self)
{
    int r = self->KindSlot28();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CStorageBuildingRole_StepAndDraw(game::roles::buildings::CStorageBuildingRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->game::roles::buildings::CStorageBuildingRole::StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CStorageBuildingRole_SelectFootprint(game::roles::buildings::CStorageBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->SelectFootprint(obj);
    S4R_NO_TAIL_JUMP();
}

/* 0x43A310 (thiscall, no arguments; ret 0): the thunk of CStorageBuildingRole::Slot8 (virtual slot 8) */
void CC_THISCALL S4R_CStorageBuildingRole_Slot8(game::roles::buildings::CStorageBuildingRole *self)
{
    self->Slot8();
    S4R_NO_TAIL_JUMP();
}

/* 0x43A6F0 (thiscall, one argument: the key; ret 4): the thunk of CStorageBuildingRole::FindPileIdForKey (virtual slot 14) */
uint32_t CC_THISCALL S4R_CStorageBuildingRole_FindPileIdForKey(game::roles::buildings::CStorageBuildingRole *self, int32_t key)
{
    uint32_t r = self->FindPileIdForKey(key);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_THISCALL S4R_CStorageBuildingRole_FindIdWithStateZero(game::roles::buildings::CStorageBuildingRole *self)
{
    const uint32_t r = self->FindIdWithStateZero();
    S4R_NO_TAIL_JUMP();
    return r;
}

int CC_THISCALL S4R_CStorageBuildingRole_CountKeysSet(game::roles::buildings::CStorageBuildingRole *self)
{
    const int r = self->CountKeysSet();
    S4R_NO_TAIL_JUMP();
    return r;
}

int CC_THISCALL S4R_CStorageBuildingRole_CountPilesNotStateZero(game::roles::buildings::CStorageBuildingRole *self)
{
    const int r = self->CountPilesNotStateZero();
    S4R_NO_TAIL_JUMP();
    return r;
}

int CC_THISCALL S4R_CStorageBuildingRole_NextKeySet(game::roles::buildings::CStorageBuildingRole *self, int32_t key)
{
    const int r = self->NextKeySet(key);
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CStorageBuildingRole_SetPileKindAndState(game::roles::buildings::CStorageBuildingRole *self, uint8_t kind, uint32_t id)
{
    const bool r = self->SetPileKindAndState(kind, id);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_THISCALL S4R_CStorageBuildingRole_SumForKey(game::roles::buildings::CStorageBuildingRole *self, int32_t key)
{
    uint32_t r = self->SumForKey(key);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x43A480 (thiscall, two arguments: the object and the flag; ret 8): the thunk of CStorageBuildingRole::Slot22 (virtual slot 22) */
void CC_THISCALL S4R_CStorageBuildingRole_SetKeyState(game::roles::buildings::CStorageBuildingRole *self, uint32_t key, uint32_t value)
{
    self->SetKeyState(key, value);
    S4R_NO_TAIL_JUMP();
}

uint32_t CC_THISCALL S4R_CStorageBuildingRole_FindIdToRelease(game::roles::buildings::CStorageBuildingRole *self, uint32_t key)
{
    const uint32_t result = self->FindIdToRelease(key);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CStorageBuildingRole_ReleaseListedPile(game::roles::buildings::CStorageBuildingRole *self, uint32_t id)
{
    self->ReleaseListedPile(id);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CStorageBuildingRole_ClearListedPile(game::roles::buildings::CStorageBuildingRole *self, uint32_t id)
{
    self->ClearListedPile(id);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CStorageBuildingRole_RefreshSectorEntries(game::roles::buildings::CStorageBuildingRole *self, uint32_t sectorIndex)
{
    self->RefreshSectorEntries(sectorIndex);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CStorageBuildingRole_SendSideBarInfo(game::roles::buildings::CStorageBuildingRole *self, game::info::CStorageSideBarInfo *info, uint8_t flag)
{
    self->SendSideBarInfo(info, flag);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CStorageBuildingRole_Slot22(game::roles::buildings::CStorageBuildingRole *self, game::simulation::ObjectBase *object, int32_t flag)
{
    self->Slot22(object, static_cast<uint8_t>(flag));
    S4R_NO_TAIL_JUMP();
}

/* 0x439E90 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream (0x428D70)
   runs first (state 0: the base vptr store, 0x41D840). Then the id vector at +0x1AC is cleared (its allocator byte, the low
   byte of the stream argument slot, is stored as 0 and never read); the state-1 guard frees the id vector (0x41E3C0 does that), then
   the vptr (0x5C6244). The version must be exactly 1. Then the int at +0x17C, the count of the 43 bytes (read and not checked), and the
   count N of the bytes: when N is above 43 a temporary buffer of N bytes is filled with the low bytes of N shorts and its first 43 bytes
   go to +0x180, then the buffer is freed; otherwise N shorts go to +0x180 directly. Then the count M and M words, each appended to the id
   vector (SUShortVector::InsertN with one value, 0x41E3F0). */
game::roles::buildings::CStorageBuildingRole *game::roles::buildings::CStorageBuildingRole::ConstructForLoad(msvc6::IStream &stream)
{
    LoadFromStream(stream);

    idsAllocator = 0; /* the uninitialized allocator byte of the id vector; never read */
    ids = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
    msvc6::UnwindGuard onIds([this] {
        CALL_OPERATOR_DELETE((void *)ids);
        ids = nullptr;
        idsEnd = nullptr;
        idsCap = nullptr;
    });

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();

    stream >> (&currentKey);

    unsigned fixedCount = 0; /* the dump writes 43 here; the original reads it and does not use it */
    stream >> (&fixedCount);

    unsigned n = 0;
    stream >> (&n);
    if (n > 0x2B) {
        uint8_t *const buffer = static_cast<uint8_t *>(msvc6::OperatorNew(n));
        for (unsigned i = 0; i < n; ++i) {
            short value = 0;
            stream >> (&value);
            buffer[i] = static_cast<uint8_t>(value);
        }
        for (unsigned i = 0; i < 0x2B; ++i)
            keyStates[i] = buffer[i];
        msvc6::OperatorDelete(buffer);
    } else {
        for (unsigned i = 0; i < n; ++i) {
            short value = 0;
            stream >> (&value);
            keyStates[i] = static_cast<uint8_t>(value);
        }
    }

    unsigned m = 0;
    stream >> (&m);
    for (unsigned i = 0; i < m; ++i) {
        uint16_t id = 0;
        stream >> (&id);
        InsertOneWord(&idsAllocator, idsEnd, id);
    }

    onIds.Dismiss();
    return this;
}

/* 0x439D00 (thiscall, no arguments; ret 0; returns this): see CStorageBuildingRole.hpp */
game::roles::buildings::CStorageBuildingRole::CStorageBuildingRole(Created created)
    : IBuildingRole(created)
{
    /* the allocator byte of the id vector: the original stores an uninitialised stack byte here (MSVC6's empty allocator), so 0 */
    idsAllocator = 0;
    for (int i = 0; i < 0x2B; ++i)
        keyStates[i] = 0;
    currentKey = 0;
    ids = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
}

/* 0x439D00 (thiscall, no arguments; ret 0; returns this): thunk to CStorageBuildingRole::Construct */
game::roles::buildings::CStorageBuildingRole *CC_THISCALL S4R_CStorageBuildingRole_Construct(game::roles::buildings::CStorageBuildingRole *self)
{
    game::roles::buildings::CStorageBuildingRole *const result = ::new (self) game::roles::buildings::CStorageBuildingRole(game::roles::IBuildingRole::Created{});
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0 of this function */
    return result;
}

/* 0x439E90 (thiscall, one argument: the stream; ret 4; returns this): thunk to CStorageBuildingRole::ConstructForLoad */
game::roles::buildings::CStorageBuildingRole *CC_THISCALL S4R_CStorageBuildingRole_ConstructForLoad(game::roles::buildings::CStorageBuildingRole *self, void *stream)
{
    game::roles::buildings::CStorageBuildingRole *result = (::new (self) game::roles::buildings::CStorageBuildingRole)->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
