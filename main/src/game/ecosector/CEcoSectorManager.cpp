/**
 * @file CEcoSectorManager.cpp
 * @brief CEcoSectorManager, CMapObject
 * @details
 *   CEcoSectorManager (CEcoSectorManager.hpp, the registry at 0x779890): every 32nd tick it brings, per player, the vector of settler ids to the wanted size (Update 0x49FEE0, Step 0x4A1190, Value 0x4A1620). Also rebuilt: the slots (SetSlot 0x4A0080, ClearSlot 0x4A00C0, RemoveSector 0x4A0D10 and its forward 0x4A0C70, Reset 0x49FE50), the ids (Count 0x49FF70, CountTakenIn 0x49FFA0, RemoveId 0x4A16C0), the bases (0x49FF10, 0x4A1600) and the slot searches (0x4A1F60, 0x4A1FA0, 0x4A1F30, 0x4A09D0, 0x4A09C0). Original: the constructor and destructor (0x49FD20, 0x49FDF0), AddSector 0x4A0C80, and 0x4A0530, 0x4A09E0, 0x4A0D70, 0x4A0F30, 0x4A1BA0
 */

/* CEcoSectorManager.cpp - CEcoSectorManager (CEcoSectorManager.hpp): every 32nd tick it brings, per player, the vector of
   settler ids it holds to the size the player's value asks for */
#include "game/map/TileRecord.hpp"
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/CEcoSectorIterator.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ecosector/CEcoSector_Dtor.hpp"
#include "game/objects/CMapObject.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/CPlayerManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/objects/CBuilding.hpp"
using engine::CEvn_Event;
using game::ecosector::CEcoSector;
using game::ecosector::CEcoSectorIterator;
using game::ecosector::CEcoSectorManager;
using util::SUShortVector;

#define g_ecoIterators     ((CEcoSectorIterator *)0x007D1BF0) /* per player, from player 1 */

/* original helpers called through their addresses (boundary of the rebuilt manager code) */
#define FUN_004A0C80_AddSector      ((int (CC_THISCALL *)(void *, int))0x004A0C80)  /* creates a sector, ret 4 */
#define FUN_004B8B10_ListRemove     ((void (CC_THISCALL *)(void *, int))0x004B8B10) /* removes an index from an owner's list, ret 4 */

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
    CEcoSector *const sector = reinterpret_cast<CEcoSector *const *>(0x007798A4u)[index];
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
    return reinterpret_cast<CEcoSector *const *>(0x007798A4u)[index];
}

uint8_t CC_CDECL S4R_CEcoSectorManager_SectorOwner(uint32_t id)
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
    ((void (CC_THISCALL *)(void *, CEvn_Event *))VFUNC(obj, 20))(obj, &ev);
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
    int a = S4R_CBuildingLists_CountOf(reinterpret_cast<game::buildings::CBuildingLists *>(counts), p, 0x2A, 1) * *(int *)(0x00695CC0 + rec);
    int b = S4R_CBuildingLists_CountOf(reinterpret_cast<game::buildings::CBuildingLists *>(counts), p, 0x29, 1) * *(int *)(0x00695970 + rec);
    int c = S4R_CBuildingLists_CountOf(reinterpret_cast<game::buildings::CBuildingLists *>(counts), p, 0x28, 1) * *(int *)(0x00695620 + rec);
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
        CEcoSectorIterator *iter   = &g_ecoIterators[p - 1];
        int                 target = *(int *)(0x0072CEE8 + 0x10C * (p - 1));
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
        int      x = *(int *)(0x0072CEE8 + 0x10C * (p - 1)) + 9;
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

/* 0x4A09D0 (ret 8): flag0 = 1; the two arguments are not used */
void CEcoSectorManager::SetFlag0(int, int)
{
    flag0 = 1;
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
    FUN_004B8B10_ListRemove((void *)(0x007D1B60 + 0x90 * owner), index);
    game::ai::CAIMain::Current()->Event(0xE, owner, index, (int)serial); /* the AI manager's slot 11 (0x50B0F0) */
}

/* 0x49FE50 (ret 0): destroys the sectors of slots 1..0x3FFF (0x497EA0, then operator delete), zeroes the manager
   up to ids (0x1003C bytes: flag0, minCleared, count, maxIndex and serial are then set to 1, 0, 0, 0x10000000) and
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

/* 0x4A09C0 (ret 4) and 0x4A0C70 (ret 4) are plain forwards: 0x4A0C80 (AddSector, its result returned) and 0x4A0D10 */
int  CC_THISCALL S4R_CEcoSectorManager_AddSectorWrap(CEcoSectorManager *self, int owner)
{
    volatile int result = FUN_004A0C80_AddSector(self, owner);  /* not a tail call: the wrapper ends in ret 4 */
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
int  CC_THISCALL S4R_CEcoSectorManager_CountTakenIn(CEcoSectorManager *self, int sector) { return self->CountTakenIn(sector); }
void CC_THISCALL S4R_CEcoSectorManager_RemoveId(CEcoSectorManager *self, int owner, unsigned id) { self->RemoveId(owner, id); }

