/* game/CEcoSectorManager.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CECOSECTORMANAGER_HPP
#define S4R_CECOSECTORMANAGER_HPP

#include "game/buildings/BuildingFootprint.hpp"
#include "game/CPlayerManager.hpp"
#include "game/simulation/CSettlers.hpp"
#include "msvc6.h"
#include "util/SUShortVector.hpp"

/* CEcoSectorManager.cpp */

/* The manager of all eco sectors at 0x779890 (the class name is not known: it has no RTTI of its own
   under an Eco / Sector name; named after its job). It is a registry of the CEcoSector objects by index
   (slots 1..count, set and cleared by 0x4A0080 / 0x4A00C0), with a value and a settler id vector per
   player: per player p (1..8) it keeps the settlers taken from the sectors for building work in ids[p]. */
namespace game::simulation {
class ObjectBase;
}

namespace io {
class CMapFile;
}

namespace game::ecosector {
class CEcoSector;
class CEcoSectorIterator;
class CEcoSectorManager {
public:
    static CEcoSectorManager &Instance() { return s_instance; } /* the registry of the sectors */
    static CEcoSectorManager s_instance; /* 0x779890 in the exe; a variable of the rebuild now */
    /* one iterator per player, from player 1 (0x7D1BF0) */
    static CEcoSectorIterator *Iterators() { return reinterpret_cast<CEcoSectorIterator *>(&::game::CPlayerManager::GameData(1)); }
    /* the sector table at 0x7798A4: the sector (a pointer per id, below 0x4000; null for an empty id). The slots are the manager's. */
    static CEcoSector *&SectorSlot(uint32_t id) { return s_instance.slots[id]; }
    /* the wanted size of player p's sector ids (0x72CEE8 + 0x10C * (p - 1)): column 1 of row p of the settler counts */
    static int32_t &WantedSize(int p) { return reinterpret_cast<int32_t &>(game::simulation::CSettlers::Instance().grids[1][67 * p + 1]); }
    /* the per-race factors of the building counts in Value: dummyValue of the building records 42, 41 and 40 of the race (kinds
       0x2A, 0x29 and 0x28), indexed by the race's record offset (race * 70384, 83 records); the meaning is a guess from the use */
    static int32_t &RaceFactorKind2A(unsigned raceOffset) { return RaceRecord(raceOffset, 42).dummyValue; }
    static int32_t &RaceFactorKind29(unsigned raceOffset) { return RaceRecord(raceOffset, 41).dummyValue; }
    static int32_t &RaceFactorKind28(unsigned raceOffset) { return RaceRecord(raceOffset, 40).dummyValue; }
    static game::buildings::BuildingFootprint &RaceRecord(unsigned raceOffset, uint32_t building)
    {
        return game::buildings::BuildingFootprint::At(raceOffset / sizeof(game::buildings::BuildingFootprint) + building);
    }
    void Update();                       /* 0x49fee0: every 32nd tick */
    void Step();                         /* 0x4a1190: trim or fill each player's ids to the wanted size */
    int  Value(int player);              /* 0x4a1620: the player's eco value */
    /* 0x4B9660 (stdcall, one stack argument; ret 4): Instance().Value(player). The original loads the registry into ecx itself, so the
       caller's ecx is not read. */
    static int ValueOfInstance(int player);

    int           Count(int owner);                        /* 0x49ff70: ids[owner].Size() */
    int           Base(int player);                        /* 0x4a1600: base[player] (0 outside 1..8) */
    void          UpdateBases();                           /* 0x49ff10: base[p] from the target of p */
    int           FindSlotOfOwner(int owner);              /* 0x4a1f60: first slot with this owner, else 0 */
    int           FindSlotOfOwnerAfter(int owner, int after); /* 0x4a1fa0 */
    void          SetSlot(int index, CEcoSector *sector, int flag);   /* 0x4a0080 */
    void          ClearSlot(int index);                    /* 0x4a00c0: destroys the slot's sector */
    void          SetFlag0(int a, int b);                  /* 0x4a09d0: sectorMergeInProgress = 1 (both args unused; the name is kept for the hook) */
    void          CallEachSlot();                          /* 0x4a1f30: 0x49dae0 on every slot 1..count */
    void          RemoveSector(int index);                 /* 0x4a0d10 */
    void          Reset();                                 /* 0x49fe50: destroys all slots, empties ids */
    /* 0x49FD50 (thiscall, no arguments; plain ret): the constructor body of the registry, run by the initializer 0x49FD20 (see the .cpp) */
    void          Construct();
    void          ClearRegistry();                         /* the clearing of Reset and Construct: 0x400F dwords, the counters, ids end = begin */
    /* 0x4A0530 (thiscall, one stack argument: the map file; ret 4): loads chunk 0xB4 of a save (CEcoSectorManager_Load.cpp). */
    void          Load(io::CMapFile &file);
    /* 0x49FDF0 (thiscall, no arguments; plain ret): the body of the destructor. Reset, then the nine ids vectors are destroyed
       last element first (0x5B0286 with the vector destructor 0x41E3C0). The only unwind action of the original's frame (state 0)
       does the same destruction when Reset throws, so the port keeps it in a msvc6::UnwindGuard. See CEcoSectorManager.cpp. */
    void          DestructBody();
    void          DestroyIds();                            /* the ids destruction of DestructBody: 0x5B0286 over ids (9 x 0x10 bytes), 0x41E3C0 each */
    int           CountTakenIn(int sector);                /* 0x49ffa0 */
    void          RemoveId(int owner, unsigned id);        /* 0x4a16c0: swap with last, end -= 1 */
    /* 0x4A0F30 (thiscall, two stack arguments: the survivor and the loser sector ids, both indexes of the table at 0x7798A4; ret 8):
       the loser's sector is absorbed by the survivor's (called by CTiling::MergeEcoSectors). sectorMergeInProgress is cleared, the AI manager's
       event 0xF runs (slot 11), the survivor's byte and word fields take the loser's, the byte vectors are added, the loser's
       object lists move to the survivor, and the 67 words at +0x24 are added. See the .cpp. */
    void          AbsorbSector(int survivor, int loser);
    /* 0x4A0D70 (two stack arguments: the source and the target sector ids, both indexes of the table at 0x7798A4; ret 8; ecx is
       not read; no caller reads eax): the sector `target`, split off `source`, gets its share: the AI manager's event 0x10, the
       building claim counters of both are recounted, and the byte vectors of the source are added to the target. See the .cpp.
       The name is a guess. */
    static void   InheritSplitSector(int source, int target);
    /* 0x4A09E0 (thiscall, three stack arguments: cell, from, to; ret 0xC): the map cell leaves eco sector `from` for `to` (0 = none),
       with its pile and its object. See the .cpp. */
    void          ReassignSector(int cell, int from, int to);
    /* 0x4A0040 (thiscall, no arguments; ret 0): the first empty slot at or after the hint minCleared (1 when the hint is not positive);
       the hint takes the index. When every slot up to 0x3FFF is taken, the hint becomes 0x4000 and the result is -1. */
    int           FindFreeSlot();
    /* 0x4A1BA0 (thiscall, four stack arguments: the player, x, y, the pile kind; ret 0x10; returns the pile's id or 0): over
       the player's sectors, the nearest pile of the kind (the sector's chain of KindLink) that lies in the eco sector of
       (x, y). The name is a guess. */
    uint32_t      FindNearestPile(uint32_t player, int32_t x, int32_t y, uint32_t kind);
    /* 0x4A0C80 (thiscall, one stack argument: the owner; ret 4): creates a sector in FindFreeSlot's index (operator new of 0x3C8 bytes and
       the constructor), appends the index to the owner's list (CPlayerGameData::AppendSlot), and the AI manager's event 0xD goes out.
       Returns the index. See the .cpp. */
    int           AddSector(int owner);
    /* the sector table at 0x7798A4 (sectors by id, below 0x4000; an empty entry gives 0 or false). The serial is the dword at +0xC
       of the sector (SetSlot writes it), the owner is the byte at +0x12 (CEcoSector::owner). */
    static uint8_t SectorOwner(uint32_t id);                       /* 0x5097E0 (cdecl, one argument, ret 0) */
    static uint32_t SectorSerial(uint32_t id);                     /* 0x5097C0 (cdecl, one argument, ret 0) */
    static bool     SerialMatches(uint32_t id, uint32_t serial);   /* 0x509790 (cdecl, two arguments, ret 0) */
    static uint32_t SectorWord24One(uint32_t id);                  /* 0x509810 (cdecl, one argument, ret 0): the sector's Word24(1), 0 when none */
    /* 0x4B7B40 (cdecl, the table index and the owner; plain ret; static): the sector at the index when the index is positive (signed)
       and its owner byte (+0x12) equals the owner; null otherwise */
    static CEcoSector *SectorOfIndexOwnedBy(int index, uint32_t owner);
    /* 0x4B7B70 (cdecl, one object; plain ret; static): null for a null object; else the sector at the index that the object's cell
       gives (CBuilding::CellRecordHighWord, the high word of the cell's tile record), null when that index is 0 */
    static CEcoSector *SectorOfObjectCell(const game::simulation::ObjectBase *obj);
    /* 0x4A1B00 (cdecl, three stack arguments: the good, the change, the sector index; plain ret; static): the sector at the index
       (the table at 0x7798A4, no range check) gets ChangeTransportPriority (0x49CCE0), then the event 0x25C with the transport
       priority record (0x7944C8) as lParam goes to the event engine, when there is one. The event's extra word is the first dword
       of the engine's current handle (the CEvn_Event constructor). The caller (0x4B815B) does not read eax. */
    static void ChangeTransportPriorityAndNotify(uint32_t good, int32_t change, uint32_t index);

    /* +0x00: 1 from SetFlag0 (0x4A09D0) until AbsorbSector (0x4A0F30) clears it; ReassignSector (0x4A09E0) skips the object move
       while it is set. A guess from that order: it is the merge in progress. Zeroed by Reset. Saved in chunk 0xB4. */
    int           sectorMergeInProgress;
    int           minCleared;            /* +0x04: lowest index cleared by ClearSlot; 1 after Reset */
    int           count;                 /* +0x08: highest slot index in use */
    int           maxIndex;              /* +0x0C: highest index ever in use */
    unsigned      serial;                /* +0x10: next serial for a sector (0x10000000 after Reset) */
    CEcoSector   *slots[0x4000];         /* +0x14: sectors by index; index 0 is unused */
    int           tickCounter;           /* +0x10014 */
    int           base[9];               /* +0x10018: a value per player (index 0 unused) */
    util::SUShortVector ids[9];                /* +0x1003C: index 0 unused */
};
}

static_assert(sizeof(util::SUShortVector) == 0x10, "ids are 16-byte vectors");
static_assert(sizeof(game::ecosector::CEcoSectorManager) == 0x100CC, "manager size");
static_assert(offsetof(game::ecosector::CEcoSectorManager, sectorMergeInProgress) == 0x00, "manager layout");
static_assert(offsetof(game::ecosector::CEcoSectorManager, minCleared) == 0x04, "manager layout");
static_assert(offsetof(game::ecosector::CEcoSectorManager, count) == 0x08, "manager layout");
static_assert(offsetof(game::ecosector::CEcoSectorManager, maxIndex) == 0x0C, "manager layout");
static_assert(offsetof(game::ecosector::CEcoSectorManager, serial) == 0x10, "manager layout");
static_assert(offsetof(game::ecosector::CEcoSectorManager, slots) == 0x14, "manager layout");
static_assert(offsetof(game::ecosector::CEcoSectorManager, tickCounter) == 0x10014, "manager layout");
static_assert(offsetof(game::ecosector::CEcoSectorManager, base) == 0x10018, "manager layout");
static_assert(offsetof(game::ecosector::CEcoSectorManager, ids) == 0x1003C, "manager layout");

/* hook entry points (CEcoSectorManager.cpp; cdecl) */
uint32_t CC_CDECL S4R_CEcoSectorManager_SectorOwner(uint32_t id);                  /* 0x5097E0 (ret 0) */
uint32_t CC_CDECL S4R_CEcoSectorManager_SectorSerial(uint32_t id);                /* 0x5097C0 (ret 0) */
uint8_t CC_CDECL S4R_CEcoSectorManager_SerialMatches(uint32_t id, uint32_t serial); /* 0x509790 (ret 0) */
uint32_t CC_CDECL S4R_CEcoSectorManager_SectorWord24One(uint32_t id);             /* 0x509810 (ret 0) */
game::ecosector::CEcoSector *CC_CDECL S4R_CEcoSectorManager_SectorOfIndexOwnedBy(int index, uint32_t owner); /* 0x4B7B40 (plain ret) */
game::ecosector::CEcoSector *CC_CDECL S4R_CEcoSectorManager_SectorOfObjectCell(const game::simulation::ObjectBase *obj); /* 0x4B7B70 (plain ret) */
void CC_CDECL S4R_CEcoSectorManager_ChangeTransportPriorityAndNotify(uint32_t good, int32_t change, uint32_t index); /* 0x4A1B00 (plain ret) */

void CC_THISCALL S4R_CEcoSectorManager_Update(game::ecosector::CEcoSectorManager *self);
void CC_THISCALL S4R_CEcoSectorManager_Step(game::ecosector::CEcoSectorManager *self);
int  CC_THISCALL S4R_CEcoSectorManager_Value(game::ecosector::CEcoSectorManager *self, int player);
int  CC_STDCALL S4R_CEcoSectorManager_ValueOfInstance(int player); /* 0x4B9660 (stdcall, ret 4) */
int  CC_THISCALL S4R_CEcoSectorManager_Count(game::ecosector::CEcoSectorManager *self, int owner);
int  CC_THISCALL S4R_CEcoSectorManager_Base(game::ecosector::CEcoSectorManager *self, int player);
void CC_THISCALL S4R_CEcoSectorManager_UpdateBases(game::ecosector::CEcoSectorManager *self);
int  CC_THISCALL S4R_CEcoSectorManager_FindSlotOfOwner(game::ecosector::CEcoSectorManager *self, int owner);
int  CC_THISCALL S4R_CEcoSectorManager_FindSlotOfOwnerAfter(game::ecosector::CEcoSectorManager *self, int owner, int after);
void CC_THISCALL S4R_CEcoSectorManager_SetSlot(game::ecosector::CEcoSectorManager *self, int index, game::ecosector::CEcoSector *sector, int flag);
void CC_THISCALL S4R_CEcoSectorManager_ClearSlot(game::ecosector::CEcoSectorManager *self, int index);
void CC_THISCALL S4R_CEcoSectorManager_SetFlag0(game::ecosector::CEcoSectorManager *self, int a, int b);
void CC_THISCALL S4R_CEcoSectorManager_CallEachSlot(game::ecosector::CEcoSectorManager *self);
void CC_THISCALL S4R_CEcoSectorManager_RemoveSector(game::ecosector::CEcoSectorManager *self, int index);
void CC_THISCALL S4R_CEcoSectorManager_RemoveSectorWrap(game::ecosector::CEcoSectorManager *self, int index);
int  CC_THISCALL S4R_CEcoSectorManager_AddSectorWrap(game::ecosector::CEcoSectorManager *self, int owner);
void CC_THISCALL S4R_CEcoSectorManager_Load(game::ecosector::CEcoSectorManager *self, io::CMapFile *file); /* 0x4A0530 (ret 4) */
void CC_THISCALL S4R_CEcoSectorManager_Reset(game::ecosector::CEcoSectorManager *self);
void CC_THISCALL S4R_CEcoSectorManager_DestructBody(game::ecosector::CEcoSectorManager *self); /* 0x49FDF0 (ret 0) */
void CC_THISCALL S4R_CEcoSectorManager_Construct(game::ecosector::CEcoSectorManager *self); /* 0x49FD50 (ret 0) */
int  CC_THISCALL S4R_CEcoSectorManager_CountTakenIn(game::ecosector::CEcoSectorManager *self, int sector);
void CC_THISCALL S4R_CEcoSectorManager_RemoveId(game::ecosector::CEcoSectorManager *self, int owner, unsigned id);
void CC_THISCALL S4R_CEcoSectorManager_AbsorbSector(game::ecosector::CEcoSectorManager *self, int survivor, int loser); /* 0x4A0F30 (ret 8) */
void CC_THISCALL S4R_CEcoSectorManager_InheritSplitSector(void *unusedEcx, int source, int target); /* 0x4A0D70 (static; ret 8) */
void CC_THISCALL S4R_CEcoSectorManager_ReassignSector(game::ecosector::CEcoSectorManager *self, int cell, int from, int to); /* 0x4A09E0 (ret 0xC) */
uint32_t CC_THISCALL S4R_CEcoSectorManager_FindNearestPile(game::ecosector::CEcoSectorManager *self, uint32_t player, int32_t x, int32_t y, uint32_t kind); /* 0x4A1BA0 (ret 0x10) */
int  CC_THISCALL S4R_CEcoSectorManager_FindFreeSlot(game::ecosector::CEcoSectorManager *self); /* 0x4A0040 (ret 0) */
int  CC_THISCALL S4R_CEcoSectorManager_AddSector(game::ecosector::CEcoSectorManager *self, int owner); /* 0x4A0C80 (ret 4) */
#endif
