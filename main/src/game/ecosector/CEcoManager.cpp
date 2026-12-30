/**
 * @file CEcoManager.cpp
 * @brief CEcoManager (namespace game::ecosector): vtable 0x5F5264, RTTI `.?AVCEcoManager@@`, partly rebuilt.
 * @details
 *   Rebuilt slots (the slot number is the vtable index):
 *   - Slot 50 (added): false when x or y is 0x40 or more or the cell record chain does not own the object; otherwise walks the record
 *     chain from the cell entry word: true at an end-flagged record or an owner mismatch, false at an id of 0.
 *   - Slot 49 (added): true when x and y are below the map width and the object dword at +4 equals the high word of the record
 *     (kRecordChainTable, by the cell word that the pointer at 0x681DFC leads to).
 *   - Slot 60 (added): a switch on value - 2 (values 2 to 10) comparing the high nibble of the terrain kind of the cell (x, y) with
 *     0x10 * (value - 1); 0 for any other value. No bound check, as in the original.
 *   - Slot 61 (added): the byte at 0x7DB3C8 + 42 * cell + value of the cell record, with x and y below 0x40; 0 otherwise.
 *   - Slot 27 (0x4F8E50, added, stdcall): the neighbour count of the cell (x, y) for four values of the argument (11, 35, 36, 82).
 *   - Slot 47 (0x4F9950, added, stdcall): the grid scan of slot 48 testing through slot 41 (0xA4).
 *   - Slots 53 to 58 (added): bits 0 to 2 of the bytes at 0x7DB3CF and 0x7DB3D0 of the 42-byte cell record, through the shared static
 *     CellRecordBit, with x and y below 0x40.
 *   - Slots 19, 41 and 42 (added): slot 19 is bit 24 clear and bit 12 set of field14 of the object table entry. Slots 41 and 42 read the
 *     word at 0x7DB3A8 or 0x7DB3B8 plus 42 a cell and 2 a layer, through the shared static CellRecordWord.
 *   - Slots 18 and 20 (added): the word at +0xC and bit 12 of field14 (+0x14) of the object table entry, through the AIObjectTable
 *     helpers ObjectWordC and ObjectField14.
 *   - Slot 29 (added): the command post of 0x4F8CF0: the trace step (now the static member TraceCommand, shared with PostCommand), then a
 *     map-width bounds test and a CEvn_Logic of type 0x1389 sent through CNetGame::Send.
 *   - Slot 9 (added): a map-width bounds test on x and y, the slot 0x80 call (Field8Of), and the building-list helper 0x427610 called by
 *     address with five stack arguments.
 *   - Slot 2 (added): a 3 by 3 cell scan that sets the per-player bitmap bits, calling CellSuitsKind (0x4FB6A0) and 0x4FC4A0; returns 2.
 *   - Slots 83 and 84 (added): the dword at +0x3FE58 and +0x3FE5C of their argument, as named constants.
 *   - Slot 4 (0x4F7B30, added): clears one player's state (the 0x80-dword block, flags, dword tables, the entry vector via 0x4F7AF0) and
 *     frees the player object via 0x4FE0F0.
 *   - Slot 44 (0x4F9570, added, stdcall): the 16 by 16 walk that calls slots 49 and 59 and sums the results.
 *   - Slot 51 (0x4F9DB0, added, five stack arguments): the copied 42-byte record words and the circle search of the candidate cells.
 *   - BaseDeletingDtor (0x4F75B0): IAIEcoManager's slot 1 (optional cdecl delete, ret 4).
 *   - Slot 1 (0x4F75D0, the deleting destructor): calls DtorBody and frees the object when flags bit 0 is set.
 *   - DtorBody (0x4F76C0, the destructor): clears the players (ClearPlayer), frees the singleton from 0x4F70D0 when the counter at
 *     0x7D2804 reaches zero, and destroys three 0x53-element arrays through the CRT helper 0x5B0286. The SEH frame is not rebuilt. Slot 1
 *     calls it directly, so its own hook is not hit.
 *   - Slot 5 (0x4F7C80, added): a player's dword of the table at +0x10 is zero (true) or is the this of the helper 0x4FE360.
 *   - Slot 3 (0x4F77B0, added): the object is the first stack argument; it calls the object's slot 4 and StepSiteSearch (0x4FAEF0) and
 *     0x4FE450 by address. The per-player fields are named constants of the class; the object's layout is not decoded.
 *   - Slot 81 (0x4FAEA0, added, stdcall): the role (+0x58) of the building object of an id, passed as ecx to 0x43AE10 with key.
 *   Static members with thiscall thunks for the slots that do not use the object:
 *   - Slot 0 (0x4F7790): returns 2.
 *   - Slots 32 (0x4FBB60) and 33 (0x4F77A0): a dword at +8 and +4 of the stack argument.
 *   - Slot 34 (0x4F9140): a virtual call on the argument, then a dword from table 0x7D19B4 at index * 48.
 *   - Slots 31 (0x4F9100) and 35 (0x4F9160): a virtual call at +0x88 on the first argument, then a dword from table 0x68D19C or 0x68D194 at
 *     (column + result * 83) * 848.
 *   - Slot 73 (0x4FAE40): the game tick, read through game::CGameClock::Tick (the dword at +0x20 of the object at 0xA32A04).
 *   - Slot 74 (0x4FAE50): a word from table 0x66E5C0 minus one.
 *   - Slot 75 (0x4FAE70): two signed bytes from table 0x66E6EC through two out pointers.
 *   The other slots stay original, among them the forwarder 0x4F8A30.
 */

/*
 * CEcoManager.cpp - the static members of CEcoManager (CEcoManager.hpp) and their thiscall hook thunks. Slots 71 and 72
 * (0x4FAE00, 0x4FAE20) forward to 0x4B9610 and 0x4B9660 and stay original.
 */
#include "game/CellOffsetTable.hpp"
#include "game/RingStepTable.hpp"
#include "game/buildings/BuildingFootprint.hpp"
#include "game/roles/buildings/CStorageBuildingRole.hpp"
#include "game/roles/buildings/CResidenceBuildingRole.hpp"
#include "game/map/MapSector.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/CTiling.hpp"
#include "game/movement/WalkTables.hpp"
#include "s4.h"
#include "msvc6_ehvec.h"
#include "game/ecosector/CEcoManager.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/CEcoBlockQueue.hpp"
#include "game/ecosector/CEcoEntry.hpp"
#include "game/ecosector/EcoBuildingTable.hpp"
#include "game/map/HexDistance.hpp"
#include "game/ecosector/CEcoTreeNode.hpp"
#include "game/map/Landscape.hpp"
#include "game/CGameClock.hpp"
#include "game/map/MapPosition.hpp"
#include "game/ecosector/CEcoBlockQueue.hpp"
#include "engine/IEventEngine.hpp"
#include "game/net/CNetGame.hpp"
#include "util/CTraceRing.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/map/Landscape.hpp"
#include "util/DwordVector.hpp"
#include "game/ecosector/CEcoListItemList.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/roles/buildings/CBuildingSiteRole.hpp"
#include "game/ecosector/CEcoFlaggedPairList.hpp"
#include "game/ecosector/CEcoPointerList.hpp"
#include "game/ecosector/CEcoRecordList.hpp"
#include "game/ecosector/CEcoTripleList.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/CPlayerManager.hpp"
#include "engine/CellKind.hpp"
#include "game/unnamed/Sweep9_Helpers.hpp"

using game::BuildingKind;

using game::simulation::ObjectFlags;

using game::ecosector::CEcoManager;
using game::ecosector::EcoBuildingTable;

namespace {

/* slot 17: the result when the field14 flag (bit 24 of the dword at +0x14) is clear */
const uint32_t kSlot17ClearResult = 0x64;
/* slot 16: the three arguments the role's virtual slot 13 takes for value 0, 1 and 2 */
const uint32_t kSlot16Argument0 = 0x07;
const uint32_t kSlot16Argument1 = 0x20;
const uint32_t kSlot16Argument2 = 0x0F;
/* slot 7: the size the result count is derived from (a CEcoRecord) */
const int32_t kSlot7RecordSize = sizeof(game::ecosector::CEcoRecord);

}

/* 0x4F7860 (slot 2, ret 0x10): the object is the first stack argument, the player the second (a byte), then x and y (ecx is
   not used). The SEH frame is dropped. If x or y is 0x40 or more, nothing is done and the result is 2. Otherwise, if the
   player's flag is clear, the state is set up as in Slot3 (the object's slot 4 is called, the flag, two bytes and a dword
   are cleared), except that the byte at +0x1AF is set to 1. Then each cell (xx, yy) of the 3 by 3 block around (x, y) is
   tried: xx and yy must not be negative, (xx >> 3) + yy * 8 must be below 0x200, and the cell's bit in the player's 64 by 64
   bitmap (sectorBits, 8 bytes per row) must be clear. The cell's record id is the word at CTiling::BlockTileHead(yy * 64 + xx).
   When RecordChainHasOwner(id) on the object is true and CellSuitsKind (0x4FB6A0, on the object: the player, xx, yy and the player's
   dword at +0x10) is non-zero, the word (yy << 8) + xx is passed to 0x4FC4A0 (thiscall on the player's entry header, with the
   header's dword at +8, the count 1 and the word's address; its return value is not used) and the cell's bit is set. The
   result is 2. Not rebuilt: the epilogue's second free. Its argument is a stack slot that the normal path never writes (the
   port leaves that free out), and the frees of the empty locals on the early path are no-ops, so nothing is freed here. */
uint32_t CEcoManager::Slot2(void *object, uint32_t player, uint32_t x, uint32_t y)
{
    if (x >= 0x40u || y >= 0x40u)
        return 2;
    CEcoManager *const manager = static_cast<CEcoManager *>(object);
    if (manager->active_[player] == 0) {
        manager->Slot4(player);
        manager->active_[player] = 1;
        manager->cleared2A8_[player] = 0;
        manager->cleared202_[player] = 0;
        manager->cleared1AF_[player] = 1;
        manager->cleared3F68C_[player] = 0;
    }
    const int32_t px = static_cast<int32_t>(x);
    const int32_t py = static_cast<int32_t>(y);
    for (int32_t yy = py - 1; yy <= py + 1; ++yy) {
        for (int32_t xx = px - 1; xx <= px + 1; ++xx) {
            if (xx < 0 || yy < 0)
                continue;
            const uint32_t col = static_cast<uint32_t>(xx) >> 3;
            const uint32_t rowIndex = col + static_cast<uint32_t>(yy) * 8u;
            if (rowIndex >= 0x200u)
                continue;
            uint8_t *const plane = &manager->sectorBits_[player][rowIndex];
            const uint32_t bit = static_cast<uint32_t>(xx) & 7u;
            if ((*plane & (1u << bit)) != 0)
                continue;
            const uint32_t cell = static_cast<uint32_t>(yy) * 64u + static_cast<uint32_t>(xx);
            const uint32_t record = game::map::CTiling::BlockTileHead(cell);
            if (!manager->RecordChainHasOwner(record))
                continue;
            const uint32_t value = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(manager->pointerLists_[player]));
            if (!manager->CellSuitsKind(player, static_cast<uint32_t>(xx), static_cast<uint32_t>(yy), value))
                continue;
            game::ecosector::CEcoListItemList &entries = manager->Entries(player);
            uint16_t pos = static_cast<uint16_t>((static_cast<uint32_t>(yy) << 8) + static_cast<uint32_t>(xx));
            /* 0x4FC4A0 inserts 36-byte CEcoListItem elements. The original passed the address of the word pos as the value,
               so the element copy read 34 bytes past it; here the value is a zeroed element whose key is pos. */
            game::ecosector::CEcoListItem element = {};
            element.key = pos;
            entries.Insert(entries.end, 1u, &element);
            *plane = static_cast<uint8_t>(*plane | (1u << bit));
        }
    }
    return 2;
}

/* 0x4F77B0 (slot 3, ret 8): the object is the first stack argument, the player the second (ecx is not used). If the player's
   flag is clear, the object's slot 4 is called (stdcall: object, player) and the state is set up (the flag, two bytes and a
   dword cleared). Then StepSiteSearch (0x4FAEF0, on the object: the player and the address of the player's dword) returns
   r: 2 is returned as it is; 1 calls the object's slot 4 and returns 1; otherwise the helper 0x4FE450 (thiscall on the
   player's dword, argument 0x40) decides: non-zero clears the flag and returns 0, zero calls the slot 4 and returns 1. */
uint32_t CEcoManager::Slot3(void *object, uint32_t player)
{
    CEcoManager *const manager = static_cast<CEcoManager *>(object);
    const auto callSlot4 = [&]() { manager->Slot4(player); };
    if (manager->active_[player] == 0) {
        callSlot4();
        manager->active_[player] = 1;
        manager->cleared2A8_[player] = 0;
        manager->cleared202_[player] = 0;
        manager->cleared1AF_[player] = 0;
        manager->cleared3F68C_[player] = 0;
    }
    game::ecosector::CEcoPointerList *&list = manager->pointerLists_[player];
    const uint32_t r = manager->StepSiteSearch(player, reinterpret_cast<uint32_t *>(&list));
    if (r == 2)
        return 2;
    if (r == 1) {
        callSlot4();
        return 1;
    }
    const uint32_t check = list->CountByKind(0x40u);
    if (check != 0) {
        manager->active_[player] = 0;
        return 0;
    }
    callSlot4();
    return 1;
}

/* 0x4F7B30 (slot 4, ret 8): clears one player's state (the object and the player are stdcall arguments; ecx is not used).
   Zeroes the player's 0x80-dword block, the flag bytes and the dwords of the per-player tables. The player's vector of
   0x24-byte entries (header at +0x3462C + player * 0x10: begin at +4, end at +8) is cleared: each entry is destroyed by
   the helper 0x4F7AF0 (thiscall, the entry as ecx), then end = begin. (The original's first loop over the entries compares a
   register with itself, so it never runs and is not rebuilt.) The player's object at dword +0x10 is then destroyed with the
   helper 0x4FE0F0 (thiscall) and freed with the game's cdecl delete, and the result is true; without an object, false. */
bool CEcoManager::ClearPlayer(void *object, uint32_t player)
{
    CEcoManager *const manager = static_cast<CEcoManager *>(object);
    uint32_t *const block = reinterpret_cast<uint32_t *>(manager->sectorBits_[player]);
    for (uint32_t i = 0; i < 0x80; ++i)
        block[i] = 0;
    manager->active_[player] = 0;
    manager->cleared1AF_[player] = 0;
    manager->cleared202_[player] = 0;
    manager->cleared255_[player] = 0;
    manager->cleared2A8_[player] = 0;
    manager->cleared3F68C_[player] = 0;
    manager->cleared3F7D8_[player] = 0;
    manager->cleared3F924_[player] = 0;
    manager->cleared3FA70_[player] = 0;
    manager->cleared3FBBC_[player] = 0;
    manager->cleared3FD08_[player] = 0;

    game::ecosector::CEcoListItemList &entries = manager->Entries(player);
    game::ecosector::CEcoListItem *const begin = entries.begin;
    game::ecosector::CEcoListItem *const end = entries.end;
    for (game::ecosector::CEcoListItem *entry = begin; entry != end; ++entry)
        S4R_CEcoListItem_ReleaseVectors(entry);
    entries.end = begin;

    game::ecosector::CEcoPointerList *&list = manager->pointerLists_[player];
    if (list == nullptr)
        return false;
    list->ReleaseNodes();
    msvc6::OperatorDelete(list);
    list = nullptr;
    return true;
}

/* 0x4F76C0 (the destructor body; ret 0): clears the 0x53 players (ClearPlayer), then, when the global counter
   0x7D2804 (decremented by 0x4FAEE0) reaches zero, frees the singleton that 0x4F70D0 returns (cleared by 0x4F70C0 and freed with
   the cdecl delete). Then it destroys three arrays of 0x53 elements through the CRT helper 0x5B0286 (stdcall: ptr, element size,
   count, element destructor): the entries at this + 0x34B5C (dtor 0x4FBFC0), the entry headers at this + 0x3462C (dtor 0x4FC1B0,
   the same table ClearPlayer clears) and the 0xA10-byte elements at this + 0x2FC (dtor 0x4F6BF0). The original's SEH frame is not rebuilt. */
CEcoManager::~CEcoManager()
{
    for (uint32_t player = 0; player < kPlayerCount; ++player)
        ClearPlayer(this, player);
    const uint32_t remaining = CEcoManager::DecrementLiveCount();
    if (remaining == 0) {
        EcoBuildingTable *const singleton = EcoBuildingTable::Singleton();
        if (singleton != nullptr) {
            EcoBuildingTable::ClearSingleton();
            msvc6::OperatorDelete(singleton);
        }
    }
    S4R_EhVectorDestructorIterator(
        candidateLists_, sizeof(candidateLists_[0]), kPlayerCount, reinterpret_cast<void (CC_THISCALL *)(void *)>(&S4R_CEcoFlaggedPairList_ClearItems));
    S4R_EhVectorDestructorIterator(
        entryLists_, sizeof(entryLists_[0]), kPlayerCount, reinterpret_cast<void (CC_THISCALL *)(void *)>(&S4R_CEcoListItemList_ReleaseStorage));
    S4R_EhVectorDestructorIterator(
        queues_, sizeof(queues_[0]), kPlayerCount, reinterpret_cast<void (CC_THISCALL *)(void *)>(&S4R_CEcoBlockQueue_DtorBody));
}

void *CC_THISCALL S4R_CEcoManager_BaseDeletingDtor(CEcoManager *self, uint32_t flags)
{
    /* 0x4F75B0 (slot 1 of IAIEcoManager's vtable, ret 4): the base part has no body; bit 0 of flags frees the object */
    if ((flags & 1) != 0)
        msvc6::OperatorDelete(self);
    return self;
}

/* 0x4F7C80 (slot 5, ret 0xC): the object, the player and one argument (stdcall; ecx is not used). The player's dword (the
   table at +0x10, see Slot3) is zero: the result is true. Otherwise the dword is the this of the helper 0x4FE360
   (thiscall, the argument), whose bool is the result. */
bool CEcoManager::Slot5(void *object, uint32_t player, uint32_t arg)
{
    game::ecosector::CEcoPointerList *const list = static_cast<const CEcoManager *>(object)->pointerLists_[player];
    if (list == nullptr)
        return true;
    return list
        ->RemoveLookupMatch(reinterpret_cast<const game::ecosector::CEcoPointerList::LookupKey *>(static_cast<uintptr_t>(arg)));
}

/* 0x4F7790 (slot 0): mov eax, 2; ret 4 */
int32_t CEcoManager::Constant2()
{
    return 2;
}

/* 0x4F9140 (slot 34): mov eax, [esp + 4]; push eax; mov ecx, [eax]; call [ecx + 0x80]; then the dword at
   0x7D19B4 + eax * 48 is returned (ret 4). The call passes the vtable pointer (the first dword of the object) as this
   and the object as the one stack argument, as the original does; the callee is not known yet. */
int32_t CEcoManager::Lookup48(const void *object)
{
    const uint32_t index = static_cast<uint32_t>(static_cast<const CEcoManager *>(object)->Slot32());
    return game::CPlayerManager::Info(index).race;
}

/* 0x4F85F0 (slot 9, ret 0x10): when x and y are both below the map width (unsigned), the object's vtable slot 0x80 is called
   as in slot 34 (the vtable pointer as this, the object as the one stack argument; slot 0x80 is Field8Of, 0x4FBB60, ret 4), and
   the result goes with x, y and the player to the building-list helper 0x427610 (thiscall on the object at 0x6E4F80 with five
   stack arguments, ret 0x14; called by address, not rebuilt). The arguments reach it in the order x, y, the result, the player
   and a zero word, which the original pushes this way. The slot returns whether that helper's result is above zero (setg). */
bool CEcoManager::Slot9(void *object, uint32_t player, uint32_t x, uint32_t y)
{
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    if (x >= width || y >= width)
        return false;
    const int32_t value = static_cast<CEcoManager *>(object)->Slot32();
    /* the stack order of the original (x, y, value, player, mode): the member's parameter names player and kind are swapped against it */
    const game::buildings::LevellingRating result = game::buildings::CBuildingLists::Instance().FindSite427610(static_cast<int>(x), static_cast<int>(y), static_cast<int>(value), static_cast<int>(player), 0);
    return result > game::buildings::LevellingRating::None;
}

/* 0x4F8CF0 (slot 29, ret 0x10): the trace step of the command posts runs first with the format at 0x65E030 and the
   arguments first, x and y. Then, when x and y are both below the map width (unsigned), the object's vtable slot 0x80 gives the
   player byte as in PostCommand, and a CEvn_Logic of type 0x1389 goes to the session: wParam is first, lParam is (y << 16) + x
   (unmasked, as the original adds them). The slot returns true after the send, false when a bound fails. The SEH frame of the
   original is not rebuilt (it has no catch block). */
bool CEcoManager::Slot29(void *object, uint32_t first, uint32_t x, uint32_t y)
{
    TraceCommand("CEcoManager::ChangeWorkingAreaTo(): player %i, eco-sector %i, building id %i, position (%i, %i)", object, first, x, y);
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    if (x >= width || y >= width)
        return false;
    const uint8_t player = static_cast<uint8_t>(static_cast<CEcoManager *>(object)->Slot32());
    engine::CEvn_Logic ev(engine::EvnEventType::kChangeWorkingArea, first, player);
    ev.lParam = (y << 16) + x;
    game::net::CNetGame::Current()->Send(&ev);
    return true;
}

/* 0x4F89F0 (slot 18, thiscall, two stack arguments, ret 8): the word at +0xC of the object with the given id; the object
   argument is not read, and the object pointer is not checked, as in the original */
uint32_t CEcoManager::Slot18(const void *, uint32_t id)
{
    return game::ai::ObjectWordC(id);
}

/* 0x4F89D0 (slot 20, thiscall, two stack arguments, ret 8): bit 12 of field14 (+0x14) of the object with the given id (1 or 0);
   the object argument is not read, and the object pointer is not checked, as in the original */
uint32_t CEcoManager::Slot20(const void *, uint32_t id)
{
    return game::simulation::CObjectList::Instance()[id]->HasFlag(ObjectFlags::Working) ? 1 : 0;
}

/* 0x4F89A0 (slot 19, thiscall, two stack arguments, ret 8): 1 when bit 24 of field14 (+0x14) of the object with the given id
   is clear and bit 12 is set, else 0; the object argument is not read and the object pointer is not checked, as in the original */
uint32_t CEcoManager::Slot19(const void *, uint32_t id)
{
    const game::simulation::ObjectBase *const object = game::simulation::CObjectList::Instance()[id];
    return (object->HasNoFlag(ObjectFlags::UnderConstruction) && object->HasFlag(ObjectFlags::Working)) ? 1 : 0;
}

/* 0x4F9330 (slot 41, thiscall, four stack arguments, ret 0x10): the word of the dark tribe cell record table at 0x7DB3A8 for
   the cell (x, y) and the layer value >> 4 (arithmetic); the object argument is not read */
uint32_t CEcoManager::Slot41(const void *, int32_t value, uint32_t x, uint32_t y)
{
    return CellRecordWord(0, value, x, y);
}

/* 0x4F9390 (slot 42, thiscall, four stack arguments, ret 0x10): as slot 41, with the table at 0x7DB3B8 */
uint32_t CEcoManager::Slot42(const void *, int32_t value, uint32_t x, uint32_t y)
{
    return CellRecordWord(8, value, x, y);
}

/* the word firstWord + layer of the map sector record of the cell (y << 6) + x, layer = value >> 4; 0 when x or y is
   not below 0x40 or when the layer is 8 or more (signed compare) */
uint32_t CEcoManager::CellRecordWord(uint32_t firstWord, int32_t value, uint32_t x, uint32_t y)
{
    if (x >= 0x40 || y >= 0x40)
        return 0;
    const int32_t layer = value >> 4;
    if (layer >= 8)
        return 0;
    const uint32_t cell = (y << 6) + x;
    return game::map::MapSector::Record(cell).Word(firstWord + static_cast<uint32_t>(layer));
}

/* the bit `bit` of the byte `field` of the map sector record of the cell (y << 6) + x;
   false when x or y is 0x40 or more */
bool CEcoManager::CellRecordBit(uint8_t game::map::MapSector::*field, uint32_t bit, uint32_t x, uint32_t y)
{
    if (x >= 0x40 || y >= 0x40)
        return false;
    const uint32_t cell = (y << 6) + x;
    const uint8_t value = game::map::MapSector::Record(cell).*field;
    return ((value >> bit) & 1) != 0;
}

/* 0x4FA030 (slot 53, thiscall, three stack arguments, ret 0xC): bit 0 of the byte at 0x7DB3CF + 42 * cell, cell = (y << 6) + x;
   the object argument is not read, and x or y of 0x40 or more gives false, as in the original */
bool CEcoManager::Slot53(const void *, uint32_t x, uint32_t y)
{
    return CellRecordBit(&game::map::MapSector::flags, 0, x, y);
}

/* 0x4FA070 (slot 54, thiscall, three stack arguments, ret 0xC): bit 0 of the byte at 0x7DB3CF + 42 * cell, cell = (y << 6) + x;
   the object argument is not read, and x or y of 0x40 or more gives false, as in the original */
bool CEcoManager::Slot54(const void *, uint32_t x, uint32_t y)
{
    return CellRecordBit(&game::map::MapSector::flags, 0, x, y);
}

/* 0x4FA0B0 (slot 55, thiscall, three stack arguments, ret 0xC): bit 1 of the byte at 0x7DB3CF + 42 * cell, cell = (y << 6) + x;
   the object argument is not read, and x or y of 0x40 or more gives false, as in the original */
bool CEcoManager::Slot55(const void *, uint32_t x, uint32_t y)
{
    return CellRecordBit(&game::map::MapSector::flags, 1, x, y);
}

/* 0x4FA0F0 (slot 56, thiscall, three stack arguments, ret 0xC): bit 1 of the byte at 0x7DB3D0 + 42 * cell, cell = (y << 6) + x;
   the object argument is not read, and x or y of 0x40 or more gives false, as in the original */
bool CEcoManager::Slot56(const void *, uint32_t x, uint32_t y)
{
    return CellRecordBit(&game::map::MapSector::neighbourFlags28, 1, x, y);
}

/* 0x4FA130 (slot 57, thiscall, three stack arguments, ret 0xC): bit 2 of the byte at 0x7DB3CF + 42 * cell, cell = (y << 6) + x;
   the object argument is not read, and x or y of 0x40 or more gives false, as in the original */
bool CEcoManager::Slot57(const void *, uint32_t x, uint32_t y)
{
    return CellRecordBit(&game::map::MapSector::flags, 2, x, y);
}

/* 0x4FA170 (slot 58, thiscall, three stack arguments, ret 0xC): bit 2 of the byte at 0x7DB3D0 + 42 * cell, cell = (y << 6) + x;
   the object argument is not read, and x or y of 0x40 or more gives false, as in the original */
bool CEcoManager::Slot58(const void *, uint32_t x, uint32_t y)
{
    return CellRecordBit(&game::map::MapSector::neighbourFlags28, 2, x, y);
}

/* 0x4FA300 (slot 61, thiscall, four stack arguments, ret 0x10): the byte at 0x7DB3C8 + 42 * cell + value, cell = (y << 6) + x;
   0 when x or y is 0x40 or more. The object argument is not read, as in the original */
uint32_t CEcoManager::Slot61(const void *, int32_t value, uint32_t x, uint32_t y)
{
    if (x >= 0x40 || y >= 0x40)
        return 0;
    const uint32_t cell = (y << 6) + x;
    return game::map::MapSector::Record(cell).Bucket(static_cast<uint32_t>(value));
}

/* 0x4F91C0 (slot 37, thiscall, two stack arguments: a record whose dword at +4 is an index, and an argument; ret 8): the
   same shape as slot 36, with the callee 0x49C2C0 (thiscall, one stack argument, ret 4). Called by address: the entry's type
   is not named yet */
uint32_t CEcoManager::Slot37(const void *record, uint32_t argument)
{
    const uint32_t index = static_cast<const CEcoManager *>(record)->sectorId_;
    void *const entry = CEcoSectorManager::Instance().slots[index];
    return static_cast<uint32_t>(reinterpret_cast<game::ecosector::CEcoSector *>(entry)->KeyValueByte(argument));
}

/* 0x4F91E0 (slot 38, thiscall, two stack arguments: a record whose dword at +4 is an index, and an argument; ret 8): the
   same shape as slot 36, with the callee 0x49A900 (thiscall, one stack argument, ret 4). Called by address: the entry's type
   is not named yet */
uint32_t CEcoManager::Slot38(const void *record, uint32_t argument)
{
    const uint32_t index = static_cast<const CEcoManager *>(record)->sectorId_;
    void *const entry = CEcoSectorManager::Instance().slots[index];
    return static_cast<uint32_t>(reinterpret_cast<game::ecosector::CEcoSector *>(entry)->Word24(static_cast<int>(argument)));
}

/* 0x49A960 (thiscall, one stack argument: the index, ret 4; returns eax): the sum of the virtual slot 10 (HitPoints) results over a chain of
   objects. The chain starts at the word of the index in the table at +0x130 (16-bit ids); each id is an index into the object table
   (CObjectList), and the next id is the word at +0x2A of its object. self is taken as the CEcoSector whose words130 it reads (the callers call it by address). */
uint32_t CC_THISCALL S4R_EntryChainSum49A960(uint8_t *self, uint32_t index)
{
    uint32_t id = reinterpret_cast<const game::ecosector::CEcoSector *>(self)->words130[index];
    uint32_t sum = 0;
    while (id != 0) {
        sum += game::simulation::CObjectList::Instance()[id]->HitPoints();
        id = static_cast<const game::simulation::CPile *>(game::simulation::CObjectList::Instance()[id])->word2A;
    }
    return sum;
}

/* 0x49BEB0 (thiscall, one stack argument: the key, ret 4; returns eax): the table 0x64FFB0 holds (key, value) pairs of 8 bytes,
   the keys zero-terminated. The first entry whose key is the argument (or the zero terminator) gives the value; a value of -1 returns 0,
   otherwise the signed byte at self + value + 0x2A4. self is taken as a CEcoSector (keyedSectorBytes), as 0x49A960. */
int32_t S4R_EntryLookup49BEB0(uint8_t *self, uint32_t key)
{
    const game::ecosector::SectorKeyEntry *table = game::ecosector::CEcoSector::KeyedSectorTable();
    uint32_t k = 0;
    while (table[k].key != key && table[k].key != 0u) {
        ++k;
    }
    const uint32_t value = table[k].slot;
    if (value == 0xFFFFFFFFu) {
        return 0;
    }
    return static_cast<int32_t>(reinterpret_cast<const game::ecosector::CEcoSector *>(self)->keyedSectorBytes[value]);
}

/* 0x4F91A0 (slot 36, thiscall, two stack arguments: a record whose dword at +4 is an index, and an argument; ret 8): the
   callee 0x49A960 (thiscall, one stack argument, ret 4) on the entry at that index in CEcoSectorManager::slots, with the argument
   pushed; the callee's result is returned. Called by address: the entry's type is not named yet */
uint32_t CEcoManager::Slot36(const void *record, uint32_t argument)
{
    const uint32_t index = static_cast<const CEcoManager *>(record)->sectorId_;
    void *const entry = CEcoSectorManager::Instance().slots[index];
    return S4R_EntryChainSum49A960(static_cast<uint8_t *>(entry), argument);
}

/* the object of kind 8 for an id, or null: Instance()[id] when its kind byte is 8 */
const game::simulation::CBuilding *CEcoManager::KindEightObject(uint32_t id)
{
    const game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    if (object == 0 || object->kind != game::simulation::ObjectKind::Building)
        return 0;
    return static_cast<const game::simulation::CBuilding *>(object);
}

/* 0x4FBBB0 (stdcall, one stack argument: the kind-8 entry; ret 4). The original's first instruction loads its argument into ecx, so the
   caller's ecx is not read. The tile index of the entry's packed position at +0x4C is y * width + x (as 0x420290 gives it, with the
   map width of Landscape). The word of that tile in the table at 0x681DFC selects a 20-byte record at 0x9040FC; the result is the high
   word of the record's first dword. */
uint32_t CEcoManager::EntryRecordHighWord(const game::simulation::CBuilding *entry)
{
    const uint32_t packed = static_cast<uint32_t>(entry->point4C);
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint32_t tile = (static_cast<uint32_t>(static_cast<int32_t>(packed) >> 16) * width) + (packed & 0xFFFFu);
    const uint32_t id = game::map::Landscape::Get().TileIds()[tile];
    const uint32_t firstDword = ::game::map::TileRecord::At(id).SectorDword(); /* 0x9040FC + 20 * id */
    return firstDword >> 16;
}

/* 0x4F9200 (slot 39, thiscall, two stack arguments: the object and kind; ret 8): the vtable call on the object (+0x80, with this
   = this, as the original leaves ecx) gives an index; the lookup at 0x426020 on the global object gives an id, and 0 returns 0.
   Then the chain of kind-8 objects from that id: each entry is tested by 0x4FBBB0 on the object, and counted when its result equals
   the object's dword at +0x4; the chain follows the word at +0x2A until it is 0. The object type is not named yet, so the calls
   stay as the original makes them */
uint32_t CEcoManager::Slot39(void *object, uint32_t kind)
{
    const uint32_t index = static_cast<uint32_t>(static_cast<CEcoManager *>(object)->Slot32());
    const uint32_t first = static_cast<uint32_t>(S4R_CBuildingLists_FirstObject(&game::buildings::CBuildingLists::Instance(), static_cast<int>(index), static_cast<int>(kind)));
    if (first == 0)
        return 0;
    const game::simulation::CBuilding *entry = KindEightObject(first);
    uint32_t count = 0;
    for (;;) {
        const uint32_t result = S4R_CEcoManager_EntryRecordHighWord(entry);
        if (result == static_cast<const CEcoManager *>(object)->sectorId_)
            ++count;
        const uint32_t next = entry->nextInList;
        if (next == 0)
            break;
        entry = KindEightObject(next);
    }
    return count;
}

/* 0x4F9270 (slot 40, thiscall, three stack arguments: the object, kind and the vector; ret 0xC). The vector is emptied (end = begin),
   then the vtable call at +0x80 on the object (with this, as the original leaves ecx) gives an index; the lookup at 0x426020 gives
   an id, and 0 returns 0. Each kind-8 entry along the id chain whose +0x14 field has the mask bits set is tested by 0x4FBBB0 on the
   object; when its result equals the object's dword at +0x4, the current id is inserted into the vector and counted. The chain
   follows the word at +0x2A. The copy loop of the original runs zero times (begin equals end), so it is not ported */
uint32_t CEcoManager::Slot40(void *object, uint32_t kind, void *vector)
{
    util::DwordVector *const ids = static_cast<util::DwordVector *>(vector);
    const uint32_t index = static_cast<uint32_t>(static_cast<CEcoManager *>(object)->Slot32());
    ids->last = ids->first;
    uint32_t current = static_cast<uint32_t>(S4R_CBuildingLists_FirstObject(&game::buildings::CBuildingLists::Instance(), static_cast<int>(index), static_cast<int>(kind)));
    if (current == 0)
        return 0;
    uint32_t count = 0;
    for (;;) {
        const game::simulation::CBuilding *entry = KindEightObject(current);
        if (entry->HasFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25)) {
            const uint32_t result = S4R_CEcoManager_EntryRecordHighWord(entry);
            if (result == static_cast<const CEcoManager *>(object)->sectorId_) {
                S4R_DwordVector_InsertN_42F6E0(ids, ids->last, 1, &current);
                ++count;
            }
        }
        current = entry->nextInList;
        if (current == 0)
            break;
    }
    return count;
}

/* 0x4F97F0 (slot 46, stdcall, ret 0xC: the object, value and the vector). It clears the vector (end = begin), starts a CEcoBlockQueue
   from the object's sector id, and pops cells until the queue is empty. For each popped cell (x = low byte,
   y = high byte) the object's vtable slot 42 is called with (object, value, x, y); when it is nonzero, slot 42 is called again and a
   CellRecord {value, low word of that result, x, y, 1} is inserted at the end of the vector. The result is the element count, or 0
   when the vector's begin is null. The queue's destructor (0x4F6BF0) is a bare ret, so it is not called. */
uint32_t CEcoManager::Slot46(void *object, uint32_t value, void *vector)
{
    return FillCellVector(object, value, vector, &CEcoManager::Slot42);
}

/* 0x4F9670 (slot 45, stdcall, ret 0xC): the same flood fill as slot 46; the two tests go through the vtable slot at +0xA4 (slot 41) */
uint32_t CEcoManager::Slot45(void *object, uint32_t value, void *vector)
{
    return FillCellVector(object, value, vector, &CEcoManager::Slot41);
}

uint32_t CEcoManager::FillCellVector(void *object, uint32_t value, void *vector, CellTest testSlot)
{
    CEcoTripleList *const list = static_cast<CEcoTripleList *>(vector);
    const CEcoManager *const manager = static_cast<const CEcoManager *>(object);
    list->end = list->begin;
    CEcoBlockQueue queue;
    queue.Reset();
    queue.Init(manager->sectorId_);
    while (!queue.IsEmpty()) {
        const uint32_t cell = static_cast<uint32_t>(queue.NextCell());
        const uint32_t x = cell & 0xFF;
        const uint32_t y = (cell >> 8) & 0xFF;
        if ((manager->*testSlot)(static_cast<int32_t>(value), x, y) != 0) {
            CellRecord record = {};
            record.value = value;
            record.result = static_cast<uint16_t>((manager->*testSlot)(static_cast<int32_t>(value), x, y));
            record.x = static_cast<uint16_t>(x);
            record.y = static_cast<uint16_t>(y);
            record.flag = 1;
            S4R_CEcoTripleList_Insert(list, list->end, 1, reinterpret_cast<const CEcoTriple *>(&record));
        }
    }
    const uint32_t begin = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(list->begin));
    if (begin == 0)
        return 0;
    const uint32_t end = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(list->end));
    return static_cast<uint32_t>(static_cast<int32_t>(end - begin) / static_cast<int32_t>(sizeof(CEcoTriple)));
}

uint32_t CC_STDCALL S4R_CEcoManager_Slot46(void *object, uint32_t value, void *vector)
{
    return CEcoManager::Slot46(object, value, vector);
}

uint32_t CC_STDCALL S4R_CEcoManager_Slot45(void *object, uint32_t value, void *vector)
{
    return CEcoManager::Slot45(object, value, vector);
}

/* 0x4F9570 (slot 44, stdcall, four stack arguments: the object, kind, x and y; ret 0x10; ecx is written before it is read, so it is
   not a this). 0 when x or y is 0x40 or more, or when x << 4 or y << 4 is not below the map width (unsigned). Otherwise the positions
   xs = (x << 4) + j and ys = (y << 4) + i, for i (outer) and j (inner) from 0 to 15, are walked. A position with xs above the map width
   ends the inner loop; one with ys above it ends both loops. For each position the object's vtable slot 49 (+0xC4) is called with
   (object, d + xs, d + ys), where d is 1 for kind 0x70, 2 for 0x60 and 0 otherwise. When it returns nonzero, the object's vtable slot 59
   (+0xEC) is called with (object, kind, xs, ys) and its result is added to the total, which is returned. The width is read again after
   each position, as the original reloads it from the global at 0x6829A8 (the map width). */
uint32_t CEcoManager::Slot44(void *object, uint32_t kind, uint32_t x, uint32_t y)
{
    if (x >= 0x40 || y >= 0x40)
        return 0;
    const uint32_t px = x << 4;
    const uint32_t py = y << 4;
    uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    if (px >= width || py >= width)
        return 0;
    const int32_t d = kind == 0x70 ? 1 : (kind == 0x60 ? 2 : 0);
    CEcoManager *const manager = static_cast<CEcoManager *>(object);
    uint32_t total = 0;
    for (uint32_t i = 0; i < 16; ++i) {
        for (uint32_t j = 0; j < 16; ++j) {
            const int32_t xs = static_cast<int32_t>(px + j);
            if (xs > static_cast<int32_t>(width))
                break;
            const int32_t ys = static_cast<int32_t>(py + i);
            if (ys > static_cast<int32_t>(width)) {
                i = 16;
                break;
            }
            if (manager->Slot49(static_cast<uint32_t>(d + xs), static_cast<uint32_t>(d + ys)))
                total += manager->Slot59(static_cast<int32_t>(kind), static_cast<uint32_t>(xs), static_cast<uint32_t>(ys));
            width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
        }
    }
    return total;
}

uint32_t CC_STDCALL S4R_CEcoManager_Slot44(void *object, uint32_t kind, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot44(object, kind, x, y);
}

/* 0x4F9950 (slot 47, stdcall, ret 0xC: the object, value and the vector). The vector's copy loop runs zero times (its end is compared
   with itself). The erase helper 0x4FD050 (a bare ret 8, which does nothing) is not called; end = begin. When the entry pointer table entry for the sector id is null, the
   result is 0. Otherwise the grid scan of ScanCellGrid runs, testing through vtable slot 41 (+0xA4) and inserting through 0x4FCD20. */
uint32_t CEcoManager::Slot47(void *object, uint32_t value, void *vector)
{
    CEcoTripleList *const list = static_cast<CEcoTripleList *>(vector);
    list->end = list->begin;
    const uint32_t index = static_cast<const CEcoManager *>(object)->sectorId_;
    if (CEcoSectorManager::Instance().slots[index] == nullptr)
        return 0;
    return ScanCellGrid(object, value, vector, &CEcoManager::Slot41, reinterpret_cast<uint32_t>(&S4R_CEcoTripleList_Insert));
}

uint32_t CC_STDCALL S4R_CEcoManager_Slot47(void *object, uint32_t value, void *vector)
{
    return CEcoManager::Slot47(object, value, vector);
}

/* the count of one case of slot 27, for the neighbour pairs i = 0 to last (inclusive): the pair at 0x66E6EC + 4i (dx at +0, dy at +1,
   both signed) moves (x, y); the cell (cy * width + cx) is taken when both coordinates are below the map width (unsigned), its kind's
   high nibble is nibble and its flag byte has no bit 0x0D. Then 0x437B10 (cdecl, the cell) gives v, which counts when v is 7 or
   below (countAbove false) or above 7 (countAbove true), both signed. */
static uint32_t CountNeighbourCells(uint32_t x, uint32_t y, int32_t last, uint8_t nibble, bool countAbove)
{
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    uint32_t count = 0;
    for (int32_t i = 0; i <= last; ++i) {
        const int8_t *const pair = ::game::CellOffsetTable::Spiral() + 4u * static_cast<uint32_t>(i);
        const uint32_t xx = x + static_cast<uint32_t>(static_cast<int32_t>(pair[0]));
        const uint32_t yy = y + static_cast<uint32_t>(static_cast<int32_t>(pair[1]));
        if (xx >= width || yy >= width)
            continue;
        const uint32_t cell = yy * width + xx;
        const uint8_t kindByte = static_cast<uint8_t>(game::map::Landscape::Get().Cells()[cell].kind);
        if ((kindByte & 0xF0u) != nibble)
            continue;
        if ((game::map::Landscape::Get().CellFlags()[cell] & 0x0Du) != 0)
            continue;
        const int32_t v = game::map::Landscape::MaxSlopeAt(static_cast<int32_t>(cell));
        if (countAbove ? (v > 7) : (v <= 7))
            ++count;
    }
    return count;
}

/* 0x4F8E50 (slot 27, stdcall, four stack arguments: the object, value, x and y; ret 0x10; ecx is written before it is read, so it is
   not a this). The object's virtual slot 31 (vtable +0x7C, Lookup83) with value gives r; r above 7 becomes 7 (signed). The word at 0x66E5BE + 4 * r is the last index. The case then comes from value:
   11 (nibble 0x10, counts v <= 7), 35 (nibble 0x10, counts v > 7), 36 (nibble 0x40, counts v <= 7) and 82 (nibble 0x10, counts v > 7);
   every other value returns 0. The switch table at 0x4F90B0 (indexed by value - 11, with the default for all but these four) and the
   jump table at 0x4F909C were read from the exe, and the four cases were compared line by line. */
uint32_t CEcoManager::Slot27(const void *object, uint32_t value, uint32_t x, uint32_t y)
{
    int32_t r = static_cast<const CEcoManager *>(object)->Slot31(value);
    if (r > 7)
        r = 7;
    const int32_t last = static_cast<int32_t>(*reinterpret_cast<const uint16_t *>(static_cast<uintptr_t>(::game::RingStepTable::Bytes(0x06u) + 4u * static_cast<uint32_t>(r))));
    switch (value) {
    case 11:
        return CountNeighbourCells(x, y, last, 0x10, false);
    case 35:
        return CountNeighbourCells(x, y, last, 0x10, true);
    case 36:
        return CountNeighbourCells(x, y, last, 0x40, false);
    case 82:
        return CountNeighbourCells(x, y, last, 0x10, true);
    default:
        return 0;
    }
}

uint32_t CC_STDCALL S4R_CEcoManager_Slot27(const void *object, uint32_t value, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot27(object, value, x, y);
}

/* 0x4F9B10 (slot 48, stdcall, ret 0xC: the object, value and the vector). The vector is emptied (the erase helper 0x4FD050 is a bare ret 8,
   so it is not called) and end = begin. When the entry pointer table entry for the sector id is null, the result is 0. Otherwise the grid scan of
   ScanCellGrid runs, testing through vtable slot 42 and inserting through 0x4FCD20. */
uint32_t CEcoManager::Slot48(void *object, uint32_t value, void *vector)
{
    CEcoTripleList *const list = static_cast<CEcoTripleList *>(vector);
    list->end = list->begin;
    const uint32_t index = static_cast<const CEcoManager *>(object)->sectorId_;
    if (CEcoSectorManager::Instance().slots[index] == nullptr)
        return 0;
    return ScanCellGrid(object, value, vector, &CEcoManager::Slot42, reinterpret_cast<uint32_t>(&S4R_CEcoTripleList_Insert));
}

/* 0x4FA4B0 (slot 63, stdcall, ret 0xC): the same grid scan as slot 48 without the entry pointer check. The vector is emptied (the erase helper 0x4FD390 is a bare ret 8,
   so it is not called, and the copy loop before it moves nothing) and end = begin; the tests go through vtable slot 61 (+0xF4) and the insert through 0x4FD060, which is the
   same vector insert as 0x4FCD20 (count of free slots against n, then the copy). */
uint32_t CEcoManager::Slot63(void *object, uint32_t value, void *vector)
{
    CEcoTripleList *const list = static_cast<CEcoTripleList *>(vector);
    list->end = list->begin;
    return ScanCellGrid(object, value, vector, &CEcoManager::Slot61, reinterpret_cast<uint32_t>(&S4R_CEcoTripleList_Insert));
}

/* the grid scan shared by slots 47, 48 and 63. The mask is (1 << r) >> 1 with r the object's vtable slot 32 result (Field8Of, which
   ignores its this). For each x below maxX_ and each y below maxY_, the cell word at
   CTiling::BlockTileHead and the visited byte CTiling::BlockOwnerByte are read. A cell is skipped when the low byte of its visited word has
   mask bits set, when RecordChainHasOwner of its word is true, or when the test at testSlotOffset is zero. Otherwise the test is
   called again and a CellRecord {value, low word of that result, x, y, flag 0} is inserted at the end of the vector through
   insertAddress. The result is the element count, or 0 when begin is null. */
uint32_t CEcoManager::ScanCellGrid(void *object, uint32_t value, void *vector, CellTest testSlot, uint32_t insertAddress)
{
    CEcoManager *const self = static_cast<CEcoManager *>(object);
    CEcoTripleList *const list = static_cast<CEcoTripleList *>(vector);
    typedef void(CC_THISCALL * Insert)(void *self, void *position, uint32_t count, const void *value);

    const int32_t r = self->Slot32();
    const uint8_t mask = static_cast<uint8_t>((1u << (static_cast<uint32_t>(r) & 0x1F)) >> 1);
    const uint32_t maxX = self->maxX_;
    const uint32_t maxY = self->maxY_;
    for (uint32_t x = 0; x < maxX; ++x) {
        for (uint32_t y = 0; y < maxY; ++y) {
            const uint32_t cell = (y << 6) + x;
            const uint32_t word = game::map::CTiling::BlockTileHead(cell);
            const uint8_t visited = game::map::CTiling::BlockOwnerByte(2 * cell);
            if ((visited & mask) != 0)
                continue;
            if (self->RecordChainHasOwner(word))
                continue;
            if ((self->*testSlot)(static_cast<int32_t>(value), x, y) == 0)
                continue;
            const uint32_t result = (self->*testSlot)(static_cast<int32_t>(value), x, y);
            CellRecord record = {};
            record.value = value;
            record.result = static_cast<uint16_t>(result);
            record.x = static_cast<uint16_t>(x);
            record.y = static_cast<uint16_t>(y);
            record.flag = 0;
            reinterpret_cast<Insert>(insertAddress)(vector, list->end, 1, &record);
        }
    }
    const uint32_t begin = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(list->begin));
    if (begin == 0)
        return 0;
    const uint32_t end = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(list->end));
    return static_cast<uint32_t>(static_cast<int32_t>(end - begin) / static_cast<int32_t>(sizeof(CEcoTriple)));
}

uint32_t CC_STDCALL S4R_CEcoManager_Slot48(void *object, uint32_t value, void *vector)
{
    return CEcoManager::Slot48(object, value, vector);
}

uint32_t CC_STDCALL S4R_CEcoManager_Slot63(void *object, uint32_t value, void *vector)
{
    return CEcoManager::Slot63(object, value, vector);
}

/* the next debug log entry, or null when the ring's index is negative (the index advances by one, masked to 0x7FF) */
CEcoManager::DebugLogEntry *CEcoManager::NextDebugLogEntry()
{
    DebugLogRing *const ring = reinterpret_cast<DebugLogRing *>(&util::CTraceRing::Instance());
    if (ring->next < 0)
        return 0;
    const int32_t index = ring->next;
    ring->next = (index + 1) & 0x7FF;
    return &ring->entries[index];
}

/* posts a game command through the net game */
void CEcoManager::PostLogicEvent(engine::CEvn_Logic &event)
{
    game::net::CNetGame::Current()->Send(&event);
}

/* 0x4FABC0 (slot 69, stdcall, two stack arguments: the request and the building id; ret 8). When the debug log ring's index is not
   negative, one entry is written (the index advances by one, masked to 0x7FF). Then the request's vtable slot 0x80 is called with the
   request, and an event block is posted to the event engine: the id 0x138B, the value through the node link, and the accepted flag in
   the byte at +0x1E. Returns 0. The event block is 11 dwords, and the bytes the original leaves unset are zeroed here. */
uint32_t CEcoManager::Slot69(CEcoManager *request, uint32_t buildingId)
{
    if (DebugLogEntry *entry = NextDebugLogEntry()) {
        entry->textAddress = reinterpret_cast<uint32_t>(kSwitchBuildingStatusText);
        entry->first = request->player_;
        entry->second = request->sectorId_;
        entry->third = buildingId;
    }
    const uint8_t accepted = static_cast<uint8_t>(request->Slot32());
    engine::CEvn_Logic event(kSwitchBuildingEventId, buildingId, accepted);
    PostLogicEvent(event);
    return 0;
}

/* 0x4FBC70 (slot 76, thiscall, one stack argument: the id; ret 4). An id of 0 or 0xFFFF and up returns 0. Otherwise the kind-8 object of
   the id is looked up (KindEightObject); it returns 0 when its dword at +0x14 has bit 0x04000000 set. The sector helper 0x4202D0 is
   called on the object (with the object as ecx), and the result is compared with the target's sector. Returns 1 when they are equal. */
uint8_t CEcoManager::Slot76(CEcoManager *target, uint32_t id)
{
    if (id == 0 || id >= 0xFFFF)
        return 0;
    const game::simulation::CBuilding *object = KindEightObject(id);
    if (object == 0 || object->HasFlag(ObjectFlags::OutOfAction))
        return 0;
    const uint32_t sector = object->CellRecordHighWord();
    return sector == target->sectorId_ ? 1 : 0;
}

/* 0x4FACA0 (slot 70, stdcall, six stack arguments; ret 0x18). The debug log ring gets a SendNetMessage entry: the first dword is the
   request's player and the second its sector, the third is left as it is. The event block is then posted: its id is the message id, and
   when the message id is 0x13A3 the third argument is packed with the fourth into one dword and the sixth is the last value (otherwise
   the third and the fourth are stored as they are). The byte at +0x1E is the low byte of the fifth argument, and the last dword is 0 for
   0x13A3 and 1 otherwise. Returns 0. */
uint32_t CEcoManager::Slot70(CEcoManager *request, uint32_t messageId, uint32_t wParam, uint32_t lParam, uint32_t arg5, uint32_t arg6)
{
    if (DebugLogEntry *entry = NextDebugLogEntry()) {
        entry->textAddress = reinterpret_cast<uint32_t>(kSendNetMessageText);
        entry->first = request->player_;
        entry->second = request->sectorId_;
    }
    const bool packed = messageId == kNetMessageId;
    engine::CEvn_Logic event(messageId, packed ? ((wParam & 0xFFFF) << 16) | (lParam & 0xFFFF) : wParam,
                             static_cast<uint8_t>(arg5));
    event.lParam = packed ? arg6 : lParam;
    PostLogicEvent(event);
    return 0;
}

/* 0x4F8AD0 (slot 25, stdcall, four stack arguments: the request, the building type, x and y; ret 0x10): ConstructBuilding. When the
   debug log ring's index is not negative, one entry is written: the text, the player and the sector of the request, the building type,
   x and y. Then the request's vtable slot 0x80 is called with the request, and an event block is posted: the id 0x13A1, the building
   type, the position packed as (y << 16) + x, the node link value, and the accepted flag in the byte at +0x1E. Returns 0. The original's
   own SEH frame has no try level (trylevel -1 throughout), so it is not reproduced. The bytes the original leaves unset are zeroed. */
uint32_t CEcoManager::Slot25(CEcoManager *request, uint32_t buildingType, uint32_t x, uint32_t y)
{
    if (DebugLogEntry *entry = NextDebugLogEntry()) {
        entry->textAddress = reinterpret_cast<uint32_t>(kConstructBuildingText);
        entry->first = request->player_;
        entry->second = request->sectorId_;
        entry->third = buildingType;
        entry->unused[0] = x;
        entry->unused[1] = y;
    }
    const uint8_t accepted = static_cast<uint8_t>(request->Slot32());
    engine::CEvn_Logic event(kConstructBuildingEventId, buildingType, accepted);
    event.lParam = (y << 16) + x; /* the original: shl ecx, 0x10 on y, then add x */
    PostLogicEvent(event);
    return 0;
}

/* 0x4F8BD0 (slot 26, stdcall, two stack arguments: the request and the building id; ret 8): DestroyBuilding. The same steps as slot 25:
   the debug log entry (the building id is its third word), the request's vtable slot 0x80, then the event block with the id 0x138A,
   the building id as its third dword, a zero fourth dword, the node link value, and the accepted flag at +0x1E. Returns 0. */
uint32_t CEcoManager::Slot26(CEcoManager *request, uint32_t buildingId)
{
    if (DebugLogEntry *entry = NextDebugLogEntry()) {
        entry->textAddress = reinterpret_cast<uint32_t>(kDestroyBuildingText);
        entry->first = request->player_;
        entry->second = request->sectorId_;
        entry->third = buildingId;
    }
    const uint8_t accepted = static_cast<uint8_t>(request->Slot32());
    engine::CEvn_Logic event(kDestroyBuildingEventId, buildingId, accepted);
    PostLogicEvent(event);
    return 0;
}

/* 0x4F93F0 (slot 43, stdcall, six stack arguments: the object, the kind, the cell x and y, and two output pointers; ret 0x18). The
   cell values are scaled by 16, and both scaled values must be below the map width (unsigned); otherwise it returns 0.
   Then a 16 x 16 block from there is walked. For each block cell, with d = 1 for kind 0x70, 2 for kind 0x60 and 0 otherwise, the
   coordinates (x + d, y + d) are tested by the object's vtable slot at +0xC4 and then by its slot at +0xEC, and both must accept. The
   block loop stops inside a row when the block x passes the map width, and altogether when the block y does. The accepted sums give
   the outputs as means (sum / count) when count is not zero, and the result is true then, false otherwise */
uint8_t CEcoManager::Slot43(void *object, uint32_t kind, uint32_t cellX, uint32_t cellY, int32_t *outX, int32_t *outY)
{
    const uint32_t widthBits = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint32_t baseX = cellX << 4;
    const uint32_t baseY = cellY << 4;
    if (!(baseY < widthBits && baseX < widthBits))
        return 0;
    const int32_t width = static_cast<int32_t>(widthBits);
    const int32_t startX = static_cast<int32_t>(baseX);
    const int32_t startY = static_cast<int32_t>(baseY);
    const int32_t d = kind == 0x70 ? 1 : (kind == 0x60 ? 2 : 0);
    const CEcoManager *const manager = static_cast<const CEcoManager *>(object);
    int32_t count = 0;
    int32_t sumX = 0;
    int32_t sumY = 0;
    bool stop = false;
    for (int32_t j = 0; j < 16 && !stop; ++j) {
        for (int32_t i = 0; i < 16; ++i) {
            const int32_t px = startX + i;
            if (px > width)
                break;
            const int32_t py = startY + j;
            if (py > width) {
                stop = true;
                break;
            }
            const int32_t x = px + d;
            const int32_t y = py + d;
            if (!manager->Slot49(static_cast<uint32_t>(x), static_cast<uint32_t>(y)))
                continue;
            if (manager->Slot59(static_cast<int32_t>(kind), static_cast<uint32_t>(px), static_cast<uint32_t>(py)) == 0)
                continue;
            ++count;
            sumX += x;
            sumY += y;
        }
    }
    if (count == 0)
        return 0;
    *outX = sumX / count;
    *outY = sumY / count;
    return 1;
}

/* 0x4F7E00 (slot 7, stdcall, five arguments: the manager, the table index, the centre (x, y, a flag at +8 and a mode at +0xC), the
   vector (begin at +4, end at +8) and the radius; ret 0x14). It returns 0 when the centre pointer or the index is 0 or the table entry
   is null. Otherwise, for each cell (x + dx, y + dy) with dx and dy from -radius to radius, inside the map bounds (the bytes at +0x3FE54
   and +0x3FE55: maxX_, maxY_), it asks the search helper for a record and inserts it at the vector's end. The centre cell is skipped when the flag
   is set. The result is (end - begin) / 76 when begin is not null, and 0 otherwise */
uint32_t CEcoManager::Slot7(void *manager, uint32_t index, const void *centre, void *vector, uint32_t radius)
{
    if (centre == nullptr || index == 0)
        return 0;
    const CEcoManager *const self = static_cast<const CEcoManager *>(manager);
    const CEcoPointerList *const entry = self->pointerLists_[index];
    if (entry == nullptr)
        return 0;
    const LevelQuery *const query = static_cast<const LevelQuery *>(centre);
    const int32_t centreX = query->x;
    const int32_t centreY = query->y;
    const uint32_t skipCentre = query->skipCentre;
    const uint32_t mode = query->level;
    const int32_t maxX = self->maxX_;
    const int32_t maxY = self->maxY_;
    CEcoRecordList *const records = static_cast<CEcoRecordList *>(vector);
    const int32_t r = static_cast<int32_t>(radius);
    for (int32_t dx = -r; dx <= r; ++dx) {
        for (int32_t dy = -r; dy <= r; ++dy) {
            if (dx == 0 && dy == 0 && skipCentre != 0)
                continue;
            const int32_t x = centreX + dx;
            if (x < 0 || x > maxX)
                continue;
            const int32_t y = centreY + dy;
            if (y < 0 || y > maxY)
                continue;
            const uint32_t record = entry->Lookup(static_cast<int32_t>(mode), x, y);
            if (record == 0)
                continue;
            S4R_CEcoRecordList_Insert(records, records->end, 1, reinterpret_cast<const CEcoRecord *>(record));
        }
    }
    const uint32_t begin = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(records->begin));
    if (begin == 0)
        return 0;
    const uint32_t end = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(records->end));
    return static_cast<uint32_t>(static_cast<int32_t>(end - begin) / kSlot7RecordSize);
}

/* 0x4F8890 (slot 15, ret 0xC: the object, column and a selector 0..2). For a selector outside 0..2 it returns 0. Otherwise the object's
   vtable slot at +0x88 (called with the vtable address as this and the object as its one stack argument, ret 4) gives r; the singleton
   from the getter 0x4F70D0 is the this of the helper for the selector, which gets r and column as its stack arguments (ret 8) */
uint32_t CEcoManager::Slot15(void *object, uint32_t column, uint32_t selector)
{
    if (selector > 2)
        return 0;
    const uint32_t r = static_cast<uint32_t>(static_cast<const CEcoManager *>(object)->Slot34());
    EcoBuildingTable *const singleton = EcoBuildingTable::Singleton();
    const int32_t row = static_cast<int32_t>(r);
    switch (selector) {
    case 0:
        return singleton->TableByteB5A(row, column);
    case 1:
        return singleton->TableByteCF9(row, column);
    default:
        return singleton->TableByteE98(row, column);
    }
}

/* 0x4F8A10 (slot 21, thiscall, two stack arguments, the first unused; ret 8): the sub-object at +0x58 of the object of the id
   (CObjectList, read as it is: no check for a missing object, as in the original), and its byte at +0x1D.
   The original loads the id into eax, then writes the byte into al, so eax keeps the id's upper 24 bits: this does the same.
   For a building the sub-object is its IBuildingRole, and the byte is IBuildingRole::hasTarget (+0x1D, named there only as
   "cleared by Init; printed by the dump"); the kind of the object is not checked here.
   No call: the callees are none. */
uint32_t CEcoManager::Slot21(uint32_t unused, uint32_t id)
{
    (void)unused;
    const game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    const uint32_t byte = static_cast<const game::simulation::CBuilding *>(object)->role->hasTarget;
    return (id & 0xFFFFFF00u) | byte;
}

/* 0x4F8A30 (slot 22, thiscall, two stack arguments: the object and column; ret 8): the object's vtable slot at +0x88 gives r; the
   result is dummyValue of the building record 83 * r + column (0x68D1A0 + 848 * index) */
uint32_t CEcoManager::Slot22(void *object, uint32_t column)
{
    const uint32_t r = static_cast<uint32_t>(static_cast<const CEcoManager *>(object)->Slot34());
    const uint32_t index = 83u * r + column;
    return static_cast<uint32_t>(game::buildings::BuildingFootprint::At(index).dummyValue);
}

/* 0x4FAE00 (slot 71, thiscall, one stack argument; ret 4) and 0x4FAE20 (slot 72): see the constants above. The vtable address is
   the this of the vtable call, as the original passes it in ecx; the object is its stack argument; the result is the helper's */
uint32_t CEcoManager::Slot71(void *object)
{
    const uint32_t result = static_cast<uint32_t>(static_cast<const CEcoManager *>(object)->Slot32());
    return game::statistics::CStatistic::Instance().PlayerWord8(result);
}

uint32_t CEcoManager::Slot72(void *object)
{
    const uint32_t result = static_cast<uint32_t>(static_cast<const CEcoManager *>(object)->Slot32());
    /* 0x4B9660 is stdcall: the statistics object the original loads into ecx is not read */
    return static_cast<uint32_t>(S4R_CEcoSectorManager_ValueOfInstance(static_cast<int>(result)));
}

/* 0x4F8CB0 (slot 28, thiscall, two stack arguments: the object and the id; ret 8): calls the object's vtable slot at +0x6C
   with the entry Instance()[id] as this (ecx, left by the original) and four stack arguments: the object, the entry's word at +0xC,
   the low word of its dword at +0x50 and the signed high word. The object type is not named yet */
uint32_t CEcoManager::Slot28(void *object, uint32_t id)
{
    const game::simulation::ObjectBase *entry = game::simulation::CObjectList::Instance()[id];
    const uint32_t objectType = entry->type;
    const uint32_t point50Dword = static_cast<uint32_t>(static_cast<const game::simulation::CBuilding *>(entry)->point50);
    const uint32_t low = point50Dword & 0xFFFF;
    const int32_t high = static_cast<int32_t>(point50Dword) >> 16;
    return static_cast<const CEcoManager *>(object)->Slot27(objectType, low, static_cast<uint32_t>(high));
}

/* 0x4F8910 (slot 16, thiscall, three stack arguments, the first unused; ret 0xC): 0 unless the object id has kind 8; else the
   role's (+0x58) virtual slot 13 with 7 for value 0, 0x20 for value 1 and 0x0F for value 2; 0 for any other value. */
uint32_t CEcoManager::Slot16(uint32_t, uint32_t id, uint32_t value)
{
    const game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    if (object == 0 || object->kind != game::simulation::ObjectKind::Building)
        return 0;
    game::roles::IBuildingRole *const role = static_cast<const game::simulation::CBuilding *>(object)->role;
    if (value == 0)
        return role->VirtualSlot13(kSlot16Argument0);
    if (value == 1)
        return role->VirtualSlot13(kSlot16Argument1);
    if (value == 2)
        return role->VirtualSlot13(kSlot16Argument2);
    return 0;
}

/* 0x4F8840 (slot 14, thiscall, three stack arguments, the first unused; ret 0xC): 0 when the object id has no object or its
   kind byte is not 8; else the role's (+0x58) virtual slot 14 with value gives an id: 0 when that
   id is 0, when its object is missing or not kind 0x10; else that object's virtual slot 10 (HitPoints). */
uint32_t CEcoManager::Slot14(uint32_t, uint32_t id, uint32_t value)
{
    const game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    if (object == 0 || object->kind != game::simulation::ObjectKind::Building)
        return 0;
    const uint32_t second = static_cast<const game::simulation::CBuilding *>(object)->role->VirtualSlot14(static_cast<int32_t>(value));
    if (second == 0)
        return 0;
    game::simulation::ObjectBase *secondObject = game::simulation::CObjectList::Instance()[second];
    if (secondObject == 0 || secondObject->kind != game::simulation::ObjectKind::Pile)
        return 0;
    return secondObject->HitPoints();
}

/* 0x4F8970 (slot 17, thiscall, two stack arguments, the first unused; ret 8): when bit 24 of field14 (+0x14) of the object id is
   set, the result of 0x42D460 on the sub-object at +0x58 (called by address); else 100 (kSlot17ClearResult). The original does
   not check for a missing object, and neither does this port */
uint32_t CEcoManager::Slot17(uint32_t, uint32_t id)
{
    const game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    if (object->HasNoFlag(ObjectFlags::UnderConstruction))
        return kSlot17ClearResult;
    game::roles::IBuildingRole *const role = static_cast<const game::simulation::CBuilding *>(object)->role;
    return static_cast<uint32_t>(static_cast<game::roles::buildings::CBuildingSiteRole *>(role)->ProgressPercent());
}

/* 0x4F8AA0 (slot 24, thiscall, two stack arguments, the first unused; ret 8): 0 when the object id has no object, when its kind
   byte (+0xA) is not 8, or when field14 (+0x14) has the flag 0x04000000; else the result of 0x4202D0 on the object (called by
   address, with the object in ecx as the original does) */
uint32_t CEcoManager::Slot24(uint32_t, uint32_t id)
{
    const game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    if (object == 0)
        return 0;
    if (object->kind != game::simulation::ObjectKind::Building)
        return 0;
    if (object->HasFlag(ObjectFlags::OutOfAction))
        return 0;
    return static_cast<game::simulation::CBuilding *>(const_cast<game::simulation::ObjectBase *>(object))->CellRecordHighWord();
}

/* 0x4F8E10 (slot 30, stdcall, four stack arguments, the first unused; ret 0x10). The original reads the object of the id from the
   object list (CObjectList) and never checks it for null. */
bool CEcoManager::Slot30(uint32_t, uint32_t id, uint32_t *lowWord, uint32_t *highWord)
{
    *lowWord = 0;
    *highWord = 0;
    const game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    const uint32_t point50Dword = static_cast<uint32_t>(static_cast<const game::simulation::CBuilding *>(object)->point50);
    *lowWord = point50Dword & 0xFFFF;
    *highWord = static_cast<uint32_t>(static_cast<int32_t>(point50Dword) >> 16);
    return true;
}

/* 0x4F8A70 (slot 23, thiscall, two stack arguments, the first unused; ret 8): 0 when the kind word (ObjectBase::word0C) of
   the object id is not 0x28, 0x29 or 0x2A; else the result of 0x437670 on the sub-object at +0x58. The original does not check
   for a missing object, and neither does this port. 0x437670 is called by address: its object is not typed yet */
uint32_t CEcoManager::Slot23(uint32_t, uint32_t id)
{
    const uint32_t kind = game::ai::ObjectWordC(id);
    if (kind != static_cast<int>(BuildingKind::Residencesmall) && kind != static_cast<int>(BuildingKind::Residencemedium) &&
        kind != static_cast<int>(BuildingKind::Residencebig))
        return 0;
    const game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    game::roles::IBuildingRole *const role = static_cast<const game::simulation::CBuilding *>(object)->role;
    return static_cast<uint32_t>(static_cast<game::roles::buildings::CResidenceBuildingRole *>(role)->FreeCount());
}

/* the 42-byte cell record at cell * 42 of the table at 0x7DB3A8 (the table of slot 41), copied into dst (the original copies it into its frame) */
static void CopyCellRecord42(uint8_t *dst, uint32_t cell)
{
    const uint8_t *src = reinterpret_cast<const uint8_t *>(&game::map::MapSector::Record(cell));
    for (uint32_t b = 0; b < 42; ++b)
        dst[b] = src[b];
}

/* 0x4F9DB0 (slot 51, thiscall with no this: the object, value, x, y and radius are five stack arguments; ret 0x14; ecx is written
   before it is read). false when x or y is 0x40 or more. The 42-byte record of (x, y) is copied and n = value >> 4 (arithmetic, not
   bounded: a larger n reads the words after the copy, as the original does with the frame): true when its word at n or at 8 + n is
   nonzero. Otherwise, for dx and dy from -radius to radius (dy outer, dx inner) with dx * dx + dy * dy at most radius * radius, except
   (0, 0), the candidate cell (x + dy, y + dx) is taken when x + dy and y + dx lie inside 0 to the bytes at +0x3FE54 and +0x3FE55 of the
   object. Its record is copied and its word at n is tested: true at the first nonzero one. Otherwise false. */
bool CEcoManager::Slot51(const void *object, int32_t value, uint32_t x, uint32_t y, int32_t radius)
{
    if (x >= 0x40 || y >= 0x40)
        return false;
    uint16_t record[21];
    uint8_t *const bytes = reinterpret_cast<uint8_t *>(record);
    CopyCellRecord42(bytes, (y << 6) + x);
    const int32_t layer = value >> 4;
    if (record[8 + layer] != 0)
        return true;
    if (record[layer] != 0)
        return true;
    const int32_t maxX = static_cast<const CEcoManager *>(object)->maxX_;
    const int32_t maxY = static_cast<const CEcoManager *>(object)->maxY_;
    const int32_t radius2 = radius * radius;
    const int32_t cx = static_cast<int32_t>(x);
    const int32_t cy = static_cast<int32_t>(y);
    for (int32_t dy = -radius; dy < radius + 1; ++dy) {
        for (int32_t dx = -radius; dx < radius + 1; ++dx) {
            if (dx * dx + dy * dy > radius2)
                continue;
            if (dx == 0 && dy == 0)
                continue;
            const int32_t xx = cx + dy;
            const int32_t yy = cy + dx;
            if (xx < 0 || xx > maxX || yy < 0 || yy > maxY)
                continue;
            CopyCellRecord42(bytes, (static_cast<uint32_t>(yy) << 6) + static_cast<uint32_t>(xx));
            if (record[layer] != 0)
                return true;
        }
    }
    return false;
}

bool CC_THISCALL S4R_CEcoManager_Slot51(CEcoManager *, const void *object, int32_t value, uint32_t x, uint32_t y, int32_t radius)
{
    const bool r = CEcoManager::Slot51(object, value, x, y, radius);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0x14 here (no tail jump to Slot51) */
    return r;
}

/* 0x4F9F20 (slot 52, thiscall, five stack arguments, ret 0x14): false when x or y is 0x40 or more. The flag of the cell at
   (x, y) at +0x20 + value (Slot61) makes it true. Otherwise every cell (x + dx, y + dy) with dx * dx + dy * dy at most radius
   squared, except the centre, that lies inside the object's bounds (0 to the bytes at +0x3FE54 and +0x3FE55) is probed with the
   object's vtable slot 61 (+0xF4): true for the first probe that returns nonzero. The probe is called with the neighbour's x in
   ecx and the stack arguments object, value, x, y, as the original does. The record byte is read from the table directly; the
   original copies the record into the frame first, which gives the same value for value 0 to 9 */
bool CEcoManager::Slot52(const void *object, int32_t value, uint32_t x, uint32_t y, uint32_t radius)
{
    if (x >= 0x40 || y >= 0x40)
        return false;
    if (Slot61(object, value, x, y) != 0)
        return true;
    const int32_t maxX = static_cast<const CEcoManager *>(object)->maxX_;
    const int32_t maxY = static_cast<const CEcoManager *>(object)->maxY_;
    const int32_t r = static_cast<int32_t>(radius);
    const int32_t cx = static_cast<int32_t>(x);
    const int32_t cy = static_cast<int32_t>(y);
    for (int32_t dx = -r; dx < r + 1; ++dx)
    {
        for (int32_t dy = -r; dy < r + 1; ++dy)
        {
            if (dx * dx + dy * dy > r * r)
                continue;
            if (dx == 0 && dy == 0)
                continue;
            const int32_t nx = cx + dx;
            const int32_t ny = cy + dy;
            if (nx < 0 || nx > maxX || ny < 0 || ny > maxY)
                continue;
            if (static_cast<const CEcoManager *>(object)->Slot61(value, static_cast<uint32_t>(nx), static_cast<uint32_t>(ny)) != 0)
                return true;
        }
    }
    return false;
}

/* 0x4FBF20 (slot 82, thiscall, one stack argument, ret 4): calls GetConfig (0x5994E0, S4R_GetConfig) and returns its result,
   the configuration manager. The argument is not read */
void *CEcoManager::Slot82(uint32_t)
{
    return S4R_GetConfig();
}

/* 0x4FA770 (slot 65, thiscall, three stack arguments, ret 0xC): scans the 16 x 16 cells (16x + 1 to 16x + 16, 16y + 1 to 16y + 16)
   for the first cell whose terrain kind has the high nibble 0x60, going from the last row and the last column backwards. Returns
   (cell y << 16) + cell x of that cell, or 0 when no cell matches. The object is not read. As in the original there is no bound
   check on the block */
uint32_t CEcoManager::Slot65(const void *, uint32_t x, uint32_t y)
{
    const game::map::Landscape land = game::map::Landscape::Get();
    const uint32_t width = static_cast<uint32_t>(land.Size());
    for (uint32_t cellY = 16 * y + 16; cellY > 16 * y; --cellY)
    {
        for (uint32_t cellX = 16 * x + 16; cellX > 16 * x; --cellX)
        {
            if (engine::IsInGroup(land.KindAt(cellY * width + cellX), engine::CellKind::River0))
                return (cellY << 16) + cellX;
        }
    }
    return 0;
}

/* 0x4FA7F0 (slot 66, stdcall, five stack arguments, ret 0x14). The list of the player (PointerListOf) is searched for the
   query's cell at the query's level (Lookup). A target below that level copies the children of the found node into out, one
   record each, and returns how many were copied; for a query level 0x40 and a target 0x10 it copies the grandchildren of the
   children instead, skipping the empty ones. A target above the query level copies the node found at the target level (the
   cell halved) into out[0] and returns 0, as the original does. A null query or out, an empty list, or a target equal to the
   query level returns 0. Each record written gets the target as its level word (cellAndLevel[3]) before the copy. */
namespace {

/* the node at an address taken from a pointer list (the elements are tree nodes) */
const game::ecosector::CEcoTreeNode *NodeAt(uint32_t address)
{
    return reinterpret_cast<const game::ecosector::CEcoTreeNode *>(static_cast<uintptr_t>(address));
}

/* 0x4FBD40 (CopyReusingItems) with the node read as a record, as the original does: the node's first bytes are the record */
void CopyNodeRecord(uint32_t address, game::ecosector::CEcoRecord *dst)
{
    game::ecosector::CEcoRecord::CopyReusingItems(
        reinterpret_cast<const game::ecosector::CEcoRecord *>(static_cast<uintptr_t>(address)), dst);
}

} /* namespace */

uint32_t CEcoManager::Slot66(const void *object, uint32_t player, uint32_t targetLevel, const LevelQuery *query, game::ecosector::CEcoRecord *out)
{
    if (query == nullptr || out == nullptr)
        return 0;
    game::ecosector::CEcoPointerList *list = PointerListOf(static_cast<const CEcoManager *>(object), player);
    if (list == nullptr)
        return 0;
    const int32_t target = static_cast<int32_t>(targetLevel);
    const int32_t level = static_cast<int32_t>(query->level);
    if (target == level)
        return 0;
    if (target > level) {
        const uint32_t node = list->Lookup(target, query->x >> 1, query->y >> 1);
        if (node == 0)
            return 0;
        out->cellAndLevel[3] = targetLevel;
        CopyNodeRecord(node, out);
        return 0;
    }

    const uint32_t top = list->Lookup(level, query->x, query->y);
    if (top == 0)
        return 0;
    const game::ecosector::CEcoTreeNode *topNode = NodeAt(top);
    uint32_t count = 0;
    if (level == 0x40 && target == 0x10) {
        for (uint32_t i = 0; i < game::ecosector::CEcoTreeNode::ChildCount(); ++i) {
            const uint32_t mid = topNode->Child(static_cast<int32_t>(i));
            if (mid == 0)
                continue;
            const game::ecosector::CEcoTreeNode *midNode = NodeAt(mid);
            for (uint32_t j = 0; j < game::ecosector::CEcoTreeNode::ChildCount(); ++j) {
                const uint32_t grandchild = midNode->Child(static_cast<int32_t>(j));
                if (grandchild == 0)
                    continue;
                game::ecosector::CEcoRecord *dst = out + count;
                dst->cellAndLevel[3] = targetLevel;
                CopyNodeRecord(grandchild, dst);
                ++count;
            }
        }
        return count;
    }

    for (uint32_t i = 0; i < game::ecosector::CEcoTreeNode::ChildCount(); ++i) {
        const uint32_t child = topNode->Child(static_cast<int32_t>(i));
        if (child == 0)
            continue;
        game::ecosector::CEcoRecord *dst = out + count;
        dst->cellAndLevel[3] = targetLevel;
        CopyNodeRecord(child, dst);
        ++count;
    }
    return count;
}

/* 0x4FA1B0 (slot 59, thiscall, four stack arguments, ret 0x10): false (0) when x or y is not below the map width. Otherwise the
   terrain byte at y * width + x (the byte table is a pointer at 0x681E0C) gives 0 when its high nibble differs from value, and
   its low nibble otherwise. The object is not read */
uint32_t CEcoManager::Slot59(const void *, int32_t value, uint32_t x, uint32_t y)
{
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    if (x >= width || y >= width)
        return 0;
    const uint8_t *terrain = game::map::Landscape::Get().LevelBytes();  /* the pointer to the terrain bytes */
    const uint32_t byte = terrain[y * width + x];
    if ((byte & 0xF0) != static_cast<uint32_t>(value))
        return 0;
    return byte & 0xF;
}

/* 0x4FA200 (slot 60, thiscall, four stack arguments, ret 0x10): compares the high nibble of the terrain kind (byte +1 of the
   cell record) of the cell (x, y) with 0x10 * (value - 1) when value is 2 to 10, and with 0 for any other value. As in the
   original there is no bound check on x and y. The object argument is not read */
bool CEcoManager::Slot60(const void *, int32_t value, uint32_t x, uint32_t y)
{
    const game::map::Landscape land = game::map::Landscape::Get();
    const uint32_t cell = y * static_cast<uint32_t>(land.Size()) + x;
    const uint32_t k = static_cast<uint32_t>(value) - 2;
    /* value 2..10 names the groups from Grass to Mud in order; any other value the water group */
    const engine::CellKind group = (k <= 8) ? static_cast<engine::CellKind>(0x10 * (k + 1)) : engine::CellKind::Water0;
    return engine::IsInGroup(land.KindAt(cell), group);
}

/* 0x4F9CD0 (slot 49, thiscall, three stack arguments, ret 0xC): false when x or y is not below the map width. Otherwise the cell
   index y * width + x selects a word of the table at 0x681DFC, which selects the TileRecord; true when the
   dword at +4 of the object equals the record's ecoSector. The object is read, not written */
bool CEcoManager::Slot49(const void *object, uint32_t x, uint32_t y)
{
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    if (x >= width || y >= width)
        return false;
    const uint16_t *words = game::map::Landscape::Get().TileIds();  /* the pointer to the cell words */
    const uint16_t word = words[y * width + x];
    const uint32_t high = ::game::map::TileRecord::At(word).EcoSector();
    return static_cast<const CEcoManager *>(object)->sectorId_ == high;
}

/* 0x4F9D30 (slot 50, thiscall, three stack arguments, ret 0xC): false when x or y is 0x40 or more. Otherwise the word of the cell
   (CTiling::BlockTileHead((y << 6) + x)) is a record id: false when RecordChainHasOwner(id) on the object is
   false. Else the chain is walked from that id: a record whose first dword has kRecordChainEndFlag set gives true; a record whose
   ecoSector differs from the object's dword at +4 gives true; otherwise the walk goes on with nextId, and an id of 0 gives false. The object is read, not written. Not the same walk as RecordChainHasOwner, which returns
   the opposite results for these two tests. */
bool CEcoManager::Slot50(const void *object, uint32_t x, uint32_t y)
{
    if (x >= 0x40u || y >= 0x40u)
        return false;
    const uint16_t first = game::map::CTiling::BlockTileHead((y << 6) + x);
    if (!static_cast<const CEcoManager *>(object)->RecordChainHasOwner(first))
        return false;
    const uint32_t ownerField = static_cast<const CEcoManager *>(object)->sectorId_;
    uint32_t id = first;
    for (;;) {
        const game::map::TileRecord &record = ::game::map::TileRecord::At(id);
        if ((record.Flags() & kRecordChainEndFlag) != 0)
            return true;
        if (record.EcoSector() != ownerField)
            return true;
        id = record.NextId();
        if (id == 0)
            return false;
    }
}

/* 0x4F7410 (stdcall, ret 0xC; ecx is saved and overwritten by the original, so it is not an input): the block of 0x3FE60 bytes from
   operator new (0x5B0242); when it is null the result is null, else the constructor 0x4F7480 runs on the block with the three
   arguments (thiscall; ecx = the block) and its result (the block) is returned. The SEH frame of the original only undoes a failed
   construction (no catch) and is not reproduced. */
CEcoManager *CEcoManager::Create(uint32_t sectorId, void *parent, void *items)
{
    void *const block = msvc6::OperatorNew(0x3FE60u);
    if (block == nullptr)
        return nullptr;
    return ::new (block) CEcoManager(sectorId, parent, items);
}

/* 0x4F7480 (thiscall, three stack arguments; ret 0xC; eax = this): the constructor of the block that Create allocates (the field
   offsets are the ones of the object; see the declaration). The SEH frame only undoes a failed construction and is not reproduced. */
CEcoManager::CEcoManager(uint32_t sectorId, void *parent, void *items)
{
    msvc6::EhVectorConstructorIterator(queues_, sizeof(queues_[0]), kPlayerCount,
                                       reinterpret_cast<void (CC_THISCALL *)(void *)>(reinterpret_cast<void *>(&S4R_CEcoBlockQueue_Reset)),
                                       reinterpret_cast<void (CC_THISCALL *)(void *)>(&S4R_CEcoBlockQueue_DtorBody));
    msvc6::EhVectorConstructorIterator(entryLists_, sizeof(entryLists_[0]), kPlayerCount,
                                       reinterpret_cast<void (CC_THISCALL *)(void *)>(reinterpret_cast<void *>(&S4R_ResetSixteenByteRecord_4F7680)),
                                       reinterpret_cast<void (CC_THISCALL *)(void *)>(&S4R_CEcoListItemList_ReleaseStorage));
    msvc6::EhVectorConstructorIterator(candidateLists_, sizeof(candidateLists_[0]), kPlayerCount,
                                       reinterpret_cast<void (CC_THISCALL *)(void *)>(reinterpret_cast<void *>(&S4R_ResetSixteenByteRecord_4F76A0)),
                                       reinterpret_cast<void (CC_THISCALL *)(void *)>(&S4R_CEcoFlaggedPairList_ClearItems));
    items_ = items;
    parent_ = parent;
    /* the original clears the dwords from +0x4 up to parent_: the fields and the element arrays built above */
    for (uint32_t *word = &sectorId_, *const end = reinterpret_cast<uint32_t *>(&parent_); word != end; ++word)
        *word = 0;
    if (++LiveCount() != 0)
        EcoBuildingTable::Singleton();

    sectorId_ = sectorId;
    player_ = game::ecosector::CEcoSectorManager::SectorSlot(sectorId)->owner;
    const uint8_t halfWidth = static_cast<uint8_t>(game::map::Landscape::Get().Size() / 16);
    maxX_ = halfWidth;
    maxY_ = halfWidth;
}

/* 0x4FAEE0 (cdecl, no arguments; ret 0): the live count at 0x7D2804 goes down by one, and the new count is returned */
uint32_t CEcoManager::DecrementLiveCount()
{
    return --LiveCount();
}

/* 0x4F8640 (slot 10, stdcall, ret 0x14): the object's vtable slot 0x88 is called as in slot 31 (the vtable pointer as this, the
   object as the stack argument) and its result t indexes two entries: B1 = Index(t, firstColumn) and B2 = Index(t, secondColumn), where Index
   is the thiscall 0x4F7130 (EcoBuildingTable::TableEntry) on the singleton that 0x4F70D0 returns. The singleton is fetched before each lookup, as the original
   does. When HexDistance of the offset from pos1 to pos2 is below 5 the test is true. Otherwise it is false when one of four
   bounds fails and true when none fails. Positions are packed: x in the low word, y in the high word (signed). The four signed
   bytes of an entry are read at +0..+3. The SEH frame of 0x4F70D0 is not rebuilt in this file. */
bool CEcoManager::PairBoundsTest(void *object, uint32_t firstColumn, uint32_t pos1, uint32_t secondColumn, uint32_t pos2)
{
    const uint32_t t = static_cast<uint32_t>(static_cast<const CEcoManager *>(object)->Slot34());

    const EcoBuildingTable::Entry *const b1 = EcoBuildingTable::Singleton()->TableEntry(t, firstColumn);
    const EcoBuildingTable::Entry *const b2 = EcoBuildingTable::Singleton()->TableEntry(t, secondColumn);

    const int32_t x1 = static_cast<int32_t>(pos1 & 0xFFFFu);
    const int32_t y1 = static_cast<int32_t>(pos1) >> 16;
    const int32_t x2 = static_cast<int32_t>(pos2 & 0xFFFFu);
    const int32_t y2 = static_cast<int32_t>(pos2) >> 16;
    if (game::map::HexDistance(x2 - x1, y2 - y1) < 5)
        return true;
    if (x1 + b1->minDx > x2 + b2->maxDx)
        return false;
    if (x1 + b1->maxDx < x2 + b2->minDx)
        return false;
    if (y1 + b1->minDy > y2 + b2->maxDy)
        return false;
    if (y1 + b1->maxDy < y2 + b2->minDy)
        return false;
    return true;
}

/* 0x4F9100 (slot 31) and 0x4F9160 (slot 35): mov eax, [esp + 4]; push eax; mov ecx, [eax]; call [ecx + 0x88]; then
   r = eax, index = arg2 + r * 83, and the dword at table + index * 848 is returned (ret 8). As in slot 34, the vtable
   pointer is passed as this and the object as the stack argument. Only the field differs: workingAreaRadius (0x68D19C) for slot 31,
   influenceRadius (0x68D194) for slot 35. */
int32_t CEcoManager::Lookup83(const void *object, uint32_t offset, int32_t game::buildings::BuildingFootprint::*field)
{
    const uint32_t r = static_cast<uint32_t>(static_cast<const CEcoManager *>(object)->Slot34());
    const uint32_t index = offset + r * 83u;
    return game::buildings::BuildingFootprint::At(index).*field;
}

/* 0x4F77A0 (slot 33): mov eax, [esp + 4]; mov eax, [eax + 4]; ret 4 (the argument's sectorId_; romans1 logs show +4 = 2). The argument is a CEcoManager, see slot 32. */
/* 0x4FBF30 (slot 83): mov eax, [esp + 4]; mov eax, [eax + 0x3FE58]; ret 4 (parent_ of the argument). */
int32_t CEcoManager::Field3FE58Of(const void *object)
{
    return static_cast<int32_t>(reinterpret_cast<uintptr_t>(static_cast<const CEcoManager *>(object)->parent_));
}

/* 0x4FBF40 (slot 84): mov eax, [esp + 4]; mov eax, [eax + 0x3FE5C]; ret 4 (items_ of the argument). */
int32_t CEcoManager::Field3FE5COf(const void *object)
{
    return static_cast<int32_t>(reinterpret_cast<uintptr_t>(static_cast<const CEcoManager *>(object)->items_));
}

/* Shared by slots 77 and 79: the entry at index sectorId_ in the table CEcoSectorManager::slots. */
const game::ecosector::CEcoSector *CEcoManager::IndexedEntry() const
{
    return CEcoSectorManager::Instance().slots[sectorId_];
}

/* 0x4FBCC0 (slot 77, ret 0): mov eax, [ecx + 4]; mov ecx, [table + eax*4]; xor eax, eax; mov ax, [ecx + 0x20]; ret (the word, zero-extended). */
uint32_t CEcoManager::Word20OfIndexedEntry() const
{
    return IndexedEntry()->word20;
}

/* 0x4FBD10 (slot 79, ret 0): mov eax, [ecx + 4]; mov ecx, [table + eax*4]; xor eax, eax; mov al, [ecx + 0x1E]; ret (the byte, zero-extended). */
uint32_t CEcoManager::Byte1EOfIndexedEntry() const
{
    return IndexedEntry()->limitMargin;
}

/* 0x4FBD20 (slot 80, ret 4): mov eax, [ecx + 4]; xor edx, edx; mov ecx, [table + eax*4]; mov eax, [esp + 4]; mov dl, [ecx + 0x1E];
   sub eax, edx; push eax; call 0x49DB70 (the setter, thiscall with the entry as ecx; it cleans its own argument); ret 4.
   The slot returns what the setter leaves in eax: the value clamped to 0..99. */
uint32_t CEcoManager::SetByte1EOfIndexedEntry(int32_t value)
{
    const uint32_t current = Byte1EOfIndexedEntry();
    return reinterpret_cast<game::ecosector::CEcoEntry *>(const_cast<CEcoSector *>(IndexedEntry()))
        ->SetByte1E(value - static_cast<int32_t>(current));
}

/* 0x4FBCE0 (slot 78, ret 4): mov eax, [ecx + 4]; xor edx, edx; mov ecx, [table + eax*4]; mov eax, [esp + 4]; mov dx, [ecx + 0x20];
   sub eax, edx; push eax; push 1; call 0x49C370 (thiscall with the entry as ecx; it cleans its two arguments); ret 4.
   The slot returns what the setter leaves in eax: 1 when the word clamps to 5 or 0x3E7, else the word at +0x26 (the bound). */
uint32_t CEcoManager::SetWord20OfIndexedEntry(int32_t value)
{
    const uint32_t current = Word20OfIndexedEntry();
    return static_cast<uint32_t>(const_cast<CEcoSector *>(IndexedEntry())->StepMode(1, value - static_cast<int32_t>(current)));
}

/* 0x4F87A0 (slot 12, ret 0xC): the cell at (x, y) is index width * y + x (unsigned) of the word grid whose pointer is at 0x681E08;
   a nonzero id there returns the result of the cdecl helper 0x402D90 (that id when its object is of kind 8, else 0), and a zero id returns 0. */
uint32_t CEcoManager::ObjectAtCell(uint32_t unusedArg, int32_t x, int32_t y)
{
    const uint32_t index = static_cast<uint32_t>(game::map::Landscape::Get().Size()) * static_cast<uint32_t>(y) + static_cast<uint32_t>(x);
    const uint16_t *grid = ::game::map::Landscape::Get().CellWords();
    const uint32_t id = grid[index];
    if (id == 0)
        return 0;
    return game::simulation::CObjectList::KindEightIdOrZero(id);
}

/* 0x4F87E0 (slot 13, ret 0x10): the object table entry for id; when the object exists, its byte +0x0A is 8 and dword +0x14 has
   bit 0x4000000 clear, the low word of its packed position (dword +0x18) goes to *x and the high word, arithmetic-shifted, to *y and
   the result is 1. Otherwise both outputs are 0 and the result is 0. */
uint8_t CEcoManager::TryGetObjectPosition(uint32_t unusedArg, uint32_t id, uint32_t *x, int32_t *y)
{
    const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
    if (obj != nullptr && obj->kind == game::simulation::ObjectKind::Building && obj->HasNoFlag(ObjectFlags::OutOfAction)) {
        const int32_t packed = static_cast<int>(obj->pos);
        *x = static_cast<uint32_t>(packed) & 0xFFFFu;
        *y = packed >> 16;
        return 1;
    }
    *x = 0;
    *y = 0;
    return 0;
}

/* 0x4F8720 (slot 11, ret 0xC): push ebx; mov ebx, [esp + 0x10] (the packed position pos); the sector is BlockY * 64 + BlockX of pos,
   the head id is the word at +8 of its 20-byte record; for each id the object is table[id]: a null object or a byte +0x0A other than 8
   stops the walk (the original reads [object + 0x4C] there, a fault that no observed run reaches). The visitor's vtable slot 10 (+0x28)
   is called with the vtable as this and (visitor, arg2, pos, word +0x0C, dword +0x4C); a nonzero result returns the id. The word at
   +0x1E is the next id. Returns 0 when the chain ends. */
uint32_t CEcoManager::FindObjectInSector(void *visitor, int32_t arg2, int32_t pos)
{
    const game::map::MapPosition position(pos);
    const uint32_t sector = static_cast<uint32_t>(position.BlockY() * 64 + position.BlockX());
    /* the head id at +8 of the 20-byte record of the sector: entry 5 * sector + 2 of the 4-byte cell lists (WalkCellList::head) */
    uint32_t id = game::movement::WalkTables::CellLists()[5 * sector + kSectorChainHeadOffset / 4].head;
    while (id != 0) {
        const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
        if (obj == nullptr || obj->kind != game::simulation::ObjectKind::Building)
            return 0;
        const bool found = static_cast<CEcoManager *>(visitor)->Slot10(static_cast<uint32_t>(arg2), static_cast<uint32_t>(pos), obj->type, static_cast<uint32_t>(static_cast<const game::simulation::CBuilding *>(obj)->point4C));
        if (found)
            return id;
        id = obj->nextId;
    }
    return 0;
}

int32_t CEcoManager::Field4Of(const CEcoManager *manager)
{
    return static_cast<int32_t>(manager->sectorId_);
}

/* 0x4FBB60 (slot 32): mov eax, [esp + 4]; mov eax, [eax + 8]; ret 4 (the argument's player_). The argument is a CEcoManager
   (its first dword is the CEcoManager vtable 0x5F5264; romans1 logs show +8 = 2 on every call). */
int32_t CEcoManager::Field8Of(const CEcoManager *manager)
{
    return static_cast<int32_t>(manager->player_);
}

/* 0x4FAE40 (slot 73): mov eax, [0xA32A04]; mov eax, [eax + 0x20]; ret 4: the game tick, read through game::CGameClock */
int32_t CEcoManager::Field20OfGlobalObject()
{
    return game::CGameClock::Instance().GetTick();
}

/* 0x4FAE50 (slot 74): the word at 0x66E5C0 + index * 4 (zero extended), minus one (dec eax); ret 4 */
int32_t CEcoManager::WordTableMinusOne(uint32_t index)
{
    const uint16_t word = *reinterpret_cast<const uint16_t *>(::game::RingStepTable::Bytes(0x08u) + index * 4);
    return static_cast<int32_t>(word) - 1;
}

/* 0x4FAE70 (slot 75): two signed bytes of the table at 0x66E6EC + index * 4, stored as dwords; ret 0xC. The index is not
   checked; the callers stay below the word of slot 74 */
void CEcoManager::ByteTablePair(uint32_t index, int32_t *first, int32_t *second)
{
    const int8_t *entry = ::game::CellOffsetTable::Spiral() + index * 4;
    *first = static_cast<int32_t>(entry[0]);
    *second = static_cast<int32_t>(entry[1]);
}

/* the per-player list of slot 8 (null when none) */
game::ecosector::CEcoPointerList *CEcoManager::PointerListOf(const CEcoManager *manager, uint32_t player)
{
    return manager->pointerLists_[player];
}

/* 0x4F7CB0 (slot 8, four stack arguments, ret 0x10; the ecx of the call is overwritten and not read). Player 0 and a player
   with no list return 0. Otherwise each element of the player's list is a node: mode 0x40 pushes the element itself to the
   records (a game::ecosector::CEcoRecord copy of its first 76 bytes); any other mode walks the node's four children; mode 0x20 pushes each
   non-null child; any other mode pushes each non-null grandchild. The result is the size of the records (0 when empty). */
int32_t CEcoManager::CollectRecords(CEcoManager *manager, uint32_t mode, uint32_t player, game::ecosector::CEcoRecordList *records)
{
    if (player == 0)
        return 0;
    game::ecosector::CEcoPointerList *list = PointerListOf(manager, player);
    if (list == 0)
        return 0;

    const uint32_t count = list->Size();
    for (uint32_t i = 0; i < count; ++i) {
        const uint32_t item = list->At(static_cast<int32_t>(i));
        if (mode == 0x40) {
            records->Insert(records->end, 1, reinterpret_cast<const game::ecosector::CEcoRecord *>(static_cast<uintptr_t>(item)));
            continue;
        }

        const game::ecosector::CEcoTreeNode *node = reinterpret_cast<const game::ecosector::CEcoTreeNode *>(static_cast<uintptr_t>(item));
        for (int32_t j = 0; j < static_cast<int32_t>(game::ecosector::CEcoTreeNode::ChildCount()); ++j) {
            const game::ecosector::CEcoTreeNode *child = reinterpret_cast<const game::ecosector::CEcoTreeNode *>(static_cast<uintptr_t>(node->Child(j)));
            if (child == 0)
                continue;
            if (mode == 0x20) {
                records->Insert(records->end, 1, reinterpret_cast<const game::ecosector::CEcoRecord *>(child));
                continue;
            }
            for (int32_t k = 0; k < static_cast<int32_t>(game::ecosector::CEcoTreeNode::ChildCount()); ++k) {
                const uint32_t grandchild = child->Child(k);
                if (grandchild != 0)
                    records->Insert(records->end, 1, reinterpret_cast<const game::ecosector::CEcoRecord *>(static_cast<uintptr_t>(grandchild)));
            }
        }
    }

    if (records->begin == 0)
        return 0;
    return static_cast<int32_t>(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(records->end) - reinterpret_cast<uintptr_t>(records->begin)) / sizeof(game::ecosector::CEcoRecord));
}

/* the thiscall thunks of the rebuilt slots; the object is not used */
int32_t CC_THISCALL S4R_CEcoManager_Slot0(CEcoManager *, uint32_t)
{
    return CEcoManager::Constant2();
}

int32_t CC_THISCALL S4R_CEcoManager_Slot32(CEcoManager *, const CEcoManager *manager)
{
    return CEcoManager::Field8Of(manager);
}

bool CC_THISCALL S4R_CEcoManager_Slot9(CEcoManager *, void *object, uint32_t player, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot9(object, player, x, y);
}

bool CC_THISCALL S4R_CEcoManager_Slot29(CEcoManager *, void *object, uint32_t first, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot29(object, first, x, y);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot18(CEcoManager *, const void *object, uint32_t id)
{
    return CEcoManager::Slot18(object, id);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot20(CEcoManager *, const void *object, uint32_t id)
{
    return CEcoManager::Slot20(object, id);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot19(CEcoManager *, const void *object, uint32_t id)
{
    return CEcoManager::Slot19(object, id);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot41(CEcoManager *, const void *object, int32_t value, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot41(object, value, x, y);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot42(CEcoManager *, const void *object, int32_t value, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot42(object, value, x, y);
}

bool CC_THISCALL S4R_CEcoManager_Slot53(CEcoManager *, const void *object, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot53(object, x, y);
}

bool CC_THISCALL S4R_CEcoManager_Slot54(CEcoManager *, const void *object, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot54(object, x, y);
}

bool CC_THISCALL S4R_CEcoManager_Slot55(CEcoManager *, const void *object, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot55(object, x, y);
}

bool CC_THISCALL S4R_CEcoManager_Slot56(CEcoManager *, const void *object, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot56(object, x, y);
}

bool CC_THISCALL S4R_CEcoManager_Slot57(CEcoManager *, const void *object, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot57(object, x, y);
}

bool CC_THISCALL S4R_CEcoManager_Slot58(CEcoManager *, const void *object, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot58(object, x, y);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot61(CEcoManager *, const void *object, int32_t value, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot61(object, value, x, y);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot37(CEcoManager *, const void *record, uint32_t argument)
{
    return CEcoManager::Slot37(record, argument);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot38(CEcoManager *, const void *record, uint32_t argument)
{
    return CEcoManager::Slot38(record, argument);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot36(CEcoManager *, const void *record, uint32_t argument)
{
    return CEcoManager::Slot36(record, argument);
}

/* 0x4FBBB0: the entry test (stdcall, one stack argument; ret 4) */
uint32_t CC_STDCALL S4R_CEcoManager_EntryRecordHighWord(const game::simulation::CBuilding *entry)
{
    const uint32_t result = game::ecosector::CEcoManager::EntryRecordHighWord(entry);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot40(CEcoManager *self, void *object, uint32_t kind, void *vector)
{
    return self->Slot40(object, kind, vector);
}

uint8_t CC_STDCALL S4R_CEcoManager_Slot43(void *object, uint32_t kind, uint32_t cellX, uint32_t cellY, int32_t *outX, int32_t *outY)
{
    return CEcoManager::Slot43(object, kind, cellX, cellY, outX, outY);
}

uint8_t CC_THISCALL S4R_CEcoManager_Slot76(void *target, uint32_t id)
{
    return CEcoManager::Slot76(static_cast<CEcoManager *>(target), id);
}

uint32_t CC_STDCALL S4R_CEcoManager_Slot70(void *request, uint32_t messageId, uint32_t wParam, uint32_t lParam, uint32_t arg5, uint32_t arg6)
{
    return CEcoManager::Slot70(static_cast<CEcoManager *>(request), messageId, wParam, lParam, arg5, arg6);
}

uint32_t CC_STDCALL S4R_CEcoManager_Slot69(void *request, uint32_t buildingId)
{
    return CEcoManager::Slot69(static_cast<CEcoManager *>(request), buildingId);
}

uint32_t CC_STDCALL S4R_CEcoManager_Slot25(void *request, uint32_t buildingType, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot25(static_cast<CEcoManager *>(request), buildingType, x, y);
}

uint32_t CC_STDCALL S4R_CEcoManager_Slot26(void *request, uint32_t buildingId)
{
    return CEcoManager::Slot26(static_cast<CEcoManager *>(request), buildingId);
}

uint32_t CC_STDCALL S4R_CEcoManager_Slot7(void *manager, uint32_t index, const void *centre, void *vector, uint32_t radius)
{
    return CEcoManager::Slot7(manager, index, centre, vector, radius);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot15(CEcoManager *, void *object, uint32_t column, uint32_t selector)
{
    return CEcoManager::Slot15(object, column, selector);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot21(CEcoManager *, uint32_t unused, uint32_t id)
{
    uint32_t result = CEcoManager::Slot21(unused, id);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot22(CEcoManager *, void *object, uint32_t column)
{
    return CEcoManager::Slot22(object, column);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot39(CEcoManager *self, void *object, uint32_t kind)
{
    return self->Slot39(object, kind);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot71(CEcoManager *, void *object)
{
    return CEcoManager::Slot71(object);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot72(CEcoManager *, void *object)
{
    return CEcoManager::Slot72(object);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot28(CEcoManager *, void *object, uint32_t id)
{
    return CEcoManager::Slot28(object, id);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot16(CEcoManager *, uint32_t unused, uint32_t id, uint32_t value)
{
    return CEcoManager::Slot16(unused, id, value);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot14(CEcoManager *, uint32_t unused, uint32_t id, uint32_t value)
{
    return CEcoManager::Slot14(unused, id, value);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot17(CEcoManager *, uint32_t unused, uint32_t id)
{
    return CEcoManager::Slot17(unused, id);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot24(CEcoManager *, uint32_t unused, uint32_t id)
{
    return CEcoManager::Slot24(unused, id);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot23(CEcoManager *, uint32_t unused, uint32_t id)
{
    return CEcoManager::Slot23(unused, id);
}

bool CC_STDCALL S4R_CEcoManager_Slot30(uint32_t unused, uint32_t id, uint32_t *lowWord, uint32_t *highWord)
{
    const bool result = CEcoManager::Slot30(unused, id, lowWord, highWord);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CEcoManager_Slot52(CEcoManager *, const void *object, int32_t value, uint32_t x, uint32_t y, uint32_t radius)
{
    return CEcoManager::Slot52(object, value, x, y, radius);
}

void *CC_THISCALL S4R_CEcoManager_Slot82(CEcoManager *, uint32_t argument)
{
    return CEcoManager::Slot82(argument);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot65(CEcoManager *, const void *object, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot65(object, x, y);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot66(CEcoManager *, const void *object, uint32_t player, uint32_t targetLevel, const CEcoManager::LevelQuery *query, game::ecosector::CEcoRecord *out)
{
    return CEcoManager::Slot66(object, player, targetLevel, query, out);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot59(CEcoManager *, const void *object, int32_t value, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot59(object, value, x, y);
}

bool CC_THISCALL S4R_CEcoManager_Slot60(CEcoManager *, const void *object, int32_t value, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot60(object, value, x, y);
}

bool CC_THISCALL S4R_CEcoManager_Slot49(CEcoManager *, const void *object, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot49(object, x, y);
}

bool CC_THISCALL S4R_CEcoManager_Slot50(CEcoManager *, const void *object, uint32_t x, uint32_t y)
{
    return CEcoManager::Slot50(object, x, y);
}

bool CC_THISCALL S4R_CEcoManager_Slot10(CEcoManager *, void *object, uint32_t firstColumn, uint32_t pos1, uint32_t secondColumn, uint32_t pos2)
{
    return CEcoManager::PairBoundsTest(object, firstColumn, pos1, secondColumn, pos2);
}

/* 0x4F7130 (thiscall, ret 8): the table entry thunk; not a vtable slot, so only the address hook uses it */
uint8_t *CC_THISCALL S4R_CEcoManager_TableEntry(EcoBuildingTable *self, uint32_t row, uint32_t column)
{
    uint8_t *entry = reinterpret_cast<uint8_t *>(self->TableEntry(row, column));
    S4R_NO_TAIL_JUMP();
    return entry;
}

/* 0x4F7190 (thiscall, two stack arguments: row, column; ret 8): the byte table thunk of slot 15 (the table at +0xB5A) */
uint32_t CC_THISCALL S4R_CEcoManager_TableByteB5A(EcoBuildingTable *self, int32_t row, uint32_t column)
{
    const uint32_t value = self->TableByteB5A(row, column);
    S4R_NO_TAIL_JUMP();
    return value;
}

/* 0x4F71C0 (thiscall, ret 8): the table thunk at +0xCF9 */
uint32_t CC_THISCALL S4R_CEcoManager_TableByteCF9(EcoBuildingTable *self, int32_t row, uint32_t column)
{
    const uint32_t value = self->TableByteCF9(row, column);
    S4R_NO_TAIL_JUMP();
    return value;
}

/* 0x4F71F0 (thiscall, ret 8): the table thunk at +0xE98 */
uint32_t CC_THISCALL S4R_CEcoManager_TableByteE98(EcoBuildingTable *self, int32_t row, uint32_t column)
{
    const uint32_t value = self->TableByteE98(row, column);
    S4R_NO_TAIL_JUMP();
    return value;
}

void CC_THISCALL S4R_CEcoManager_InitEntryTable(EcoBuildingTable *self)
{
    self->InitEntryTable();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEcoManager_InitWordCounts(EcoBuildingTable *self)
{
    self->InitWordCounts();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEcoManager_InitByteTableB5A(EcoBuildingTable *self)
{
    self->InitByteTableB5A();
    S4R_NO_TAIL_JUMP();
}

/* 0x4F7410: thunk to CEcoManager::Create (stdcall, three stack arguments, ret 0xC; eax = the object or null) */
CEcoManager *CC_STDCALL S4R_CEcoManager_Create(uint32_t sectorId, void *parent, void *items)
{
    CEcoManager *const created = CEcoManager::Create(sectorId, parent, items);
    S4R_NO_TAIL_JUMP();
    return created;
}

/* 0x4F70A0 (thiscall, ret 0; returns this) */
EcoBuildingTable *CC_THISCALL S4R_CEcoManager_Construct(EcoBuildingTable *self)
{
    EcoBuildingTable *const constructed = self->Construct();
    S4R_NO_TAIL_JUMP();
    return constructed;
}

/* 0x4F7480 hook (thiscall, ret 0xC; eax = this) */
CEcoManager *CC_THISCALL S4R_CEcoManager_ConstructSector(CEcoManager *self, uint32_t sectorId, void *parent, void *items)
{
    CEcoManager *const constructed = ::new (self) CEcoManager(sectorId, parent, items);
    return constructed;
}

/* 0x4F70C0 (cdecl, ret 0) */
void CC_CDECL S4R_CEcoManager_ClearSingleton()
{
    EcoBuildingTable::ClearSingleton();
    S4R_NO_TAIL_JUMP();
}

/* 0x4F70D0 (cdecl, ret 0) */
EcoBuildingTable *CC_CDECL S4R_CEcoManager_Singleton()
{
    EcoBuildingTable *const singleton = EcoBuildingTable::Singleton();
    S4R_NO_TAIL_JUMP();
    return singleton;
}

/* 0x4FAEE0 (cdecl, ret 0) */
uint32_t CC_CDECL S4R_CEcoManager_DecrementLiveCount()
{
    const uint32_t count = CEcoManager::DecrementLiveCount();
    S4R_NO_TAIL_JUMP();
    return count;
}

int32_t CC_THISCALL S4R_CEcoManager_Slot34(CEcoManager *, const void *object)
{
    return CEcoManager::Lookup48(object);
}

int32_t CC_THISCALL S4R_CEcoManager_Slot31(CEcoManager *, const void *object, uint32_t offset)
{
    return CEcoManager::Lookup83(object, offset, &game::buildings::BuildingFootprint::workingAreaRadius);
}

int32_t CC_THISCALL S4R_CEcoManager_Slot35(CEcoManager *, const void *object, uint32_t offset)
{
    return CEcoManager::Lookup83(object, offset, &game::buildings::BuildingFootprint::influenceRadius);
}

bool CC_THISCALL S4R_CEcoManager_ClearPlayer(CEcoManager *, void *object, uint32_t player)
{
    const bool r = CEcoManager::ClearPlayer(object, player);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 here (no tail jump to ClearPlayer) */
    return r;
}

void CC_THISCALL S4R_CEcoManager_DtorBody(CEcoManager *self)
{
    self->~CEcoManager();
}

/* 0x4F75A0 (thiscall, ret 0): IAIEcoManager's base destructor, a vptr store on a dying object; nothing to do */
void CC_THISCALL S4R_CEcoManager_SetVtableOnly(CEcoManager *self)
{
    (void)self;
}

void *CC_THISCALL S4R_CEcoManager_DeletingDtor(CEcoManager *self, uint32_t flags)
{
    self->~CEcoManager();
    if ((flags & 1) != 0)
        msvc6::OperatorDelete(self);
    return self;
}

bool CC_THISCALL S4R_CEcoManager_Slot5(CEcoManager *, void *object, uint32_t player, uint32_t arg)
{
    const bool r = CEcoManager::Slot5(object, player, arg);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0xC here (no tail jump to Slot5) */
    return r;
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot2(CEcoManager *, void *object, uint32_t player, uint32_t x, uint32_t y)
{
    const uint32_t r = CEcoManager::Slot2(object, player, x, y);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0x10 here (no tail jump to Slot2) */
    return r;
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot3(CEcoManager *, void *object, uint32_t player)
{
    const uint32_t r = CEcoManager::Slot3(object, player);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 here (no tail jump to Slot3) */
    return r;
}

int32_t CC_THISCALL S4R_CEcoManager_Slot33(CEcoManager *, const CEcoManager *manager)
{
    return CEcoManager::Field4Of(manager);
}

int32_t CC_THISCALL S4R_CEcoManager_Slot83(CEcoManager *, const void *object)
{
    return CEcoManager::Field3FE58Of(object);
}

int32_t CC_THISCALL S4R_CEcoManager_Slot84(CEcoManager *, const void *object)
{
    return CEcoManager::Field3FE5COf(object);
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot77(CEcoManager *self)
{
    return self->Word20OfIndexedEntry();
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot79(CEcoManager *self)
{
    return self->Byte1EOfIndexedEntry();
}

uint32_t CC_THISCALL S4R_CEcoManager_Slot80(CEcoManager *self, int32_t value)
{
    return self->SetByte1EOfIndexedEntry(value);
}

/* 0x4FBCE0 (slot 78) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot78(CEcoManager *self, int32_t value)
{
    return self->SetWord20OfIndexedEntry(value);
}

/* 0x4F87A0 (slot 12) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot12(CEcoManager *self, uint32_t unusedArg, int32_t x, int32_t y)
{
    return CEcoManager::ObjectAtCell(unusedArg, x, y);
}

/* 0x4F87E0 (slot 13) */
uint8_t CC_THISCALL S4R_CEcoManager_Slot13(CEcoManager *self, uint32_t unusedArg, uint32_t id, uint32_t *x, int32_t *y)
{
    return CEcoManager::TryGetObjectPosition(unusedArg, id, x, y);
}

/* 0x4F8720 (slot 11) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot11(CEcoManager *self, void *visitor, int32_t arg2, int32_t pos)
{
    return CEcoManager::FindObjectInSector(visitor, arg2, pos);
}

int32_t CC_THISCALL S4R_CEcoManager_Slot73(CEcoManager *, uint32_t)
{
    return CEcoManager::Field20OfGlobalObject();
}

int32_t CC_THISCALL S4R_CEcoManager_Slot74(CEcoManager *, uint32_t index)
{
    return CEcoManager::WordTableMinusOne(index);
}

void CC_THISCALL S4R_CEcoManager_Slot75(CEcoManager *, uint32_t index, int32_t *first, int32_t *second)
{
    CEcoManager::ByteTablePair(index, first, second);
}

int32_t CC_THISCALL S4R_CEcoManager_Slot8(CEcoManager *, CEcoManager *manager, uint32_t mode, uint32_t player, game::ecosector::CEcoRecordList *records)
{
    return CEcoManager::CollectRecords(manager, mode, player, records);
}

/* 0x4FA350 (slot 62, stdcall: source, player and out; ret 0xC; ecx is not used). A flood fill over the cells of the source:
   the queue (CEcoBlockQueue, a local) is reset and started from the source's owner; `out` is emptied (the original's copy
   loop of the old elements compares a register with itself and never runs, so only end = begin takes effect). While the
   queue has cells, the next one (x = its low byte, y = its high byte) is probed with ProbeSource; a non-zero probe probes
   again for the value and inserts {player, value, x, y, 1} at the end of out through the original's vector insert
   (0x4FD060, thiscall, pos, count, value; ret 0xC). The result is the element count of out (0 without storage).
   The original's SEH frame guards only the queue, whose destructor (0x4F6BF0) is a bare ret, and there is no catch block:
   the frame is not rebuilt. */
int32_t CEcoManager::Slot62(void *source, uint32_t player, game::ecosector::CEcoTripleList *out)
{
    game::ecosector::CEcoBlockQueue queue;
    queue.Reset();
    out->end = out->begin;
    queue.Init(static_cast<const CEcoManager *>(source)->sectorId_);
    while (!queue.IsEmpty()) {
        const uint32_t cell = static_cast<uint32_t>(queue.NextCell());
        const uint32_t x = cell & 0xFFu;
        const uint32_t y = (cell >> 8) & 0xFFu;
        if (static_cast<const CEcoManager *>(source)->Slot61(static_cast<int32_t>(player), x, y) != 0) {
            game::ecosector::CEcoTriple item = game::ecosector::CEcoTriple();
            item.owner = player;
            item.value = static_cast<uint16_t>(static_cast<const CEcoManager *>(source)->Slot61(static_cast<int32_t>(player), x, y));
            item.x = static_cast<uint16_t>(x);
            item.y = static_cast<uint16_t>(y);
            item.flag = 1;
            out->Insert(out->end, 1u, &item);
        }
    }
    if (out->begin == 0)
        return 0;
    return static_cast<int32_t>(out->end - out->begin);
}

int32_t CC_THISCALL S4R_CEcoManager_Slot62(game::ecosector::CEcoManager *self, void *source, uint32_t player, game::ecosector::CEcoTripleList *out)
{
    (void)self;
    const int32_t count = game::ecosector::CEcoManager::Slot62(source, player, out);
    /* the function returns the count, so the thunk keeps its own return (see the checkrets note in SKILL.md) */
    S4R_NO_TAIL_JUMP();
    return count;
}

/* the trace step of the command posts (PostCommand and slot 29): when the sync trace ring is on, its next entry gets
   {format, source+8, source+4, first, second, third}; Next() returns null when the ring is off. */
void CEcoManager::TraceCommand(const char *format, void *source, uint32_t first, uint32_t second, uint32_t third)
{
    if (util::STraceEntry *entry = util::CTraceRing::Instance().Next()) {
        entry->format = format;
        entry->a = static_cast<const CEcoManager *>(source)->player_;
        entry->b = static_cast<const CEcoManager *>(source)->sectorId_;
        entry->c = first;
        entry->d = second;
        entry->e = third;
    }
}

/* the body of slots 67 and 68 (stdcall: source, first, second and third; ret 0x10; ecx is not read). Posts a game command:
   1. the sync trace ring (CTraceRing, when it is on) gets an entry {format, source+8, source+4, first, second, third};
   2. the source's virtual slot 32 is called with the source as its only stdcall argument; its byte result is the player;
   3. a CEvn_Logic of the given type is built with wParam = (first & 0xFFFF) << 16 | (second & 0xFFFF), lParam = third and
      that player, and it goes to the session through CNetGame::Current()->Send.
   The result is always 0. The original's SEH frame guards this call and the send; its state is only -1 and there is no
   catch block, so the frame is not rebuilt. */
int32_t CEcoManager::PostCommand(void *source, uint32_t first, uint32_t second, uint32_t third, const char *format, unsigned eventType)
{
    TraceCommand(format, source, first, second, third);
    const uint8_t player = static_cast<uint8_t>(static_cast<const CEcoManager *>(source)->Slot32());
    const unsigned wParam = ((first & 0xFFFFu) << 16) | (second & 0xFFFFu);
    engine::CEvn_Logic ev(eventType, wParam, player);
    ev.lParam = third;
    game::net::CNetGame::Current()->Send(&ev);
    return 0;
}

/* 0x4FA9A0 (slot 67): PostCommand with the format at 0x65E090 and the event type 0x13A9 */
int32_t CEcoManager::Slot67(void *source, uint32_t first, uint32_t second, uint32_t third)
{
    return PostCommand(source, first, second, third, "CEcoManager::SendProduceOrder(): player %i, eco-sector %i, building id %i, good %i, amount %i", engine::EvnEventType::kProduceOrder);
}

/* 0x4FAAB0 (slot 68): PostCommand with the format at 0x65E0F0 and the event type 0x13B7 */
int32_t CEcoManager::Slot68(void *source, uint32_t first, uint32_t second, uint32_t third)
{
    return PostCommand(source, first, second, third, "CEcoManager::RecruteSpecialist(): player %i, eco-sector %i, building id %i, settler type %i, amount %i", engine::EvnEventType::kRecruitSpecialist);
}

int32_t CC_THISCALL S4R_CEcoManager_Slot67(game::ecosector::CEcoManager *self, void *source, uint32_t first, uint32_t second, uint32_t third)
{
    (void)self;
    const int32_t result = game::ecosector::CEcoManager::Slot67(source, first, second, third);
    /* the function returns 0, so the thunk keeps its own return (see the checkrets note in SKILL.md) */
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CEcoManager_Slot68(game::ecosector::CEcoManager *self, void *source, uint32_t first, uint32_t second, uint32_t third)
{
    (void)self;
    const int32_t result = game::ecosector::CEcoManager::Slot68(source, first, second, third);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4FA650 (slot 64, stdcall: source and out; ret 8; ecx is not read). A flood fill like slot 62, over the cells of the source:
   the queue (CEcoBlockQueue, a local) is reset and started from the source's owner (+4); out (a DwordVector) is emptied (the
   original's copy loop of the old elements compares a register with itself and never runs, so only end = begin takes effect).
   For each cell taken from the queue, ProbeCell asks the source; a non-zero answer inserts the dword (y << 16) | x at the end
   of out (the fill insert of 0x42F6E0, which is util::DwordVector::InsertN). The result is the element count of out (0 without
   storage). The original's SEH frame guards only the queue, whose destructor (0x4F6BF0) is a bare ret, and there is no catch
   block: the frame is not rebuilt. */
int32_t CEcoManager::Slot64(void *source, util::DwordVector *out)
{
    game::ecosector::CEcoBlockQueue queue;
    queue.Reset();
    out->last = out->first;
    queue.Init(static_cast<const CEcoManager *>(source)->sectorId_);
    while (!queue.IsEmpty()) {
        const uint32_t cell = static_cast<uint32_t>(queue.NextCell());
        const uint32_t x = cell & 0xFFu;
        const uint32_t y = (cell >> 8) & 0xFFu;
        if (static_cast<const CEcoManager *>(source)->Slot50(x, y)) {
            const uint32_t packed = (y << 16) | x;
            out->InsertN(out->last, 1, &packed);
        }
    }
    return static_cast<int32_t>(out->Size());
}

int32_t CC_THISCALL S4R_CEcoManager_Slot64(game::ecosector::CEcoManager *self, void *source, util::DwordVector *out)
{
    (void)self;
    return game::ecosector::CEcoManager::Slot64(source, out);
}

/* 0x4FBAD0 (thiscall: this is ecx, the record id is the stack argument, ret 4). Walks the chain of TileRecords from the id: a record whose first dword has kRecordChainEndFlag set ends the walk with false; a record
   whose ecoSector equals this object's sectorId_ gives true; otherwise the walk continues with nextId, and an id of 0 ends it with false. A zero id is false at once. */
bool CEcoManager::RecordChainHasOwner(uint32_t recordId) const
{
    const uint32_t indexField = sectorId_;
    uint32_t id = recordId;
    if (id == 0) {
        return false;
    }
    for (;;) {
        const game::map::TileRecord &record = ::game::map::TileRecord::At(id);
        if ((record.Flags() & kRecordChainEndFlag) != 0) {
            return false;
        }
        const uint32_t owner = record.EcoSector();
        if (owner == indexField) {
            return true;
        }
        id = record.NextId();
        if (id == 0) {
            return false;
        }
    }
}

bool CC_THISCALL S4R_CEcoManager_RecordChainHasOwner(game::ecosector::CEcoManager *self, uint32_t recordId)
{
    return self->RecordChainHasOwner(recordId);
}

/* 0x4FBB70 (thiscall: this is ecx, no stack arguments, ret 0). The object's vtable slot 0x88 is called with this pushed as
   the one stack argument and ecx still this (the callee is a method of the object). The result selects a value by a jump
   table: 3 gives 0, and every other result (0, 1, 2, 4, or above 4) gives 1. */
int32_t CEcoManager::ObjectKindIsNotThree() const
{
    const uint32_t kind = static_cast<uint32_t>(Slot34());
    return kind == 3u ? 0 : 1;
}

int32_t CC_THISCALL S4R_CEcoManager_ObjectKindIsNotThree(game::ecosector::CEcoManager *self)
{
    return self->ObjectKindIsNotThree();
}

/* 0x4FBBE0 (thiscall: this is ecx, two stack arguments x and y; ret 8; returns bool; name is a guess). The block is
   (y << 6) + x. Walks the chain from the head word at 0x83DC2C + 4 * block: for each record whose eco sector equals
   sectorId_ (the high word of the dword at +4), the count byte of its link list (+0x10) is read, and the records named
   by the words after it (from +4, 2 bytes each) are tested for bit 0x04000000 of their flags. The first hit gives true;
   otherwise the walk goes on through the next id (+0x0E) until an id of 0 gives false. */
bool CEcoManager::BlockHasFlaggedRecord(uint32_t x, uint32_t y) const
{
    const uint32_t indexField = sectorId_;
    const uint32_t block = (y << 6) + x;
    uint32_t id = game::map::CTiling::BlockTileHead(block);
    while (id != 0) {
        const game::map::TileRecord &record = ::game::map::TileRecord::At(id);
        if (static_cast<uint32_t>(record.EcoSector()) == indexField) {
            const game::map::TileLinkList *const list = record.Links();
            const uint32_t count = list->count;
            for (uint32_t i = 0; i < count; ++i) {
                const uint32_t linked = list->entries[i];
                if ((::game::map::TileRecord::At(linked).Flags() & 0x04000000u) != 0) {
                    return true;
                }
            }
        }
        id = record.NextId();
    }
    return false;
}

bool CC_THISCALL S4R_CEcoManager_BlockHasFlaggedRecord(game::ecosector::CEcoManager *self, uint32_t x, uint32_t y)
{
    return self->BlockHasFlaggedRecord(x, y);
}

/* 0x4FB6A0 (thiscall: this is ecx, four stack arguments: the player (the caller's player, read here as a kind), xx, yy and a
   fourth value that is never read; ret 0x10; returns bool). The object's vtable slots are used as the original does: 0xD4 and
   0xDC test a cell (object, x, y), 0x88 gives the kind of the object, 0xF4 counts (object, kind, x, y), and the kinds in the switch
   have their own tests. The cases (kind: test):
   1 and 7: slot 0xCC (kind 0x70, x, y, 2), else slot 0xA4 (kind 0x70, x, y) is nonzero.
   4: the same with kind 0x60. 5: slot 0xE8 (x, y). 6: slot 0xCC (kind 0, x, y, 2); then BlockHasFlaggedRecord(x, y) is true, or
   one of the 12 cells around (x, y) with a squared offset of 4 or less (not (x, y) itself), inside the map bounds at +0x3FE54 and +0x3FE55, passes slots
   0xD4, 0xDC and BlockHasFlaggedRecord.
   0xE to 0x12: slot 0xA4 with the kind 0x50, 0x20, 0x30, 0x10 or 0x40 (for 0xE, 0xF, 0x10, 0x11, 0x12).
   0x1F and 0x20: slot 0xE0 (x, y). 0x23: slot 0xD0 (kind 6, x, y, 1). 0x24: slot 0xD0 (kind 2, x, y, 1), else slot 0xF4 (2, x, y)
   is nonzero. 0x52: slot 0xD0 (kind 1, x, y, 1), else slot 0xF4 (1, x, y) is nonzero. Any other kind gives true.
   For the kinds outside 0xE to 0x12 the object's kind (slot 0x88) selects the counts: 4 sums slot 0xF4 over (notThree, 3, 2);
   1 or 2 sums it over (3 or 2, notThree); any other sums only notThree; the sum must be positive, else false.
   The SEH frame is not reproduced; the original has no local object with a destructor. The name is a guess. */
bool CEcoManager::CellSuitsKind(uint32_t kind, uint32_t xx, uint32_t yy, uint32_t unusedValue) const
{
    (void)unusedValue;
    if (!Slot53(xx, yy))
        return false;

    const int32_t notThree = ObjectKindIsNotThree();
    if (kind < 0xEu || kind > 0x12u) {
        const int32_t s = Slot34();
        if (s == 4) {
            int32_t sum = Slot61(static_cast<int32_t>(notThree), xx, yy);
            sum += Slot61(3, xx, yy);
            sum += Slot61(2, xx, yy);
            if (sum <= 0)
                return false;
        } else if (s == 2 || s == 1) {
            const uint32_t k = (s == 2) ? 2u : 3u;
            int32_t sum = Slot61(static_cast<int32_t>(k), xx, yy);
            sum += Slot61(static_cast<int32_t>(notThree), xx, yy);
            if (sum <= 0)
                return false;
        } else {
            if (static_cast<int32_t>(Slot61(notThree, xx, yy)) <= 0)
                return false;
        }
    }

    switch (kind) {
    case 1:
    case 7:
        if (Slot51(0x70, xx, yy, 2u))
            return true;
        return Slot41(0x70, xx, yy) != 0;
    case 4:
        if (Slot51(0x60, xx, yy, 2u))
            return true;
        return Slot41(0x60, xx, yy) != 0;
    case 5:
        return Slot58(xx, yy);
    case 6: {
        if (!Slot51(0, xx, yy, 2u))
            return false;
        if (BlockHasFlaggedRecord(xx, yy))
            return true;
        const int32_t boundX = maxX_;
        const int32_t boundY = maxY_;
        for (int32_t a = -2; a <= 2; ++a) {
            for (int32_t b = -2; b <= 2; ++b) {
                if (a * a + b * b > 4)
                    continue;
                if (a == 0 && b == 0)
                    continue;
                const int32_t x = static_cast<int32_t>(xx) + a;
                const int32_t y = static_cast<int32_t>(yy) + b;
                if (x < 0 || x > boundX || y < 0 || y > boundY)
                    continue;
                const uint32_t ux = static_cast<uint32_t>(x);
                const uint32_t uy = static_cast<uint32_t>(y);
                if (Slot53(ux, uy) && Slot55(ux, uy) && BlockHasFlaggedRecord(ux, uy))
                    return true;
            }
        }
        return false;
    }
    case 0xE:
    case 0xF:
    case 0x10:
    case 0x11:
    case 0x12: {
        uint32_t code = 0x40u;
        if (kind == 0xE)
            code = 0x50u;
        else if (kind == 0xF)
            code = 0x20u;
        else if (kind == 0x10)
            code = 0x30u;
        else if (kind == 0x11)
            code = 0x10u;
        return Slot41(static_cast<int32_t>(code), xx, yy) != 0;
    }
    case 0x1F:
    case 0x20:
        return Slot56(xx, yy);
    case 0x23:
        return Slot52(6, xx, yy, 1u);
    case 0x24:
        if (Slot52(2, xx, yy, 1u))
            return true;
        return Slot61(2, xx, yy) != 0;
    case 0x52:
        if (Slot52(1, xx, yy, 1u))
            return true;
        return Slot61(1, xx, yy) != 0;
    default:
        return true;
    }
}

bool CC_THISCALL S4R_CEcoManager_CellSuitsKind(game::ecosector::CEcoManager *self, uint32_t kind, uint32_t xx, uint32_t yy, uint32_t value)
{
    return self->CellSuitsKind(kind, xx, yy, value);
}


/* 0x4FAEA0 (slot 81, stdcall, two stack arguments: id, key; ret 8; ecx is written before it is read, so no this). The object of
   the id from CObjectList counts only when its kind byte (+0x0A) is 8 (Building); its role at +0x58 is passed as ecx to 0x43AE10
   (thiscall, one stack argument key, ret 4), and that call's eax is returned. The original does not check for a missing object:
   the role is then read from address 0x58, which faults, and this port reads the same address. 0x43AE10 is not rebuilt, so it is
   called by its address. */
uint32_t CEcoManager::RoleSumForKey(uint32_t id, uint32_t key)
{
    game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    if (object == nullptr || object->kind != game::simulation::ObjectKind::Building) {
        object = nullptr;
    }
    void *role = object != nullptr
        ? static_cast<void *>(static_cast<game::simulation::CBuilding *>(object)->role)
        : *reinterpret_cast<void *const *>(static_cast<uintptr_t>(0x58u));
    return static_cast<game::roles::buildings::CStorageBuildingRole *>(static_cast<void *>(role))->SumForKey(static_cast<int32_t>(key));
}

uint32_t CC_STDCALL S4R_CEcoManager_Slot81(uint32_t id, uint32_t key)
{
    const uint32_t result = CEcoManager::RoleSumForKey(id, key);
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace game::ecosector {

/* The vtable, in slot order (IAIEcoManager.hpp). */

int32_t CC_STDCALL CEcoManager::Slot0() const
{
    return Constant2();
}

uint32_t CC_STDCALL CEcoManager::Slot2(uint32_t player, uint32_t x, uint32_t y)
{
    return Slot2(this, player, x, y);
}

uint32_t CC_STDCALL CEcoManager::Slot3(uint32_t player)
{
    return Slot3(this, player);
}

bool CC_STDCALL CEcoManager::Slot4(uint32_t player)
{
    return ClearPlayer(this, player);
}

bool CC_STDCALL CEcoManager::Slot5(uint32_t player, uint32_t arg)
{
    return Slot5(this, player, arg);
}

CEcoRecord *CC_STDCALL CEcoManager::Slot6(CEcoRecord *out, uint32_t targetLevel, uint32_t player, uint32_t id1, uint32_t id2, uint32_t id3)
{
    return RecordNearObjects(this, out, targetLevel, player, id1, id2, id3);
}

uint32_t CC_STDCALL CEcoManager::Slot7(uint32_t index, const void *centre, void *vector, uint32_t radius)
{
    return Slot7(this, index, centre, vector, radius);
}

int32_t CC_STDCALL CEcoManager::Slot8(uint32_t mode, uint32_t player, CEcoRecordList *records)
{
    return CollectRecords(this, mode, player, records);
}

bool CC_STDCALL CEcoManager::Slot9(uint32_t player, uint32_t x, uint32_t y)
{
    return Slot9(this, player, x, y);
}

bool CC_STDCALL CEcoManager::Slot10(uint32_t firstColumn, uint32_t pos1, uint32_t secondColumn, uint32_t pos2)
{
    return PairBoundsTest(this, firstColumn, pos1, secondColumn, pos2);
}

uint32_t CC_STDCALL CEcoManager::Slot11(int32_t argument, int32_t position)
{
    return FindObjectInSector(this, argument, position);
}

uint32_t CC_STDCALL CEcoManager::Slot12(int32_t x, int32_t y) const
{
    return ObjectAtCell(0, x, y);
}

uint8_t CC_STDCALL CEcoManager::Slot13(uint32_t id, uint32_t *x, int32_t *y) const
{
    return TryGetObjectPosition(0, id, x, y);
}

uint32_t CC_STDCALL CEcoManager::Slot14(uint32_t id, uint32_t value) const
{
    return Slot14(0, id, value);
}

uint32_t CC_STDCALL CEcoManager::Slot15(uint32_t column, uint32_t selector)
{
    return Slot15(this, column, selector);
}

uint32_t CC_STDCALL CEcoManager::Slot16(uint32_t id, uint32_t value) const
{
    return Slot16(0, id, value);
}

uint32_t CC_STDCALL CEcoManager::Slot17(uint32_t id) const
{
    return Slot17(0, id);
}

uint32_t CC_STDCALL CEcoManager::Slot18(uint32_t id) const
{
    return Slot18(this, id);
}

uint32_t CC_STDCALL CEcoManager::Slot19(uint32_t id) const
{
    return Slot19(this, id);
}

uint32_t CC_STDCALL CEcoManager::Slot20(uint32_t id) const
{
    return Slot20(this, id);
}

uint32_t CC_STDCALL CEcoManager::Slot21(uint32_t id) const
{
    return Slot21(0, id);
}

uint32_t CC_STDCALL CEcoManager::Slot22(uint32_t column)
{
    return Slot22(this, column);
}

uint32_t CC_STDCALL CEcoManager::Slot23(uint32_t id) const
{
    return Slot23(0, id);
}

uint32_t CC_STDCALL CEcoManager::Slot24(uint32_t id) const
{
    return Slot24(0, id);
}

uint32_t CC_STDCALL CEcoManager::Slot25(uint32_t buildingType, uint32_t x, uint32_t y)
{
    return Slot25(this, buildingType, x, y);
}

uint32_t CC_STDCALL CEcoManager::Slot26(uint32_t buildingId)
{
    return Slot26(this, buildingId);
}

uint32_t CC_STDCALL CEcoManager::Slot27(uint32_t value, uint32_t x, uint32_t y) const
{
    return Slot27(this, value, x, y);
}

uint32_t CC_STDCALL CEcoManager::Slot28(uint32_t id)
{
    return Slot28(this, id);
}

bool CC_STDCALL CEcoManager::Slot29(uint32_t first, uint32_t x, uint32_t y)
{
    return Slot29(this, first, x, y);
}

bool CC_STDCALL CEcoManager::Slot30(uint32_t id, uint32_t *lowWord, uint32_t *highWord) const
{
    return Slot30(0, id, lowWord, highWord);
}

int32_t CC_STDCALL CEcoManager::Slot31(uint32_t offset) const
{
    return Lookup83(this, offset, &game::buildings::BuildingFootprint::workingAreaRadius);
}

int32_t CC_STDCALL CEcoManager::Slot32() const
{
    return Field8Of(this);
}

int32_t CC_STDCALL CEcoManager::Slot33() const
{
    return Field4Of(this);
}

int32_t CC_STDCALL CEcoManager::Slot34() const
{
    return Lookup48(this);
}

int32_t CC_STDCALL CEcoManager::Slot35(uint32_t offset) const
{
    return Lookup83(this, offset, &game::buildings::BuildingFootprint::influenceRadius);
}

uint32_t CC_STDCALL CEcoManager::Slot36(uint32_t argument) const
{
    return Slot36(this, argument);
}

uint32_t CC_STDCALL CEcoManager::Slot37(uint32_t argument) const
{
    return Slot37(this, argument);
}

uint32_t CC_STDCALL CEcoManager::Slot38(uint32_t argument) const
{
    return Slot38(this, argument);
}

uint32_t CC_STDCALL CEcoManager::Slot39(uint32_t kind)
{
    return Slot39(this, kind);
}

uint32_t CC_STDCALL CEcoManager::Slot40(uint32_t kind, void *vector)
{
    return Slot40(this, kind, vector);
}

uint32_t CC_STDCALL CEcoManager::Slot41(int32_t value, uint32_t x, uint32_t y) const
{
    return Slot41(this, value, x, y);
}

uint32_t CC_STDCALL CEcoManager::Slot42(int32_t value, uint32_t x, uint32_t y) const
{
    return Slot42(this, value, x, y);
}

uint8_t CC_STDCALL CEcoManager::Slot43(uint32_t kind, uint32_t cellX, uint32_t cellY, int32_t *outX, int32_t *outY)
{
    return Slot43(this, kind, cellX, cellY, outX, outY);
}

uint32_t CC_STDCALL CEcoManager::Slot44(uint32_t kind, uint32_t x, uint32_t y)
{
    return Slot44(this, kind, x, y);
}

uint32_t CC_STDCALL CEcoManager::Slot45(uint32_t value, void *vector)
{
    return Slot45(this, value, vector);
}

uint32_t CC_STDCALL CEcoManager::Slot46(uint32_t value, void *vector)
{
    return Slot46(this, value, vector);
}

uint32_t CC_STDCALL CEcoManager::Slot47(uint32_t value, void *vector)
{
    return Slot47(this, value, vector);
}

uint32_t CC_STDCALL CEcoManager::Slot48(uint32_t value, void *vector)
{
    return Slot48(this, value, vector);
}

bool CC_STDCALL CEcoManager::Slot49(uint32_t x, uint32_t y) const
{
    return Slot49(this, x, y);
}

bool CC_STDCALL CEcoManager::Slot50(uint32_t x, uint32_t y) const
{
    return Slot50(this, x, y);
}

bool CC_STDCALL CEcoManager::Slot51(int32_t value, uint32_t x, uint32_t y, int32_t radius) const
{
    return Slot51(this, value, x, y, radius);
}

bool CC_STDCALL CEcoManager::Slot52(int32_t value, uint32_t x, uint32_t y, uint32_t radius) const
{
    return Slot52(this, value, x, y, radius);
}

bool CC_STDCALL CEcoManager::Slot53(uint32_t x, uint32_t y) const
{
    return Slot53(this, x, y);
}

bool CC_STDCALL CEcoManager::Slot54(uint32_t x, uint32_t y) const
{
    return Slot54(this, x, y);
}

bool CC_STDCALL CEcoManager::Slot55(uint32_t x, uint32_t y) const
{
    return Slot55(this, x, y);
}

bool CC_STDCALL CEcoManager::Slot56(uint32_t x, uint32_t y) const
{
    return Slot56(this, x, y);
}

bool CC_STDCALL CEcoManager::Slot57(uint32_t x, uint32_t y) const
{
    return Slot57(this, x, y);
}

bool CC_STDCALL CEcoManager::Slot58(uint32_t x, uint32_t y) const
{
    return Slot58(this, x, y);
}

uint32_t CC_STDCALL CEcoManager::Slot59(int32_t value, uint32_t x, uint32_t y) const
{
    return Slot59(this, value, x, y);
}

bool CC_STDCALL CEcoManager::Slot60(int32_t value, uint32_t x, uint32_t y) const
{
    return Slot60(this, value, x, y);
}

uint32_t CC_STDCALL CEcoManager::Slot61(int32_t value, uint32_t x, uint32_t y) const
{
    return Slot61(this, value, x, y);
}

int32_t CC_STDCALL CEcoManager::Slot62(uint32_t player, CEcoTripleList *out)
{
    return Slot62(this, player, out);
}

uint32_t CC_STDCALL CEcoManager::Slot63(uint32_t value, void *vector)
{
    return Slot63(this, value, vector);
}

int32_t CC_STDCALL CEcoManager::Slot64(util::DwordVector *out)
{
    return Slot64(this, out);
}

uint32_t CC_STDCALL CEcoManager::Slot65(uint32_t x, uint32_t y) const
{
    return Slot65(this, x, y);
}

uint32_t CC_STDCALL CEcoManager::Slot66(uint32_t player, uint32_t targetLevel, const LevelQuery *query, CEcoRecord *out) const
{
    return Slot66(this, player, targetLevel, query, out);
}

int32_t CC_STDCALL CEcoManager::Slot67(uint32_t first, uint32_t second, uint32_t third)
{
    return Slot67(this, first, second, third);
}

int32_t CC_STDCALL CEcoManager::Slot68(uint32_t first, uint32_t second, uint32_t third)
{
    return Slot68(this, first, second, third);
}

uint32_t CC_STDCALL CEcoManager::Slot69(uint32_t buildingId)
{
    return Slot69(this, buildingId);
}

uint32_t CC_STDCALL CEcoManager::Slot70(uint32_t messageId, uint32_t wParam, uint32_t lParam, uint32_t arg5, uint32_t arg6)
{
    return Slot70(this, messageId, wParam, lParam, arg5, arg6);
}

uint32_t CC_STDCALL CEcoManager::Slot71()
{
    return Slot71(this);
}

uint32_t CC_STDCALL CEcoManager::Slot72()
{
    return Slot72(this);
}

int32_t CC_STDCALL CEcoManager::Slot73() const
{
    return Field20OfGlobalObject();
}

int32_t CC_THISCALL CEcoManager::Slot74(uint32_t index) const
{
    return WordTableMinusOne(index);
}

void CC_THISCALL CEcoManager::Slot75(uint32_t index, int32_t *first, int32_t *second) const
{
    ByteTablePair(index, first, second);
}

uint8_t CC_THISCALL CEcoManager::Slot76(uint32_t id)
{
    return Slot76(this, id);
}

uint32_t CC_THISCALL CEcoManager::Slot77() const
{
    return Word20OfIndexedEntry();
}

uint32_t CC_THISCALL CEcoManager::Slot78(int32_t value)
{
    return SetWord20OfIndexedEntry(value);
}

uint32_t CC_THISCALL CEcoManager::Slot79() const
{
    return Byte1EOfIndexedEntry();
}

uint32_t CC_THISCALL CEcoManager::Slot80(int32_t value)
{
    return SetByte1EOfIndexedEntry(value);
}

uint32_t CC_THISCALL CEcoManager::Slot81(uint32_t id, uint32_t key) const
{
    return RoleSumForKey(id, key);
}

void *CC_STDCALL CEcoManager::Slot82() const
{
    return Slot82(0);
}

int32_t CC_STDCALL CEcoManager::Slot83() const
{
    return Field3FE58Of(this);
}

int32_t CC_STDCALL CEcoManager::Slot84() const
{
    return Field3FE5COf(this);
}

} /* namespace game::ecosector */
