/* game/objects/CFerryShip.hpp - the ferry ship of the map (vtable 0x5CA328; a vehicle of the ship family, so a CVehicle).
   Its virtual slot 5 (0x466E00) runs the ship step 0x467600 (not rebuilt), then, when the state word at +0x14 has bit 9 (mask 0x200)
   set, stores the health frame (CVehicle::HealthFrame) in the byte at 0x732CAC; it returns the address 0x732C98. The inheritance from
   CVehicle is taken from the ship family's place in the vehicle layer, the layout of the ship's own fields is not decoded. */
#ifndef S4R_CFERRYSHIP_HPP
#define S4R_CFERRYSHIP_HPP

#include "msvc6.h"
#include "game/objects/DrawRecord.hpp"
#include "msvc6_vector.h"
#include "game/objects/CShip.hpp"
#include "game/info/CFerryLoadInfo.hpp"
#include "game/objects/FerryEntry.hpp"

namespace msvc6 { class OStream; }

namespace game::simulation {

class CFerryShip final : public CShip {
public:
    /* The constructors, 0x464E40 and 0x464F50; the destructor body is 0x464F00 (the entry block; then the ship's). */
    CFerryShip(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished);
    explicit CFerryShip(msvc6::IStream &stream);
    ~CFerryShip() override;
    static void operator delete(void *block); /* 0x4653A0: the pool */

    /* The virtual table 0x5CA328: what it changes of CShip's. */
    int SaveClassId() override;                                   /* 0: 0x464EE0 */
    void WriteSaveRecord(msvc6::OStream &stream) override;        /* 1: 0x465110 */
    void EntitySlot4() override;                                   /* 4: 0x465680 */
    DrawRecord *UpdateImage() override;                            /* 5: 0x466E00 */
    void VirtualSlot31(uint32_t argument) override;                /* 31: 0x465820 */
    uint32_t VirtualSlot32(uint32_t argument) override;            /* 32: 0x4667B0 */
    uint32_t VirtualSlot35(uint32_t first, uint32_t second) override; /* 35: 0x466B70 */
    void VirtualStepWalk() override;                               /* 36: 0x4653E0 */
    void VirtualSlot37(uint32_t argument) override;                /* 37: 0x466500 */
    void VirtualSlot38() override;                                 /* 38: 0x4659C0 */
    void VirtualSlot45(uint32_t argument) override;                /* 45: 0x466F70 */
    void VirtualSlot48(uint32_t argument) override;                /* 48: 0x465990 */

    /* 0x464E40 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct, the ferry constructor. The ship constructor
       0x467400 (CShip, not rebuilt; called by address) runs first. Then searchIndexA8 = 10, limitAC = 50, the allocator byte of
       entries = the low byte of the seventh argument, the entry vector is empty, markedWeight and entryWeight are 0, the dword at +0xC8
       is 0xF, pendingState is 0, lastKindByte is the ship's kind byte (CVehicle::kindByte), and the vtable 0x5CA328 goes to +0. */
    /* 0x464F50 (thiscall, one argument: the stream; ret 4; returns this): the ferry's load constructor. The ship base load
       CShip::ConstructForLoad (0x467510) runs first; its unwind action (state 0) is the ship destructor body 0x467500. Then
       searchIndexA8 = 10, limitAC = 50, the entry vector is empty with its allocator byte set to the low byte of the stream
       argument (the original reads that argument's stack slot; the rebuilt code does the same), dwordC8 = 0xF and the vtable
       0x5CA328. Its unwind action (state 1) frees the entry block. Then the version (must be 1), markedWeight and entryWeight (ints),
       pendingState (the low byte of a 16-bit value), lastKindByte (int), and a count (the low byte of a 16-bit value) of entries, each read
       as subkind, count, object id, packed, marked (bool), kind and flag (bool) and appended. */
    /* 0x466D10 (thiscall, one argument: the key; ret 4; returns bool): true when an entry has the key as its objectId (+0xC).
       The helper TryTakeObject uses it (the name is a guess). */
    bool HasEntryWithKey(uint32_t key);
    /* 0x464EE0 (thiscall, no arguments; ret 0): virtual slot 0 of CFerryShip 0x5CA328. Returns the dword of the global 0x62C2B8
       (its initial value is -1; the global is the ferry's type id, the transport ship's is 0x62C30C). */
    uint32_t TypeId();

    /* 0x464F10 (thiscall, no arguments; ret): the ferry's base destructor. Stores the ferry vtable (0x5CA328), frees the block at
       +0xB4 with 0x5AFEF6 (cdecl), clears the dwords at +0xB4, +0xB8 and +0xBC, then calls the ship base destructor 0x467500 (not
       rebuilt; called by address). The deleting destructor 0x464EF0 calls it first. */
    void BaseDestructor();

    /* 0x464EF0 (thiscall, one argument: the flags; ret 4): the ferry's deleting destructor. It runs BaseDestructor, then, when bit 0
       of the flags is set, gives the object to 0x4653A0 (cdecl; the free-list push that the allocator uses), and returns this. */
    CFerryShip *DeletingDestructor(uint32_t flags);

    /* 0x466100 (thiscall, no arguments; ret 0): when the dword at +0xCC is 1, the predicate ReleaseUnmarkedEntries (0x466140, bool)
       runs: true clears +0xCC; false sets it to 2 and registers the ferry for the logic update (RegisterForLogicUpdate with 0x10).
       Always returns true in al. The name is a guess. */
    bool UpdatePendingState();

    /* 0x466140 (thiscall, no arguments; ret 0; bool in al): ReleaseUnmarkedEntries (the name is a guess). Handles the entries that
       MarkEntry marked and that are not flagged yet: a vehicle goes to CWheeler and a settler to CSettler (both by RTTI); each is
       released, the counter at +0xC0 takes 5 or 1, and the entry is flagged. Returns false when neither cast gives an object. The
       walk and the cases are in the .cpp. */
    bool ReleaseUnmarkedEntries();

    /* 0x466E30 (thiscall, one argument: the object id; ret 4; bool in al): AddFlaggedEntry (the name is a guess). Pushes an entry
       for the object of the id, marks the first entry with that key (marked and flag bytes), gives the object bit 15 and adds
       5 or 1 to the counter at +0xC0. False when the object is missing. Called by MovingEntity's event 3. */
    bool AddFlaggedEntry(uint32_t id);

    /* 0x4667B0 (thiscall, one argument: the key; ret 4; CFerryShip vtable slot 32). Walks the 24-byte entries between the
       pointers at +0xB4 and +0xB8. The last entry whose dword at +0xC equals the key gets the byte at +0x14 set to 1. If an entry
       was found, the dword at +0xCC is read; when it is 2 or 0, or the byte at +0x67 is 0x11, ReleaseUnmarkedEntries (0x466140)
       runs, the dword at +0xCC is cleared, and the result is the call's return value. Otherwise the result is the dword at +0xCC.
       With no entry the result is 0. The result is the leftover eax of the original; its users are not known. */
    uint32_t MarkEntry(uint32_t key);

    /* 0x466840 (thiscall, one argument: the object id; ret 4; returns a code in eax): the ferry takes the settler or vehicle of
       the id on board. Returns 0 when it did; 2 when the ferry has not the flag bit 25, the object casts to neither class or
       the virtual slot 35 finds no cell; 3 when CanAdd refuses the kind; 4 for another owner, a nonzero virtual slot 18 of
       the object or an entry that is already there (0x466D10). The name is a guess. */
    int32_t TryTakeObject(uint32_t id);

    /* 0x465990 (thiscall, one argument: the id; ret 4; CFerryShip vtable slot 48). The object of the id (CObjectList) is looked
       up. Nothing happens when it is missing or its dword at +0x14 has the bit 0x3000000 set; otherwise this's virtual slot 31
       (+0x7C) gets the id. The name is a guess from the flag test. */
    void NotifyUnflagged(uint32_t id);

    /* 0x466F70 (thiscall, one argument: the target, an object whose virtual slot 0 is called; ret 4; CFerryShip vtable slot 45).
       Walks the 24-byte entries between the pointers at +0xB4 and +0xB8. For each entry the object of its dword key at +0xC
       (CObjectList) is looked up; when it exists and its dword at +0x14 has 0x3000000 set, the target's slot 0 is called with the
       object's byte at +0xA and word at +0xC. The name is a guess. */
    void ReportFlaggedEntries(void *target);

    /* 0x466030 (thiscall, two arguments: the out pointers for x and y; ret 8; called by address from the ferry's slot 35,
       0x466B70). Searches the neighbour offsets of the ship's position (+0x18, packed) for a cell whose byte 1 is above 8.
       The count of offsets is the word at 0x66E5BE + 4 * the index at +0xA8, inclusive. Each candidate in the map is
       scored by game::map::HexDistance of its offset; a candidate closer than the limit (the index + 1) replaces the best
       and stores its cell in the two out pointers. Returns the best distance (the index + 1 when none). The name is a guess. */
    int32_t SearchNeighbourCells(int32_t *outX, int32_t *outY);

    /* 0x466B70 (thiscall, two stack arguments: the first is not read, the second is an object id; ret 8; CFerryShip vtable
       slot 35). Runs SearchNeighbourCells. When the best distance is within the index at +0xA8, the object of the id must
       exist and lie within the limit at +0xAC (game::map::HexDistance from the ferry's position at +0x18). Then the helper
       0x465C90 (thiscall, the id and the two cell coordinates; ret 0xC; not rebuilt) is called. On success returns the
       packed cell (y << 16) + x; otherwise 0. The name is a guess. */
    uint32_t PickNearbyCell(uint32_t unused, uint32_t id);
    /* vtable slot 35 (PickNearbyCell; thiscall, two stack arguments, ret 8; eax result): the only body of the family, so it is called directly */
    uint32_t CallPickNearbyCell(uint32_t unused, uint32_t id)
    {
        S4R_COUNT_WRAPPER(CFerryShip_PickNearbyCell);
        if (S4R_WRAPPER_VIRTUAL(CFerryShip_PickNearbyCell))
            return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t)>(VFUNC(this, 35))(this, unused, id);
        return PickNearbyCell(unused, id);
    }

    /* 0x465C90 (stdcall, three stack arguments: the object id, the pointers to x and y; ret 0xC; the answer is al; static, the
       ferry is not used). The helper of PickNearbyCell: the neighbour cells of (*x, *y) are tried in order; a settler needs a
       clear cell (flag bit 0 and a zero cell word), another kind needs util::PointAcceptedForKind as well; then the path search
       (AStarTiling::FindPath from the object's position) must reach the cell. The first cell that passes is stored in *x and *y.
       The name is a guess; the neighbour table and the path flags are in the .cpp. */
    static uint8_t CC_STDCALL FindPathToFreeNeighbourCell(uint32_t id, int32_t *x, int32_t *y);

    /* 0x466E00 (thiscall, no arguments; ret 0): virtual slot 5 of CFerryShip 0x5CA328. Calls the ship step 0x467600 with this,
       then, when the state word at +0x14 has mask 0x200 set, stores the low byte of HealthFrame() at 0x732CAC. Returns 0x732C98
       (the address of a result the caller reads; its name is not known). */
    DrawRecord *StepAndDraw();

    /* 0x4659C0 (thiscall, no arguments; ret 0): ProcessEntries. Returns at once when the flag word at +0x14 has bit 0x4000000.
       Otherwise SearchNeighbourCells gives the best distance and two cells; when it is within the index at +0xA8, every live entry
       (count at +8 above zero and flag byte at +0x15 set) of the table between +0xB4 and +0xB8 is tested by 0x465E30 (kind, cells)
       and 0x465B50 (object id, cells). An entry that passes takes its count times an amount (5 for kind 4 with subkind 4 or 5, else
       1) off the counters at +0xC0 and +0xC4, clears its count and flag, and stores the cells as a packed (y << 16) + x. Then the
       table is compacted (0x466C70) and the virtual slot 37 (0x466500) runs with 1. Entries are 24 bytes; the meaning of the
       counters and of the table is not named yet. */
    void ProcessEntries();
    /* 0x465E30 (thiscall, three stack arguments: the kind, the pointers to x and y; ret 0xC; returns bool in al): KindCheck (the
       name is a guess; ProcessEntries calls it). The neighbour offsets of SearchNeighbourCells are tried (the count + 1 of them,
       from the word at 0x66E5BE + 4 * index). For each, the cell (*x + dx, *y + dy) must lie in the map (unsigned compare). A kind 1
       cell must have its blocked bit (bit 0 of the flag byte) clear and no cell word; any other kind must pass the stdcall helper
       0x46C1F0 (x, y, kind; ret 0xC; not rebuilt, called by address). Then no entry may occupy the cell: for every entry, the cell
       of its packed position plus each of the six offsets at 0x681E20 must differ from the cell plus each of the six offsets. A cell
       that passes with a zero cell word stores x and y through the pointers and returns true. */
    bool KindCheck(uint32_t kind, int32_t *x, int32_t *y);
    /* 0x465B50 (thiscall, three stack arguments: the object id, cellA, cellB; ret 0xC; returns bool in al): ObjectCheck (the name
       is a guess; ProcessEntries calls it). The object of the id (CObjectList) is taken when its kind is 2 or 4 and it casts to
       CWheeler (RTTI, source CVehicle); it then gets the event 0x19 (type 0, data0 = this's id, data1 = cellA, data2 = cellB)
       through its slot 20, and the result is true. Otherwise an object of kind 1 that casts to CSettler (RTTI, the same type twice)
       gets the event 0x19 with data1 = (cellB << 16) + cellA, and the result is true. Otherwise false. */
    bool ObjectCheck(uint32_t id, int32_t cellA, int32_t cellB);
    /* 0x465680 (thiscall, no arguments; ret 0; virtual slot 4): ApplyEntries (the name is a guess). Walks the entries while the
       count (recomputed each step) allows. A live entry (count above zero) whose kind is not 1 goes to 0x46C350 with its key. A kind 1
       entry with its flag set goes to CMapObjectMgr::ReleaseId. A kind 1 entry with the flag clear has its object looked up in the
       table at 0x738A4C (by key), cast to IMovingEntity (RTTI 0x5B03B0); that object gets a CEntityEvent (event 7, data0 = this's id)
       through its slot 20, then this's slot 16 gets the object's word +8. At the end the entries are emptied (last = first) and
       ReleaseObjectTasks (0x469C70) runs. The SEH frame of the original (no catch block) is not reproduced. */
    void ApplyEntries();
    /* 0x4653E0 (thiscall, no arguments; ret 0; virtual slot 36): StepWalkerAndEntries (the name is a guess). The timer step of
       CShip (0x467730), then ReportSubkindCounts(1) when SelectedAux is set, the walker step by the kind byte (6, 0x11, 0x1B), and,
       for kind 6 and a clear OutOfAction flag, the entries walk (see the .cpp). The SEH frame (no catch) is not reproduced. */
    void StepWalkerAndEntries();
    /* 0x465820 (thiscall, one argument: the key; ret 4; virtual slot 31): EraseEntry (the name is a guess). The last entry whose key
       equals the argument is found. Then the dword at +0xCC is cleared, a CEntityEvent (event 0x11, type 0xD, data1 = pos) goes to
       this's slot 20, the counter at +0xC4 is lowered by the entry's count times 5 (kind 4 with subkind 4 or 5) or 1, and the first
       entry (up to and including the last one) with that key is removed by shifting the later entries down. The original's search
       reads the entry at the end pointer too (kept). */
    void EraseEntry(uint32_t key);
    /* 0x466D70 (thiscall, one stack argument: a pointer to an entry whose objectId is the key; ret 4): RemoveEntryMatching (the name
       is a guess). See CFerryShip_RemoveEntryMatching.cpp. */
    void RemoveEntryMatching(const FerryEntry *pattern);

    /* 0x466C70 (thiscall, no arguments; ret 0): the compaction of the entries between +0xB4 and +0xB8. An entry whose count (+8) is
       not above zero is removed: the entries after it move down one (msvc6::Vector::CopyDown), and the end goes down by one entry.
       The position stays on the same index after a removal. */
    void CompactEntries();
    /* 0x466500 (thiscall, one stack argument: the flag; ret 4; virtual slot 37): ReportSubkindCounts (the name is a guess). Clears
       twelve counters and sets 0x7945DC to 0x17. For each entry (index from 0, the count re-read each step) whose flag byte is set,
       the subkind minus 4 selects a counter (a table of 60 entries, subkinds 4 to 63; other subkinds select none) that gets the
       entry's count added. Then a CEvn_Event (0x25C when the flag's low byte is set, else 0x25A; wParam 0, lParam 0x7945D8) is sent
       through the event engine. The SEH frame of the original (no catch block) is not reproduced. */
    void ReportSubkindCounts(uint32_t flag);
    /* the report block of ReportSubkindCounts: the dword at 0x7945E0 + 4 * index, index 0 to 11 (contiguous; the names are guesses) */
    static uint32_t &ReportWord(unsigned index) { return game::info::CFerryLoadInfo::Instance().values[index]; }
    /* the panel counter (ReportWord index) that a passenger of this vehicle or settler type adds to, or -1 when none does */
    static int PanelCounterOfType(uint32_t type);
    /* the dword at 0x7945DC, set to 0x17 before the report (its meaning is not known yet) */
    static uint32_t &ReportKind() { return game::info::CFerryLoadInfo::Instance().kind; }
    /* 0x465110 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. CShip::Write (0x4675A0) on this, then
       ' ' 1 ' ', the ints at +0xC0, +0xC4, +0xCC and +0xD0, the count byte (the entries between +0xB4 and +0xB8 divided by 24, 0 when
       the first is null) and, for each of count entries, the ints subkind, count, object id and packed, the bool marked, the int
       kind and the bool flag. Each value as ' ' value ' '. */
    void Dump(msvc6::OStream &os);

    int32_t searchIndexA8;              /* +0xA8: the search radius index, also the distance limit of the cell search */
    int32_t limitAC;                    /* +0xAC: the hex distance within which an object is picked up */
    msvc6::Vector<FerryEntry> entries;  /* +0xB0: (first +0xB4, last +0xB8, end +0xBC) */
    uint32_t markedWeight;                   /* +0xC0: the weight of the marked objects (+5 for a heavy kind, else +1, when one is marked); lowered when an entry is taken */
    uint32_t entryWeight;                   /* +0xC4: the weight of the entries (the same amounts, added when an entry is appended); lowered when an entry is spent */
    uint32_t dwordC8;                   /* +0xC8: 0xF from the constructor (meaning not known) */
    uint32_t pendingState;                   /* +0xCC: 1 after an entry is appended, 2 when the ferry stands on the cell; UpdatePendingState and MarkEntry act on it */
    uint32_t lastKindByte;                   /* +0xD0: the kind byte of the last step (StepWalkerAndEntries compares it; 6 runs UpdatePendingState) */
};
static_assert(offsetof(CFerryShip, searchIndexA8) == 0xA8, "searchIndexA8");
static_assert(offsetof(CFerryShip, entries) == 0xB0, "entries");
static_assert(offsetof(CFerryShip, pendingState) == 0xCC, "pendingState");
static_assert(offsetof(CFerryShip, lastKindByte) == 0xD0, "lastKindByte");

}

/* the hook entry (thiscall; ret 0) */
game::simulation::DrawRecord *CC_THISCALL S4R_CFerryShip_StepAndDraw(game::simulation::CFerryShip *self);
uint32_t CC_THISCALL S4R_CFerryShip_TypeId(game::simulation::CFerryShip *self);
void CC_THISCALL S4R_CFerryShip_BaseDestructor(game::simulation::CFerryShip *self);
void CC_THISCALL S4R_CFerryShip_CompactEntries(game::simulation::CFerryShip *self); /* 0x466C70 (thiscall, ret 0) */
game::simulation::CFerryShip *CC_THISCALL S4R_CFerryShip_DeletingDestructor(game::simulation::CFerryShip *self, uint32_t flags);
uint32_t CC_THISCALL S4R_CFerryShip_MarkEntry(game::simulation::CFerryShip *self, uint32_t key);
void CC_THISCALL S4R_CFerryShip_NotifyUnflagged(game::simulation::CFerryShip *self, uint32_t id);
void CC_THISCALL S4R_CFerryShip_ReportFlaggedEntries(game::simulation::CFerryShip *self, void *target);
int32_t CC_THISCALL S4R_CFerryShip_SearchNeighbourCells(game::simulation::CFerryShip *self, int32_t *outX, int32_t *outY);
uint32_t CC_THISCALL S4R_CFerryShip_PickNearbyCell(game::simulation::CFerryShip *self, uint32_t unused, uint32_t id);
uint32_t CC_STDCALL S4R_CFerryShip_FindPathToFreeNeighbourCell(uint32_t id, int32_t *x, int32_t *y); /* 0x465C90 (stdcall, ret 0xC) */
void CC_THISCALL S4R_CFerryShip_ProcessEntries(game::simulation::CFerryShip *self); /* 0x4659C0 (thiscall, ret 0) */
void CC_THISCALL S4R_CFerryShip_ApplyEntries(game::simulation::CFerryShip *self); /* 0x465680 (thiscall, ret 0; slot 4) */
void CC_THISCALL S4R_CFerryShip_StepWalkerAndEntries(game::simulation::CFerryShip *self); /* 0x4653E0 (thiscall, ret 0; slot 36) */
void CC_THISCALL S4R_CFerryShip_EraseEntry(game::simulation::CFerryShip *self, uint32_t key); /* 0x465820 (thiscall, ret 4; slot 31) */
void CC_THISCALL S4R_CFerryShip_ReportSubkindCounts(game::simulation::CFerryShip *self, uint32_t flag); /* 0x466500 (thiscall, ret 4; slot 37) */

void CC_THISCALL S4R_CFerryShip_Dump(game::simulation::CFerryShip *self, void *stream); /* 0x465110 (thiscall, ret 4) */
bool CC_THISCALL S4R_CFerryShip_UpdatePendingState(game::simulation::CFerryShip *self); /* 0x466100 (thiscall, ret 0) */
bool CC_THISCALL S4R_CFerryShip_ReleaseUnmarkedEntries(game::simulation::CFerryShip *self); /* 0x466140 (thiscall, ret 0) */
bool CC_THISCALL S4R_CFerryShip_AddFlaggedEntry(game::simulation::CFerryShip *self, uint32_t id); /* 0x466E30 (thiscall, ret 4) */
bool CC_THISCALL S4R_CFerryShip_KindCheck(game::simulation::CFerryShip *self, uint32_t kind, int32_t *x, int32_t *y); /* 0x465E30 (thiscall, ret 0xC) */
bool CC_THISCALL S4R_CFerryShip_ObjectCheck(game::simulation::CFerryShip *self, uint32_t id, int32_t cellA, int32_t cellB); /* 0x465B50 (thiscall, ret 0xC) */
int32_t CC_THISCALL S4R_CFerryShip_TryTakeObject(game::simulation::CFerryShip *self, uint32_t id); /* 0x466840 (thiscall, ret 4) */


game::simulation::CFerryShip *CC_THISCALL S4R_CFerryShip_Construct(game::simulation::CFerryShip *self, int32_t x, uint32_t y,
                                                                   uint32_t player, uint32_t id, uint32_t type, uint32_t heading,
                                                                   uint32_t finished); /* 0x464E40 (thiscall, ret 0x1C) */
bool CC_THISCALL S4R_CFerryShip_HasEntryWithKey(game::simulation::CFerryShip *self, uint32_t key); /* 0x466D10 (thiscall, ret 4) */
void CC_THISCALL S4R_CFerryShip_RemoveEntryMatching(game::simulation::CFerryShip *self, const game::simulation::FerryEntry *pattern); /* 0x466D70 (thiscall, ret 4) */
game::simulation::CFerryShip *CC_THISCALL S4R_CFerryShip_ConstructForLoad(game::simulation::CFerryShip *self, void *stream); /* 0x464F50 (thiscall, ret 4) */

#endif
