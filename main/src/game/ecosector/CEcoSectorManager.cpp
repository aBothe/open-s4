/**
 * @file CEcoSectorManager.cpp
 * @brief CEcoSectorManager, CMapObject
 * @details
 *   CEcoSectorManager (CEcoSectorManager.hpp, the registry at 0x779890): every 32nd tick it brings, per player, the vector of settler ids to the wanted size (Update 0x49FEE0, Step 0x4A1190, Value 0x4A1620). Also rebuilt: the slots (SetSlot 0x4A0080, ClearSlot 0x4A00C0, RemoveSector 0x4A0D10 and its forward 0x4A0C70, Reset 0x49FE50), the ids (Count 0x49FF70, CountTakenIn 0x49FFA0, RemoveId 0x4A16C0), the bases (0x49FF10, 0x4A1600), the slot searches (0x4A1F60, 0x4A1FA0, 0x4A1F30, 0x4A09D0, 0x4A09C0) and the absorb of a loser sector (AbsorbSector 0x4A0F30). Also rebuilt: the constructor body (Construct 0x49FD50; its initializer 0x49FD20 is original), the destructor body (DestructBody 0x49FDF0). Original: AddSector 0x4A0C80. Load (0x4A0530) is in CEcoSectorManager_Load.cpp. InheritSplitSector (0x4A0D70) and FindNearestPile (0x4A1BA0) are rebuilt too
 */

/* CEcoSectorManager.cpp - CEcoSectorManager (CEcoSectorManager.hpp): every 32nd tick it brings, per player, the vector of
   settler ids it holds to the size the player's value asks for */
#include "game/map/TileRecord.hpp"
#include "s4.h"
#include "msvc6_ehvec.h"
#include "util/SUShortVector.hpp"
#include "game/unnamed/EmptyVectorRecords.hpp"
#include "UnwindGuard.hpp"
#include "engine/IEventEngine.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/KeySlot.hpp"
#include "game/ecosector/CEcoSectorIterator.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/CPlayerGameData.hpp"
#include "game/ecosector/CEcoSector_Dtor.hpp"
#include "game/ecosector/CEcoSector_Ctor.hpp"
#include "game/objects/CMapObject.hpp"
#include "game/objects/CPile.hpp"
#include "game/ai/darktribe/CAIShaman.hpp"
#include "game/map/HexDistance.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/CPlayerManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/roles/buildings/CBuildingSiteRole.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/map/CellObjectList.hpp"
#include "game/info/CTransportpriorityInfo.hpp"

game::ecosector::CEcoSectorManager game::ecosector::CEcoSectorManager::s_instance;
using engine::CEvn_Event;
using game::ecosector::CEcoSector;
using game::ecosector::CEcoSectorIterator;
using game::ecosector::CEcoSectorManager;
using util::SUShortVector;

/* original helpers called through their addresses (boundary of the rebuilt manager code) */

static_assert(offsetof(CEcoSectorManager, tickCounter) == 0x10014, "manager layout");
static_assert(offsetof(CEcoSectorManager, ids) == 0x1003C, "manager layout");

/* the start of a CEcoSector as the manager uses it: the serial at +0xC (written by SetSlot) */
struct SectorSerialView {
    char     pad0[0xC];
    unsigned serial;
};
static_assert(offsetof(SectorSerialView, serial) == 0xC, "sector serial at +0xC");

/* 0x5097E0 (cdecl, one argument: the sector id): the owner byte (+0x12) of the sector with that id; 0 when the id is 0x4000 or
   more or the entry is empty. */
uint8_t CEcoSectorManager::SectorOwner(uint32_t id)
{
    if (id >= 0x4000u)
        return 0;
    const CEcoSector *sector = game::ecosector::CEcoSectorManager::Instance().slots[id];
    if (sector == nullptr)
        return 0;
    return sector->owner;
}

/* 0x5097C0 (cdecl, one argument: the sector id): the serial (+0xC) of the sector with that id; 0 when the id is 0x4000 or more or
   the entry is empty. */
uint32_t CEcoSectorManager::SectorSerial(uint32_t id)
{
    if (id >= 0x4000u)
        return 0;
    const CEcoSector *sector = game::ecosector::CEcoSectorManager::Instance().slots[id];
    if (sector == nullptr)
        return 0;
    return reinterpret_cast<const SectorSerialView *>(sector)->serial;
}

/* 0x509790 (cdecl, two arguments: the sector id, the serial): true when the sector with that id exists and its serial (+0xC) is
   the serial given. A sector id of 0x4000 or more, or an empty entry, gives false. */
bool CEcoSectorManager::SerialMatches(uint32_t id, uint32_t serial)
{
    if (id >= 0x4000u)
        return false;
    const CEcoSector *sector = game::ecosector::CEcoSectorManager::Instance().slots[id];
    if (sector == nullptr)
        return false;
    return reinterpret_cast<const SectorSerialView *>(sector)->serial == serial;
}

/* 0x509810 (cdecl, one argument: the sector id, ret 0): the sector's Word24(1) (the word of index 1 in its table at +0x24); 0 when the
   id is 0x4000 or more or the entry is empty. */
uint32_t CEcoSectorManager::SectorWord24One(uint32_t id)
{
    if (id >= 0x4000u)
        return 0;
    CEcoSector *sector = game::ecosector::CEcoSectorManager::Instance().slots[id];
    if (sector == nullptr)
        return 0;
    return sector->Word24(1);
}

uint32_t CC_CDECL S4R_CEcoSectorManager_SectorWord24One(uint32_t id)
{
    return CEcoSectorManager::SectorWord24One(id);
}

/* 0x4B7B40 (cdecl, the table index and the owner; plain ret): the sector at the index when the index is positive (a signed compare,
   so 0 and negative indices give null), the entry is not empty and its owner byte (+0x12) equals the owner (a full dword compare
   against the byte) */
CEcoSector *CEcoSectorManager::SectorOfIndexOwnedBy(int index, uint32_t owner)
{
    if (index <= 0)
        return nullptr;
    CEcoSector *const sector = SectorSlot(index);
    if (sector == nullptr || static_cast<uint32_t>(sector->owner) != owner)
        return nullptr;
    return sector;
}

/* 0x4B7B70 (cdecl, one object; plain ret): null for a null object; else the high word of the object's cell record
   (CBuilding::CellRecordHighWord: the cell's tile word, then the record at 0x9040FC, which is the same read as the original's
   inline code) indexes the sector table at 0x7798A4 (the manager's slots); a zero index gives null. The original reads the point
   at +0x4C of any object, so the cast to CBuilding is the same read. */
CEcoSector *CEcoSectorManager::SectorOfObjectCell(const game::simulation::ObjectBase *obj)
{
    if (obj == nullptr)
        return nullptr;
    const uint32_t index = static_cast<const game::simulation::CBuilding *>(obj)->CellRecordHighWord();
    if (index == 0)
        return nullptr;
    return SectorSlot(index);
}

/* 0x4A1B00 (cdecl, the good, the change and the sector index; plain ret): the sector of the table entry gets ChangeTransportPriority
   (0x49CCE0, rebuilt), and then the event 0x25C goes to the event engine with the transport priority record as lParam. The original
   has no null check on the sector (kept). The SEH frame of the original (0x5B61B9) only holds the state word and is not reproduced. */
void CEcoSectorManager::ChangeTransportPriorityAndNotify(uint32_t good, int32_t change, uint32_t index)
{
    CEcoSector *const sector = SectorSlot(index);
    if (sector == nullptr)
        return; /* no sector: no change and no event */
    sector->ChangeTransportPriority(static_cast<game::GoodKind>(good), change);
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    CEvn_Event ev(engine::EvnEventType::kInfoPanelRefresh, 0,static_cast<unsigned>(reinterpret_cast<uintptr_t>(&game::info::CTransportpriorityInfo::Instance())));
    if (events != nullptr)
        events->SendAMessage(ev);
}

uint32_t CC_CDECL S4R_CEcoSectorManager_SectorOwner(uint32_t id)
{
    return CEcoSectorManager::SectorOwner(id);
}

game::ecosector::CEcoSector *CC_CDECL S4R_CEcoSectorManager_SectorOfIndexOwnedBy(int index, uint32_t owner)
{
    game::ecosector::CEcoSector *const result = CEcoSectorManager::SectorOfIndexOwnedBy(index, owner);
    S4R_NO_TAIL_JUMP();
    return result;
}

game::ecosector::CEcoSector *CC_CDECL S4R_CEcoSectorManager_SectorOfObjectCell(const game::simulation::ObjectBase *obj)
{
    game::ecosector::CEcoSector *const result = CEcoSectorManager::SectorOfObjectCell(obj);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the hook entry of 0x4A1B00 (cdecl, plain ret) */
void CC_CDECL S4R_CEcoSectorManager_ChangeTransportPriorityAndNotify(uint32_t good, int32_t change, uint32_t index)
{
    CEcoSectorManager::ChangeTransportPriorityAndNotify(good, change, index);
    S4R_NO_TAIL_JUMP();
}

uint32_t CC_CDECL S4R_CEcoSectorManager_SectorSerial(uint32_t id)
{
    return CEcoSectorManager::SectorSerial(id);
}

uint8_t CC_CDECL S4R_CEcoSectorManager_SerialMatches(uint32_t id, uint32_t serial)
{
    return CEcoSectorManager::SerialMatches(id, serial) ? 1 : 0;
}

/* the event as the original builds it: no target handle (extra 0) */
static void SendEvent(char *obj, unsigned lParam)
{
    CEvn_Event ev(0x1B, 0, lParam);
    ev.extra   = 0;
    ev.handled = 0;
    reinterpret_cast<game::simulation::ObjectBase *>(obj)->CallPostEvent(&ev); /* slot 20, as the original's virtual call */
}

/* ------------------------------------------------------------------------ */
/* CEcoSectorManager                                                         */
/* ------------------------------------------------------------------------ */

/* 0x4A1620 (ret 4): the manager's own value of a player (base[player]) plus the building counts
   (0x4261D0 of 0x6E4F80, types 0x2A, 0x29, 0x28) times three factors of the player's record
   (0x7D19B4 + 0x30 * player selects a 0x112F0-byte record) */
int CEcoSectorManager::Value(int p)
{
    if (p < 1 || p > 8)
        return 0;
    unsigned rec = static_cast<unsigned>(::game::CPlayerManager::Info(p).race) * 70384u;
    void *counts = &::game::buildings::CBuildingLists::Instance();
    int a = S4R_CBuildingLists_CountOf(reinterpret_cast<game::buildings::CBuildingLists *>(counts), p, 0x2A, 1) * RaceFactorKind2A(rec);
    int b = S4R_CBuildingLists_CountOf(reinterpret_cast<game::buildings::CBuildingLists *>(counts), p, 0x29, 1) * RaceFactorKind29(rec);
    int c = S4R_CBuildingLists_CountOf(reinterpret_cast<game::buildings::CBuildingLists *>(counts), p, 0x28, 1) * RaceFactorKind28(rec);
    return base[p] + a + b + c;
}

/* 0x4A1190: per player, the wanted size is the target (0x72CEE8 + 0x10C * (p - 1)) minus the vector's
   size minus Value(p). Too many: the last ids get event 0x1B (wParam 0, lParam 0) and go back to their
   sector. Too few: the sectors of the player hand out a settler each, which gets event 0x1B with
   lParam 1 and is appended. */
void CEcoSectorManager::Step()
{
    for (int p = 1; p <= game::CPlayerManager::NumPlayers(); p++) {
        SUShortVector      *vec    = &ids[p];
        CEcoSectorIterator *iter   = &Iterators()[p - 1];
        int                 target = WantedSize(p);
        int                 diff   = target - (int)vec->Size() - Value(p);

        if (diff < 0) {
            int n    = -diff;
            int size = (int)vec->Size();
            int k    = size < n ? size : n;
            if (k > 0) {
                int i = 0;
                do {
                    if (n == 0)
                        break;
                    unsigned id  = vec->last[-1];
                    char    *obj = (char *)game::simulation::CMapObject::Valid(id);
                    if (obj) {
                        SendEvent(obj, 0);
                        unsigned cell   = ((game::simulation::ObjectBase *)obj)->CellIndex();
                        CEcoSector *sec = game::ecosector::CEcoSectorManager::Instance().slots[::game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[cell]).EcoSector()];
                        if (sec)
                            sec->Push(1, id);
                        vec->last--; /* the original also runs trivial copy / destroy helpers on ushorts */
                        n--;
                    }
                    /* an invalid id stays and is looked at again in the next round */
                } while (++i < k);
            }
        } else {
            while (diff > 0) {
                bool taken = false;
                iter->Reset();
                int it = iter->Next();
                if (!it)
                    break;
                for (;;) {
                    if (diff == 0)
                        break;
                    CEcoSector *sec = game::ecosector::CEcoSectorManager::Instance().slots[it];
                    if (sec && sec->owner == (unsigned)p) {
                        int id = sec->FirstId(1);
                        if (id) {
                            /* bug of the original kept: an object that is not valid (type != 1) gives a
                               null pointer which is used right away */
                            char *obj = (char *)game::simulation::CMapObject::Valid(id);
                            SendEvent(obj, 1);
                            uint16_t oid = reinterpret_cast<game::simulation::ObjectBase *>(obj)->id;
                            sec->Remove(oid);
                            vec->PushBack(oid);
                            taken = true;
                            diff--;
                        }
                    }
                    it = iter->Next();
                    if (!it)
                        break;
                }
                if (!taken)
                    break;
            }
        }
    }
}

/* 0x49FEE0 */
void CEcoSectorManager::Update()
{
    if (++tickCounter >= 0x20) {
        Step();
        tickCounter = 0;
    }
}

void CC_THISCALL S4R_CEcoSectorManager_Update(CEcoSectorManager *self) { self->Update(); }
void CC_THISCALL S4R_CEcoSectorManager_Step(CEcoSectorManager *self) { self->Step(); }
int CC_THISCALL S4R_CEcoSectorManager_Value(CEcoSectorManager *self, int player) { return self->Value(player); }

/* 0x4B9660 (stdcall, one stack argument; ret 4): the original loads the registry (0x779890) into ecx itself and returns the value */
int CEcoSectorManager::ValueOfInstance(int player)
{
    return Instance().Value(player);
}

int CC_STDCALL S4R_CEcoSectorManager_ValueOfInstance(int player)
{
    const int result = CEcoSectorManager::ValueOfInstance(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* ------------------------------------------------------------------------ */
/* the registry part: slots (sectors by index), base values, ids             */
/* ------------------------------------------------------------------------ */

/* 0x49FF70 (ret 4): the number of ids of the owner (its vector's size; 0 when the vector is empty) */
int CEcoSectorManager::Count(int owner)
{
    return (int)ids[owner].Size();
}

/* 0x4A1600 (ret 4): base[player] for players 1..8, else 0 */
int CEcoSectorManager::Base(int p)
{
    if (p < 1 || p > 8)
        return 0;
    return base[p];
}

/* 0x49FF10 (ret 0): for each player p = 1..numPlayers, base[p] = 10 * (q + s + 1) with x = target(p) + 9 (the target
   is the dword at 0x72CEE8 + 0x10C * (p - 1)), q = (high dword of x * 0x66666667) >> 2 (arithmetic), s = the sign bit
   of q. For x >= 0 this is 10 * (x / 10 + 1). The multiply-by-reciprocal is written out as the original does it. */
void CEcoSectorManager::UpdateBases()
{
    for (int p = 1; p <= game::CPlayerManager::NumPlayers(); p++) {
        int      x = WantedSize(p) + 9;
        int64_t  m = (int64_t)x * 0x66666667;
        int      q = (int)(m >> 32) >> 2;
        unsigned s = (unsigned)q >> 31;
        base[p]    = (int)(10u * ((unsigned)q + s + 1u));
    }
}

/* 0x4A1F60 (ret 4): the first slot 1..count whose sector has this owner (byte +0x12), else 0 */
int CEcoSectorManager::FindSlotOfOwner(int owner)
{
    for (int i = 1; i <= count; i++) {
        CEcoSector *sec = slots[i];
        if (sec && (unsigned)sec->owner == (unsigned)owner)
            return i;
    }
    return 0;
}

/* 0x4A1FA0 (ret 8): as FindSlotOfOwner, but the search starts after slot `after` */
int CEcoSectorManager::FindSlotOfOwnerAfter(int owner, int after)
{
    for (int i = after + 1; i <= count; i++) {
        CEcoSector *sec = slots[i];
        if (sec && (unsigned)sec->owner == (unsigned)owner)
            return i;
    }
    return 0;
}

/* 0x4A0080 (ret 0xC): stores the sector at slots[index]. flag (low byte) gives the sector its serial (+0xC) from
   serial, which then counts up. count is raised to index; maxIndex to index when index is above it. */
void CEcoSectorManager::SetSlot(int index, CEcoSector *sec, int flag)
{
    if ((unsigned char)flag) {
        ((SectorSerialView *)sec)->serial = serial;
        serial++;
    }
    if (index > count) {
        int oldMax = maxIndex;
        count = index;
        if (index > oldMax)
            maxIndex = index;
    }
    slots[index] = sec;
}

/* 0x4A00C0 (ret 4): destroys the sector in slots[index] (0x497EA0, then operator delete) and clears the slot.
   minCleared takes the index when it is lower; count drops past the empty slots at its top. */
void CEcoSectorManager::ClearSlot(int index)
{
    CEcoSector *sec = slots[index];
    if (sec) {
        S4R_CEcoSector_Destruct(sec);
        game_delete(sec);
    }
    slots[index] = nullptr;
    if (index < minCleared)
        minCleared = index;
    int n = count;
    while (n > 0 && slots[n] == nullptr)
        n--;
    count = n;
}

/* 0x4A09D0 (ret 8): sectorMergeInProgress = 1 (the name rests on AbsorbSector clearing it and ReassignSector reading it during
   the tile move of a merge); the two arguments are not used */
void CEcoSectorManager::SetFlag0(int, int)
{
    sectorMergeInProgress = 1;
}

/* 0x4A1F30 (ret 0): calls 0x49DAE0 (ecx = the sector) on every slot 1..count that is not NULL */
void CEcoSectorManager::CallEachSlot()
{
    for (int i = 1; i <= count; i++)
        if (slots[i])
            slots[i]->StepEachSlot();
}

/* 0x4A0D10 (ret 4): removes the sector of an index 1..0x3FFF. Its owner and serial are read first, then the slot is
   cleared (ClearSlot), the index is removed from the owner's list (0x4B8B10 on 0x7D1B60 + 0x90 * owner) and the event
   object gets event 0xE with (owner, index, serial). */
void CEcoSectorManager::RemoveSector(int index)
{
    if (index <= 0 || index >= 0x4000)
        return;
    CEcoSector *sec = slots[index];
    if (!sec)
        return;
    unsigned owner  = sec->owner;
    unsigned serial = ((SectorSerialView *)sec)->serial;
    ClearSlot(index);
    game::CPlayerManager::GameData(owner).RemoveSlot(static_cast<uint16_t>(index));
    game::ai::CAIMain::Current()->Event(0xE, owner, index, (int)serial); /* the AI manager's slot 11 (0x50B0F0) */
}

/* 0x49FE50 (ret 0): destroys the sectors of slots 1..0x3FFF (0x497EA0, then operator delete), zeroes the manager
   up to ids (0x1003C bytes, so sectorMergeInProgress is 0; minCleared, count, maxIndex and serial are then set to 1, 0, 0, 0x10000000) and
   empties every ids vector (end = begin). */
void CEcoSectorManager::Reset()
{
    for (int i = 1; i <= 0x3FFF; i++) {
        CEcoSector *sec = slots[i];
        if (sec) {
            S4R_CEcoSector_Destruct(sec);
            game_delete(sec);
            slots[i] = nullptr;
        }
    }
    ClearRegistry();
}

/* the clearing of Reset and Construct: 0x400F dwords from this (up to ids, 0x1003C bytes), then minCleared, count, maxIndex and
   serial are 1, 0, 0, 0x10000000, and every ids vector gets end = begin (the copy loop of the original: it copies nothing) */
void CEcoSectorManager::ClearRegistry()
{
    unsigned *dw = (unsigned *)this;
    for (int i = 0; i < 0x400F; i++)     /* rep stosd, 0x400F dwords */
        dw[i] = 0;
    minCleared = 1;
    count      = 0;
    maxIndex   = 0;
    serial     = 0x10000000;
    for (int k = 0; k < 9; k++)          /* the copy loop in the original copies nothing: end = begin */
        ids[k].last = ids[k].first;
}

/* the element constructor of the ids: 0x49FDD0 (S4R_EmptyVector_Construct49FDD0) as a void constructor; its eax result is not used */
static void CC_THISCALL ConstructEmptyIdVector(void *element)
{
    S4R_EmptyVector_Construct49FDD0(element);
}

/* 0x49FD50 (thiscall, no arguments; plain ret; the original leaves this in eax, which its caller, the static initializer 0x49FD10,
   does not read): the constructor body of the registry at 0x779890. The initializer 0x49FD20 passes that address in ecx, and the
   destructor 0x49FDF0 is registered for the same object. The nine ids vectors are constructed first (0x5B03B6 with the empty vector
   constructor 0x49FDD0 and the vector destructor 0x41E3C0), then the object is cleared as Reset does. */
void CEcoSectorManager::Construct()
{
    msvc6::EhVectorConstructorIterator(ids, sizeof(SUShortVector), 9, ConstructEmptyIdVector,
                                       reinterpret_cast<void (CC_THISCALL *)(void *)>(&S4R_SUShortVector_Free));
    ClearRegistry();
}

/* 0x49FDF0 (thiscall, no arguments; plain ret): the destructor body. The original's frame has one unwind action (state 0 -> -1,
   at 0x5B6050): push 0x41E3C0, push 9, push 0x10, the base ids, call 0x5B0286. The normal path is the same destruction after
   Reset (state -1 at the call). Reset throws only through its CEcoSector destructors, so the guard runs the ids destruction
   when the throw passes, and it is dismissed before the normal call so that the ids are destroyed once. */
void CEcoSectorManager::DestructBody()
{
    msvc6::UnwindGuard destroyIds([this] { DestroyIds(); });
    Reset();
    destroyIds.Dismiss();
    DestroyIds();
}

/* the ids destruction: 0x5B0286 (stdcall: base, element size 0x10, count 9, destructor 0x41E3C0) destroys each vector,
   last element first; 0x41E3C0 (thiscall, no arguments) frees the vector's block through operator delete (0x5AFEF6) and zeroes it */
void CEcoSectorManager::DestroyIds()
{
    msvc6::EhVectorDestructorIterator(ids, sizeof(SUShortVector), 9, reinterpret_cast<void (CC_THISCALL *)(void *)>(&S4R_SUShortVector_Free));
}

/* 0x49FFA0 (ret 4): the settlers of the sector's owner (ids[owner]) that stand in the sector `sector`: each id's
   object (NULL unless its type byte at +0xA is 1), its cell (0x472930) and the sector of that cell (the ecoSector of
   the TileRecord of slotIndexTable[cell]). An invalid id gives NULL, and the cell call dereferences it
   (kept as in the original, see BUGS.md). */
int CEcoSectorManager::CountTakenIn(int sector)
{
    CEcoSector *sec = slots[sector];
    if (!sec)
        return 0;
    unsigned owner = sec->owner;
    int      total = Count((int)owner);
    int      n     = 0;
    if (total > 0) {
        uint16_t *first = ids[owner].first;
        for (int i = 0; i < total; i++) {
            unsigned id  = first[i];
            game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
            if (obj && obj->kind != game::simulation::ObjectKind::Settler)
                obj = nullptr;
            unsigned cell = S4R_ObjectBase_CellIndex(reinterpret_cast<game::simulation::ObjectBase *>(obj));
            if ((int)::game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[cell]).EcoSector() == sector)
                n++;
        }
    }
    return n;
}

/* 0x4A16C0 (ret 8): removes the first id equal to `id` from ids[owner]: the last id takes its place and the
   vector gets one id less (the original's shift loop after it copies nothing). Only the first match is removed. */
void CEcoSectorManager::RemoveId(int owner, unsigned id)
{
    SUShortVector &v = ids[owner];
    if (!v.first)
        return;
    unsigned size = v.Size();
    for (unsigned i = 0; i < size; i++) {
        if ((unsigned)v.first[i] == id) {
            v.first[i] = v.first[size - 1];
            v.last -= 1;
            return;
        }
    }
}

/* 0x4A0F30 (thiscall, two stack arguments: the survivor and the loser sector ids; ret 8). No EH frame. Order of the original, kept:
   1. sectorMergeInProgress = 0; the sectors of both ids are read from the table at 0x7798A4.
   2. The AI manager (g_pAI, 0x65F01C) gets event 0xF through its vtable slot 11 (CAIMain::Event, ret 0x10) with the survivor's owner
      byte (+0x12) as the position argument, then the survivor and the loser ids.
   3. Fields of the survivor take the loser's, in this order: byte +0x14, byte +0x15, word +0x18 (16 bits, wrapping), word +0x1A,
      byte +0x16, byte +0x1C, byte +0x1D.
   4. Loop over the ten signed bytes of +0x358 (slot i; the key is the table at 0x627FF8 at index i, or 0xF for i = 9): when the
      loser's byte is above the survivor's, the survivor's AddToBytes358 gets the key and the difference.
   5. Loop over the survivor's roundRobinKeysType16 (keys) while the index is below its size: when the loser's roundRobinAmountsType16 byte is above the survivor's
      roundRobinAmountsType16 byte, AddAmountByKey398 gets the roundRobinKeysType16 key and the difference.
   6. Loop over the survivor's roundRobinKeysType15 (keys) the same way, with the roundRobinAmountsType15 bytes; here the loser's byte only has to be at least the
      survivor's, so an equal pair still calls AddAmountByKey374 with an amount of 0 (the original has no test for it).
   7. For each of the 67 slots, the loser's FirstId(slot) list is walked through each object's next id (+0x2A): the object's bit
      0x40 of +0x14 is cleared and the object goes to the front of the survivor's list (Push(object +0xC, object +8)).
   8. For each of the 43 entries of the loser's words130 (the first id per index), the same walk; each object goes to the survivor
      through CellListInsertHead (the survivor as the table, index +0xC, id +8).
   9. The 67 words at +0x24 of the loser are added to the survivor's words (16 bits, wrapping).
   The original returns with eax set by the last step; no caller reads it (MergeEcoSectors overwrites eax), so the port is void. */
void CEcoSectorManager::AbsorbSector(int survivor, int loser)
{
    sectorMergeInProgress = 0;
    CEcoSector *const s = SectorSlot(survivor);
    CEcoSector *const l = SectorSlot(loser);
    game::ai::CAIMain::Current()->Event(0xF, static_cast<int>(s->owner), survivor, loser);

    s->flagClaimCount = static_cast<uint8_t>(s->flagClaimCount + l->flagClaimCount);
    s->diggerClaimCount = static_cast<int8_t>(s->diggerClaimCount + l->diggerClaimCount);
    s->diggerClaimAmount = static_cast<int16_t>(s->diggerClaimAmount + l->diggerClaimAmount);
    s->builderClaimAmount = static_cast<int16_t>(s->builderClaimAmount + l->builderClaimAmount);
    s->builderClaimCount = static_cast<int8_t>(s->builderClaimCount + l->builderClaimCount);
    s->boardClaimCount = static_cast<uint8_t>(s->boardClaimCount + l->boardClaimCount);
    s->stoneClaimCount = static_cast<uint8_t>(s->stoneClaimCount + l->stoneClaimCount);

    /* loop 1: the signed bytes of +0x358 (ten of them) */
    for (int i = 0; i < 10; i++) {
        const int32_t sv = s->bytes358[i];
        const int32_t lv = l->bytes358[i];
        if (lv > sv) {
            const uint32_t slot = (i == 9) ? 0xFu : static_cast<uint32_t>(i);
            const uint32_t key = game::ecosector::KeySlot::Table()[slot].key;
            s->AddToBytes358(key, lv - sv);
        }
    }

    /* loop 2: the survivor's keys (roundRobinKeysType16) bound the loop; the values are the roundRobinAmountsType16 bytes of both sectors (unsigned) */
    for (uint32_t i = 0;; i++) {
        if (s->roundRobinKeysType16.begin == 0 || i >= s->roundRobinKeysType16.end - s->roundRobinKeysType16.begin)
            break;
        const uint8_t sv = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(s->roundRobinAmountsType16.begin))[i];
        const uint8_t lv = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(l->roundRobinAmountsType16.begin))[i];
        if (lv > sv) {
            const uint32_t key = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(s->roundRobinKeysType16.begin))[i];
            s->AddAmountByKey398(key, static_cast<int32_t>(lv) - static_cast<int32_t>(sv));
        }
    }

    /* loop 3: the survivor's keys (roundRobinKeysType15) bound the loop; the values are the roundRobinAmountsType15 bytes; equal values are passed on too */
    for (uint32_t i = 0;; i++) {
        if (s->roundRobinKeysType15.begin == 0 || i >= s->roundRobinKeysType15.end - s->roundRobinKeysType15.begin)
            break;
        const uint8_t sv = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(s->roundRobinAmountsType15.begin))[i];
        const uint8_t lv = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(l->roundRobinAmountsType15.begin))[i];
        if (lv >= sv) {
            const uint32_t key = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(s->roundRobinKeysType15.begin))[i];
            s->AddAmountByKey374(key, static_cast<int32_t>(lv) - static_cast<int32_t>(sv));
        }
    }

    /* loop 4: the loser's first id of each of the 67 slots, each list walked through the objects' next ids */
    for (int slot = 0; slot < 0x43; slot++) {
        uint32_t id = static_cast<uint32_t>(l->FirstId(slot));
        while (id != 0) {
            game::simulation::MovingEntity *const obj =
                static_cast<game::simulation::MovingEntity *>(game::simulation::CObjectList::Instance()[id]);
            obj->RemoveFlag(game::simulation::ObjectFlags::InCellList);
            const uint32_t next = obj->nextListId;
            s->Push(static_cast<int>(obj->type), static_cast<unsigned>(obj->id));
            id = next;
        }
    }

    /* loop 5: the loser's words130 (first id per index, 43 of them; the same read as AINode::KindLink, 0x49A9A0) */
    for (int index = 0; index < 0x2B; index++) {
        uint32_t id = l->words130[index];
        while (id != 0) {
            game::simulation::MovingEntity *const obj =
                static_cast<game::simulation::MovingEntity *>(game::simulation::CObjectList::Instance()[id]);
            obj->RemoveFlag(game::simulation::ObjectFlags::InCellList);
            const uint32_t next = obj->nextListId;
            game::map::CellListInsertHead(s, obj->type, obj->id);
            id = next;
        }
    }

    /* the 67 words at +0x24: the survivor's words take the loser's (16 bits, wrapping) */
    for (int k = 0; k < 0x43; k++)
        s->words24[k] = static_cast<uint16_t>(s->words24[k] + l->words24[k]);
}

void CC_THISCALL S4R_CEcoSectorManager_AbsorbSector(CEcoSectorManager *self, int survivor, int loser)
{
    self->AbsorbSector(survivor, loser);
    S4R_NO_TAIL_JUMP();
}

/* the object table at 0x738A4C (ObjectBase pointers by index, as the original reads it) */
static game::simulation::ObjectBase *ObjectTableAt(uint32_t index)
{
    return game::simulation::CObjectList::Instance()[index];
}

/* the sub-object at +0x64 of an object: its vtable is called by ReassignSector (the field has no name yet) */
static void *ObjectSubAt64(const game::simulation::ObjectBase *obj)
{
    return *reinterpret_cast<void *const *>(reinterpret_cast<const uint8_t *>(obj) + 0x64);
}

/* 0x4A09E0 (thiscall, three stack arguments: cell, from, to; ret 0xC). Moves a map cell from eco sector `from` to eco sector `to`
 * (0 = none). The owner byte of sector[from] is read first (the original keeps it in the stack slot of `from`), then slot 11 of the AI
 * manager gets (0xC, cell, from, to). The pile of the cell (table 0x6829A4) and its kind-one object (table 0x681E08) follow the cell.
 * The cell count of a sector goes up and down by IncrementCellCount and DecrementCellCount (0x49A700, 0x49A710, too short to hook); the sector's LeaveSlot and the pile's LeaveSector, EnterSector and
 * MoveBetweenSectors are members now. No EH frame. */
void CEcoSectorManager::ReassignSector(int cell, int from, int to)
{
    CEcoSector *const *const sectors = &SectorSlot(0);
    const uint32_t owner = (from != 0) ? static_cast<uint32_t>(sectors[from]->owner) : 0u; /* read before the event */
    game::ai::CAIMain::Current()->Event(0xC, cell, from, to);

    if (to == 0) {
        /* the cell leaves the sector: the pile of the cell, then its kind-one object */
        sectors[from]->DecrementCellCount();
        const uint16_t pileWord = game::map::Landscape::Get().ObjectStore()[cell];
        if (pileWord != 0) {
            const uint32_t idx = S4R_CPile_IdIfPile(pileWord);
            if (idx != 0)
                static_cast<game::simulation::CPile *>(ObjectTableAt(idx))->LeaveSector(static_cast<int>(from));
        }
        const uint16_t objectWord = game::map::Landscape::Get().CellWords()[cell];
        if (objectWord == 0)
            return;
        const uint32_t id = S4R_CObjectList_KindOneIdOrZero(objectWord);
        if (id == 0)
            return;
        game::simulation::ObjectBase *const obj = ObjectTableAt(id);
        if (obj->FlagClass() != game::simulation::ObjectClass::Civilian)
            return;
        CEcoSector *const sector = sectors[from];
        if (obj->HasFlag(game::simulation::ObjectFlags::InCellList))
            sector->Remove(id);
        void *const sub = ObjectSubAt64(obj);
        if (((uint32_t (CC_THISCALL *)(void *))VFUNC(sub, 18))(sub) != 0x12u)
            sector->AddToWord24(static_cast<int>(obj->type), -1);
        void *const sub2 = ObjectSubAt64(obj);
        if (((uint32_t (CC_THISCALL *)(void *))VFUNC(sub2, 28))(sub2) != 0)
            sector->LeaveSlot(id);
        obj->AddFlag(game::simulation::ObjectFlags::RoleFirst);
        return;
    }

    if (from == 0) {
        /* the cell joins the sector: only its pile moves */
        sectors[to]->IncrementCellCount();
        const uint16_t pileWord = game::map::Landscape::Get().ObjectStore()[cell];
        if (pileWord != 0) {
            const uint32_t idx = S4R_CPile_IdIfPile(pileWord);
            if (idx != 0)
                static_cast<game::simulation::CPile *>(ObjectTableAt(idx))->EnterSector(to);
        }
        return;
    }

    sectors[to]->IncrementCellCount();
    sectors[from]->DecrementCellCount();
    if (sectors[from]->owner != sectors[to]->owner)
        return;
    {
        const uint16_t pileWord = game::map::Landscape::Get().ObjectStore()[cell];
        if (pileWord != 0) {
            const uint32_t idx = S4R_CPile_IdIfPile(pileWord);
            if (idx != 0)
                static_cast<game::simulation::CPile *>(ObjectTableAt(idx))->MoveBetweenSectors(from, to);
        }
    }

    if (sectorMergeInProgress != 0)
        return;
    const uint16_t objectWord = game::map::Landscape::Get().CellWords()[cell];
    if (objectWord == 0)
        return;
    const uint32_t id = S4R_CObjectList_KindOneIdOrZero(objectWord);
    if (id == 0)
        return;
    game::simulation::ObjectBase *const obj = ObjectTableAt(id);
    if (obj->Player() != owner || obj->FlagClass() != game::simulation::ObjectClass::Civilian)
        return;

    void *const sub = ObjectSubAt64(obj);
    if (((uint32_t (CC_THISCALL *)(void *))VFUNC(sub, 18))(sub) != 0x12u) {
        sectors[to]->AddToWord24(static_cast<int>(obj->type), 1);
        sectors[from]->AddToWord24(static_cast<int>(obj->type), -1);
    }
    void *const sub2 = ObjectSubAt64(obj);
    if (((uint32_t (CC_THISCALL *)(void *))VFUNC(sub2, 28))(sub2) != 0) {
        --sectors[from]->settlerSlotCount;
        ++sectors[to]->settlerSlotCount;
    }
    if ((static_cast<uint32_t>(ObjectTableAt(id)->flags) & 0x40u) == 0)
        return;
    sectors[from]->Remove(id);
    sectors[to]->Push(static_cast<int>(obj->type), id);
}

void CC_THISCALL S4R_CEcoSectorManager_ReassignSector(CEcoSectorManager *self, int cell, int from, int to)
{
    self->ReassignSector(cell, from, to);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A0040 (thiscall, no arguments; ret 0): the first empty slot at or after the hint minCleared (1 when the hint is not positive).
   The hint takes the index found. When every slot up to 0x3FFF is taken, the hint becomes 0x4000 and the result is -1. */
int CEcoSectorManager::FindFreeSlot()
{
    int index = minCleared;
    if (index <= 0)
        index = 1;
    while (index < 0x4000) {
        if (slots[index] == nullptr) {
            minCleared = index;
            return index;
        }
        ++index;
    }
    minCleared = 0x4000;
    return -1;
}

/* 0x4A0C80 (thiscall, one stack argument: the owner; ret 4; eax is the index). The index comes from FindFreeSlot. A block of 0x3C8 bytes
   (operator new, 0x5B0242) becomes a CEcoSector through its constructor (owner byte, index); the index is appended to the owner's list
   (CPlayerGameData::AppendSlot on 0x7D1B60 + 0x90 * owner); the AI manager's event 0xD gets (owner, index, the sector's field 0C).
   The original's EH frame only guards the block while the constructor runs (no catch): it is not reproduced. operator new does not
   return null (it throws), so the null test of the original is not kept: the constructor is always run. */
int CEcoSectorManager::AddSector(int owner)
{
    const int index = FindFreeSlot();
    void *const block = msvc6::OperatorNew(0x3C8u);
    CEcoSector *const created = static_cast<CEcoSector *>(
        S4R_CEcoSector_Ctor(block, static_cast<uint8_t>(owner), static_cast<uint32_t>(index)));
    game::CPlayerManager::GameData(owner).AppendSlot(static_cast<uint16_t>(index));
    const int32_t aiEventData = created->aiEventData;
    game::ai::CAIMain::Current()->Event(0xD, owner, index, aiEventData);
    return index;
}

int CC_THISCALL S4R_CEcoSectorManager_FindFreeSlot(CEcoSectorManager *self)
{
    const int result = self->FindFreeSlot();
    S4R_NO_TAIL_JUMP();
    return result;
}

int CC_THISCALL S4R_CEcoSectorManager_AddSector(CEcoSectorManager *self, int owner)
{
    const int result = self->AddSector(owner);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4A09C0 (ret 4) and 0x4A0C70 (ret 4) are plain forwards: 0x4A0C80 (AddSector, its result returned) and 0x4A0D10 */
int  CC_THISCALL S4R_CEcoSectorManager_AddSectorWrap(CEcoSectorManager *self, int owner)
{
    volatile int result = self->AddSector(owner);  /* not a tail call: the wrapper ends in ret 4 */
    return result;
}
void CC_THISCALL S4R_CEcoSectorManager_RemoveSectorWrap(CEcoSectorManager *self, int index) { self->RemoveSector(index); }

int  CC_THISCALL S4R_CEcoSectorManager_Count(CEcoSectorManager *self, int owner) { return self->Count(owner); }
int  CC_THISCALL S4R_CEcoSectorManager_Base(CEcoSectorManager *self, int player) { return self->Base(player); }
void CC_THISCALL S4R_CEcoSectorManager_UpdateBases(CEcoSectorManager *self) { self->UpdateBases(); }
int  CC_THISCALL S4R_CEcoSectorManager_FindSlotOfOwner(CEcoSectorManager *self, int owner) { return self->FindSlotOfOwner(owner); }
int  CC_THISCALL S4R_CEcoSectorManager_FindSlotOfOwnerAfter(CEcoSectorManager *self, int owner, int after) { return self->FindSlotOfOwnerAfter(owner, after); }
void CC_THISCALL S4R_CEcoSectorManager_SetSlot(CEcoSectorManager *self, int index, CEcoSector *sector, int flag) { self->SetSlot(index, sector, flag); }
void CC_THISCALL S4R_CEcoSectorManager_ClearSlot(CEcoSectorManager *self, int index) { self->ClearSlot(index); }
void CC_THISCALL S4R_CEcoSectorManager_SetFlag0(CEcoSectorManager *self, int a, int b) { self->SetFlag0(a, b); }
void CC_THISCALL S4R_CEcoSectorManager_CallEachSlot(CEcoSectorManager *self) { self->CallEachSlot(); }
void CC_THISCALL S4R_CEcoSectorManager_RemoveSector(CEcoSectorManager *self, int index) { self->RemoveSector(index); }
void CC_THISCALL S4R_CEcoSectorManager_Reset(CEcoSectorManager *self) { self->Reset(); }
void CC_THISCALL S4R_CEcoSectorManager_DestructBody(CEcoSectorManager *self) { self->DestructBody(); }
void CC_THISCALL S4R_CEcoSectorManager_Construct(CEcoSectorManager *self) { self->Construct(); }
int  CC_THISCALL S4R_CEcoSectorManager_CountTakenIn(CEcoSectorManager *self, int sector) { return self->CountTakenIn(sector); }
void CC_THISCALL S4R_CEcoSectorManager_RemoveId(CEcoSectorManager *self, int owner, unsigned id) { self->RemoveId(owner, id); }


namespace game::ecosector {

/* 0x4A1BA0 (thiscall, four stack arguments; ret 0x10): see CEcoSectorManager.hpp. The best distance starts at 0xFFFF and the
   compare is signed. */
uint32_t CEcoSectorManager::FindNearestPile(uint32_t player, int32_t x, int32_t y, uint32_t kind)
{
    using game::simulation::CObjectList;
    using game::simulation::CPile;

    uint32_t best = 0;
    int32_t bestDistance = 0xFFFF;
    for (int32_t index = 1; index <= count; index++) {
        CEcoSector *const sector = slots[index];
        if (sector == nullptr || static_cast<uint32_t>(sector->owner) != player)
            continue;
        uint32_t next = S4R_AINode_KindLink(sector, kind);
        while (next != 0) {
            const uint32_t current = next;
            CPile *pile = static_cast<CPile *>(CObjectList::Instance()[current]);
            if (pile == nullptr || static_cast<uint8_t>(pile->kind) != 0x10) {
                /* bug of the original kept: the pointer is zeroed and its word +0x2A is read all the same */
                CPile *volatile none = nullptr;
                pile = none;
            } else {
                const uint16_t pileTile = game::map::Landscape::Get().TileIds()[pile->CellIndex()];
                const uint16_t ownTile = game::map::Landscape::Get().TileIds()[game::map::Landscape::Get().Size() * y + x];
                if (game::map::TileRecord::At(pileTile).EcoSector() == game::map::TileRecord::At(ownTile).EcoSector()) {
                    const uint32_t at = static_cast<uint32_t>(static_cast<int>(pile->pos));
                    const int32_t distance = game::map::HexDistance(x - static_cast<int32_t>(at & 0xFFFFu),
                                                                    y - (static_cast<int32_t>(at) >> 16));
                    if (distance < bestDistance) {
                        bestDistance = distance;
                        best = current;
                    }
                }
            }
            next = pile->word2A;
        }
    }
    return best;
}

} /* namespace game::ecosector */

uint32_t CC_THISCALL S4R_CEcoSectorManager_FindNearestPile(game::ecosector::CEcoSectorManager *self, uint32_t player, int32_t x, int32_t y, uint32_t kind)
{
    const uint32_t result = self->FindNearestPile(player, x, y, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}


/* 0x4A0D70 (two stack arguments; ret 8; ecx is not read). 1. The AI manager gets event 0x10 with the source's owner, the word pair
   (target << 16) | source and the target's dword at +0xC. 2. When the source's idle counter (+0x14) is not zero, its claim counters
   are zeroed (ClearClaimCounters, 0x49DB90) and recounted from the construction sites of its owner: every building kind 1..0x52, the chain of
   CBuildingLists through nextInList, stopping at an empty entry or a non-building. A site with flag bit 24 whose cell sector is the
   source or the target adds its claims (the flags at +0x1B8..+0x1BC) to that sector. 3. The ten bytes at +0x358 of the source are
   added to the target under the keys of the table at 0x627FF8 (8-byte entries). 4. The byte vectors roundRobinKeysType16/roundRobinAmountsType16 and roundRobinKeysType15/roundRobinAmountsType15 of the
   source (keys and amounts) are added to the target. */
void game::ecosector::CEcoSectorManager::InheritSplitSector(int source, int target)
{
    CEcoSector **const sectors = Instance().slots;
    CEcoSector *const to = sectors[target];
    CEcoSector *const from = sectors[source];
    game::ai::CAIMain::Current()->Event(0x10, static_cast<int>(from->owner),
                                        static_cast<int>((static_cast<uint32_t>(target) << 16) | static_cast<uint32_t>(source)),
                                        to->aiEventData);
    if (from->flagClaimCount != 0) {
        from->ClearClaimCounters();
        for (int kind = 1; kind < 0x53; ++kind) {
            uint32_t id = static_cast<uint32_t>(game::buildings::CBuildingLists::Instance().FirstObject(from->owner, kind));
            while (id != 0) {
                game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[id];
                if (obj == nullptr || obj->kind != game::simulation::ObjectKind::Building)
                    break;
                game::simulation::CBuilding *const building = static_cast<game::simulation::CBuilding *>(obj);
                if ((game::simulation::Bits(building->flags) & game::simulation::Bits(game::simulation::ObjectFlags::UnderConstruction)) != 0) {
                    const uint32_t at = building->CellRecordHighWord();
                    if (at == static_cast<uint32_t>(source) || at == static_cast<uint32_t>(target)) {
                        const game::roles::buildings::CBuildingSiteRole *const site =
                            static_cast<const game::roles::buildings::CBuildingSiteRole *>(building->role);
                        CEcoSector *const s = sectors[at];
                        if (site->claimMode != 0)
                            s->flagClaimCount = static_cast<uint8_t>(s->flagClaimCount + 1);
                        if (site->diggerClaim != 0) {
                            const int32_t amount = site->maxDiggers;
                            s->diggerClaimCount = static_cast<int8_t>(s->diggerClaimCount + 1);
                            s->diggerClaimAmount = static_cast<int16_t>(s->diggerClaimAmount + static_cast<int16_t>(amount));
                        }
                        if (site->builderClaim != 0) {
                            const int8_t amount = static_cast<const int8_t *>(site->tableEntry)[7];
                            s->builderClaimCount = static_cast<int8_t>(s->builderClaimCount + 1);
                            s->builderClaimAmount = static_cast<int16_t>(s->builderClaimAmount + amount);
                        }
                        if (site->boardClaim != 0)
                            s->boardClaimCount = static_cast<uint8_t>(s->boardClaimCount + 1);
                        if (site->stoneClaim != 0)
                            s->stoneClaimCount = static_cast<uint8_t>(s->stoneClaimCount + 1);
                    }
                }
                id = building->nextInList;
            }
        }
    }
    for (uint32_t i = 0; i < 10; ++i)
        to->AddToBytes358(game::ecosector::KeySlot::Table()[i].key, from->bytes358[i]);
    for (uint32_t i = 0; from->roundRobinKeysType16.begin != 0 && i < from->roundRobinKeysType16.end - from->roundRobinKeysType16.begin; ++i) {
        const uint8_t amount = reinterpret_cast<const uint8_t *>(from->roundRobinAmountsType16.begin)[i];
        to->AddAmountByKey398(reinterpret_cast<const uint8_t *>(from->roundRobinKeysType16.begin)[i], amount);
    }
    for (uint32_t i = 0; from->roundRobinKeysType15.begin != 0 && i < from->roundRobinKeysType15.end - from->roundRobinKeysType15.begin; ++i) {
        const uint8_t amount = reinterpret_cast<const uint8_t *>(from->roundRobinAmountsType15.begin)[i];
        to->AddAmountByKey374(reinterpret_cast<const uint8_t *>(from->roundRobinKeysType15.begin)[i], amount);
    }
}

void CC_THISCALL S4R_CEcoSectorManager_InheritSplitSector(void *unusedEcx, int source, int target)
{
    (void)unusedEcx;
    game::ecosector::CEcoSectorManager::InheritSplitSector(source, target);
    S4R_NO_TAIL_JUMP();
}
