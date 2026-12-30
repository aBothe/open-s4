/* game/simulation/CSettlers.hpp - the settler manager at 0x72C450 (CSettlers is our name: no RTTI class; a guess from its contents). Its first
   member is the settlers' block pool (the same util::BlockPool as the animals', piles', buildings' and deco objects'); then come
   three tables of 9 x 67 dwords (the savegame writes them after the settler list, chunk 0xA1). The object is not constructed by
   the rebuild (it lives at its fixed address), so sizeof(CSettlers) is only a lower bound of the original's size. */
#ifndef S4R_CSETTLERS_HPP
#define S4R_CSETTLERS_HPP

#include "s4.h"
#include "msvc6.h"
#include "io/stream/TextReader.hpp"
#include "util/BlockPool.hpp"

namespace io { class CMapFile; }
namespace game::roles { class ISettlerRole; }

namespace game::simulation {

class ObjectBase;

class CSettlers {
public:
    static CSettlers &Instance() { return s_instance; }
    static CSettlers s_instance; /* 0x72C450 in the exe; a variable of the rebuild now */

    /* the byte at an offset from the object, for code that indexes past a member as the original does */
    static uint8_t *ByteAt(uint32_t offset) { return reinterpret_cast<uint8_t *>(&s_instance) + offset; }

    /* +0x00: the settlers' block pool (CSettler::AllocBlock / FreeBlock) */
    util::BlockPool pool;
    /* +0x18: the settler count of the lookup 0x4551D0 (AddSettler): raised by each add, the add is refused at 0x7FFF */
    uint16_t settlerCount;
    /* +0x1A: the guard of LoadXml (0x456610 returns at once when this byte is 1). Only the constructor (stores 0) and LoadXml
       touch it; the sweep of .text found no store of 1, so the guard never trips in the original. */
    uint8_t settlerValuesLoadGuard;
    /* +0x1C, +0x988, +0x12F4: three tables of 9 rows x 67 columns (Lookup reads the first; the save writes all three) */
    uint32_t grids[3][9 * 67];

    /* 0x455660 (thiscall, three arguments: the settler's id, x, y; ret 0xC): searches the cells around (x, y) for a free cell with a
       record (the neighbour offset table 0x66E6ED..0x66F68D: pairs of signed bytes, x then y). In the first free cell the id is
       stored in the cell word table (0x681E08); the settler's position (+0x18) is set to the cell's packed value and the settler
       sends its own goal (GoalTable::SendOwnGoal). Returns true when a cell was found, false when none is free. */
    bool Report(int id, int x, int y);

    /* 0x455720 (thiscall, two arguments: a and b; ret 8): the dword of the first table at row a, column b (67 * a + b) */
    uint32_t Lookup(uint32_t a, uint32_t b) const { return grids[0][67 * a + b]; }

    /* 0x455CD0 (thiscall, two stack arguments: the vehicle's id and the settler class; ret 8; returns the settler's id or 0):
       the nearest settler of the class that the vehicle's owner has in the vehicle's eco sector and that has SettlerGoal set.
       The vehicle (kind 2 or 4) is the object of the id. The settler loses SettlerGoal, leaves the selection when the owner is
       the local player, and gets the event 0x18 with the vehicle's id. The name is a guess. */
    uint32_t TakeNearestForVehicle(uint32_t vehicleId, uint32_t settlerClass);

    /* 0x454A30 (thiscall, no arguments; ret 0; returns this): the constructor. The pool (blocks of 0x68, 0x20 per chunk), the count
       and the byte at +0x1A are zeroed; then the per-type byte table (0x72E0B4, 0x46 bytes) and the flag table (0x72E0FC, 0x46 bytes)
       and the role table (0x72E148, 0xF0A dwords) are zeroed; the records of the table at 0x5C9120 fill the two byte tables by their
       key; the three grids are zeroed last. No exception frame. */
    CSettlers *Construct();

    /* 0x454AF0 (thiscall, no arguments; ret 0): zeroes the three grids (they lie back to back, so the three zeroings of the
       original are one memset), then calls virtual slot 5 (+0x14) of the CHJBMgr object at the global 0x629BCC with that object
       as ecx. */
    void ClearGrids();

    /* 0x456610 (thiscall, no arguments; ret 0): loads GameData\settlerValues.xml into the settler type table (0x72E148) and the
       global tables after it. Written in CSettlers_LoadXml.cpp. */
    void LoadXml();

    /* 0x4551D0 (thiscall, five stack arguments: x, y, the player, the kind, the count; ret 0x14; returns the settler's id, or 0
       when the settler count has reached 0x7FFF): adds a settler of the kind at (x, y) for the player. The cell's owner (the low
       nibble of its tile record) decides whether a kind-1 settler gets a flee role object (CFleeRole::Construct, 0x2C bytes) or the
       role comes from CreateRole. Then the id is allocated, the settler (CSettler::CreateAndPlace, 0x68 bytes) is placed, the
       census is updated (PlaceSettler, CountSettler), and with count > 0 the AI gets event 0x14 (CAIMain slot 11). Written in
       CSettlers_Add.cpp; the role object is freed when the settler did not take it. */
    uint32_t AddSettler(unsigned x, unsigned y, unsigned player, unsigned kind, int count);

    /* 0x455860 (thiscall, two stack arguments; ret 8): the count of (player, kind) at +0x988 (index kind + player * 0x43), then
       the statistics object (0x795938) counts the same event (CStatistic::CountEvent, 0x4B9020). Called from 0x4551D0 and others. */
    void CountSettler(int player, int kind);

    /* 0x455740 (thiscall, the settler as the stack argument; ret 4): the settler's flags (bit 30 set, bit 6 cleared), the second
       count of its (kind, word) index at +0x12F4, the id list at +0x1C (the old id goes to the settler's word at +0x2A), and the
       old object's word at +0x28 when it is a kind-1 object. Bug of the original kept, see BUGS.md (row 137). */
    void PlaceSettler(void *settler);

    /* 0x455E70 (stdcall, the player and the settler index as stack arguments; ret 8; returns the role object or null): the role
       object of the settler index of the player (CSettlers_Role.cpp). */
    static void *CreateRole(int player, int index);

    /* 0x455A90 (thiscall in the original, but the manager (ecx = 0x72C450) is never read: a static here; two stack arguments:
       the building id and the settler id; ret 8; returns eax, which is the result of the settler's virtual slot 20). The settler
       (the object of the id, a settler of kind 1; a null object is read anyway, as the original does) loses the flag 0x2000; when
       its owner is the local player the id leaves the selection (CInputProcessor::RemoveId); the settler releases its id in the
       manager (ObjectBase::ReleaseIdInManager); 0x454700 (not rebuilt) gives the settler the building id; then the settler gets
       the CEntityEvent {0x5C2524, event 1, type 0, data0 = building id, 0, 0} through its vtable slot 20. No EH catch (the frame
       only unwinds). */
    static uint32_t ReleaseSettlerToBuilding(uint32_t buildingId, uint32_t settlerId);

    /* 0x455B50 (thiscall with the manager's ecx never read: static; two stack arguments: the building id and the settler class;
       ret 8; returns the settler's id, or 0 when a check fails). The name is a guess. The building's AI record (+0x10) names the
       settler (pairedId); the settler must be a kind-1 object of the class with bit 25 and SettlerGoal set, not Held, on the same
       player and in the same sector as the building's cell. Then it is released to the building, see CSettlers.cpp. */
    static uint32_t ReleasePairedSettler(uint32_t buildingId, int32_t settlerClass);

    /* 0x4558E0 (thiscall, three stack arguments: the owner id, then a and b; ret 0xC; returns the id of the settler taken, or 0).
       The name is a guess. The nearest settler of the owner's player and sector in the chain Lookup(player, a) that has SettlerGoal
       and is nearer than b is released to the owner, see CSettlers.cpp. */
    uint32_t TakeNearestSettler(uint32_t ownerId, uint32_t a, uint32_t b);

    /* 0x455420 (thiscall, three stack arguments: x, y, the player; ret 0xC; returns the new settler's id, or 0 when the count has
       reached 0x7FFF). The name is a guess. The factory of a DOOR settler (its role object is a CDoorRole, 0x2C bytes), see
       CSettlers_Add.cpp. */
    uint32_t CreateDoorSettler(unsigned x, unsigned y, unsigned player);

    /* 0x455570 (thiscall, one stack argument: the object id; ret 4): the manager releases the object of the id. Its player (high
       nibble of +0x20) and type (+0x0C) decide the work: for a type below 0x43 and flags with low nibble 0, the eco sector of the
       object's cell (tile word table 0x681DFC, record of TileRecord) loses the object (flag 0x40) and gets AddToWord24 (unless the
       flags or the role's slot 18 say no); flags with a low nibble go to 0x4557C0 (not rebuilt). Then 0x4558A0 (not rebuilt) runs
       with the player and the type when the type is below 0x43. The counter settlerCount goes down, and the global at 0x629BC8
       becomes 0 when it equals the id. */
    void ReleaseById(unsigned id);

    /* 0x455370 (thiscall, six stack arguments: x, y, the player, the kind, left (the number still to place) and addCount (the
       count given to AddSettler); ret 0x18; returns left at the end, which the caller 0x47FC02 returns on): the placement order of
       the big temple role. Walks the 20000 neighbour offsets from 0x66E6ED (4-byte stride, dx at -1, dy at 0) around (x, y). A cell
       inside the square map (both coordinates unsigned below the width at 0x6829A8) with no id in the cell word table (0x681E08)
       and no bit 0x39 in its flag byte (0x681CF0) gets a settler from AddSettler(x, y, player, kind, addCount); each success takes
       one from left. The walk stops at left 0 or at the table end 0x681F6D. */
    uint32_t PlaceOrder(int x, int y, int player, int kind, int left, int addCount);

    /* 0x4558A0 (thiscall, two stack arguments: the player and the kind; ret 8; no value read by the callers): the count of
       (player, kind) at grids[1] (index kind + player * 67) goes down when it is above zero, then the statistics object (0x795938)
       takes the same event back through CStatistic::UncountEvent (0x4B90B0; the kind's class is a switch). */
    void UncountSettler(unsigned player, unsigned kind);

    /* 0x4557C0 (thiscall, one stack argument: the object; ret 4; no value read by the callers): the object's flags lose bits 6 and
       30; grids[2] (index type + player * 67) goes down when above zero; then the object's two list words (+0x28 and +0x2A, the
       neighbour ids) are handed over: a word +0x28 of zero writes the +0x2A word into grids[0] at the index, else into the
       +0x2A word of the neighbour object with the id +0x28 (a null neighbour is written at address 0x2A, as the original does).
       A nonzero +0x2A word writes the +0x28 word into the +0x28 word of the neighbour with the id +0x2A (a null neighbour at
       address 0x28). Both words of the object end at zero. */
    void UnlinkFromGrid(game::simulation::ObjectBase *obj);

    /* 0x457F10 (stdcall, three stack arguments: the x and the y pointers (read, then written on success) and the sector; ret 0xC;
       returns bool): searches the neighbour offsets (the count is the word at 0x66E5FA, inclusive) around (*x, *y) for a cell inside
       the map with no id in 0x681E08, no bit 0x21 in its flag byte, and an owner word (0x9A4124) whose record (20 bytes at 0x9040FC)
       has the sector in its high word. On success *x and *y get that cell. No `this`: ecx is overwritten before it is read. */
    static bool FindSettlerCell(int *x, int *y, int sector);

    /* 0x454DD0 (thiscall, one stack argument: the chunk file; ret 4): loads the settlers of a save (chunk 0xA1, the text that
       SaveGameWriter::SaveSettlers writes): the grids are cleared, then the settlers (each loses its Selected flag and is
       counted) and the three grids are read. A stream failure is traced ("output defect") and ends the reading. */
    void Load(io::CMapFile &file);

    /* 0x4563B0 (cdecl, two arguments: the stream and the role kind; plain ret; SettlerMgr.cpp): reads a settler role of the
       kind from the stream through the persistence registry and casts it to the kind's class (a failed cast throws). An
       unknown kind reports "Can't load settler role %d" and returns null. */
    static game::roles::ISettlerRole *LoadRole(io::stream::TextReader &stream, int kind);
};

static_assert(offsetof(CSettlers, pool) == 0x00, "pool");
static_assert(offsetof(CSettlers, settlerCount) == 0x18, "settlerCount");
static_assert(offsetof(CSettlers, settlerValuesLoadGuard) == 0x1A, "settlerValuesLoadGuard");
static_assert(offsetof(CSettlers, grids) == 0x1C, "grids");
static_assert(sizeof(CSettlers) == 0x1C + 3 * 9 * 67 * 4, "three grids of 9 x 67 dwords");

}

/* the hook entries (thiscall) */
bool CC_THISCALL S4R_CSettlers_Report(game::simulation::CSettlers *self, int id, int x, int y);
CC_THISCALL uint32_t S4R_CSettlers_Lookup(game::simulation::CSettlers *self, unsigned a, unsigned b);
uint32_t CC_THISCALL S4R_CSettlers_AddSettler(game::simulation::CSettlers *self, unsigned x, unsigned y, unsigned player, unsigned kind, int count);
void CC_THISCALL S4R_CSettlers_CountSettler(game::simulation::CSettlers *self, int player, int kind);
void CC_THISCALL S4R_CSettlers_PlaceSettler(game::simulation::CSettlers *self, void *settler);
void *CC_STDCALL S4R_CSettlers_CreateRole(int player, int index);
void CC_THISCALL S4R_CSettlers_ClearGrids(game::simulation::CSettlers *self); /* 0x454AF0 (ret 0) */
void CC_THISCALL S4R_CSettlers_LoadXml(game::simulation::CSettlers *self); /* 0x456610 (ret 0) */
game::simulation::CSettlers *CC_THISCALL S4R_CSettlers_Construct(game::simulation::CSettlers *self); /* 0x454A30 (ret 0; returns self) */
uint32_t CC_THISCALL S4R_CSettlers_ReleaseSettlerToBuilding(game::simulation::CSettlers *self, uint32_t buildingId, uint32_t settlerId); /* 0x455A90 (ret 8) */
uint32_t CC_THISCALL S4R_CSettlers_ReleasePairedSettler(game::simulation::CSettlers *self, uint32_t buildingId, int32_t settlerClass); /* 0x455B50 (ret 8) */
uint32_t CC_THISCALL S4R_CSettlers_TakeNearestSettler(game::simulation::CSettlers *self, uint32_t ownerId, uint32_t a, uint32_t b); /* 0x4558E0 (ret 0xC) */
uint32_t CC_THISCALL S4R_CSettlers_CreateDoorSettler(game::simulation::CSettlers *self, unsigned x, unsigned y, unsigned player); /* 0x455420 (ret 0xC) */
void CC_THISCALL S4R_CSettlers_ReleaseById(game::simulation::CSettlers *self, unsigned id); /* 0x455570 (ret 4) */
uint32_t CC_THISCALL S4R_CSettlers_PlaceOrder(game::simulation::CSettlers *self, int x, int y, int player, int kind, int left, int addCount); /* 0x455370 (ret 0x18) */
void CC_THISCALL S4R_CSettlers_UncountSettler(game::simulation::CSettlers *self, unsigned player, unsigned kind); /* 0x4558A0 (ret 8) */
void CC_THISCALL S4R_CSettlers_UnlinkFromGrid(game::simulation::CSettlers *self, game::simulation::ObjectBase *obj); /* 0x4557C0 (ret 4) */
bool CC_STDCALL S4R_CSettlers_FindSettlerCell(int *x, int *y, int sector); /* 0x457F10 (ret 0xC) */

uint32_t CC_THISCALL S4R_CSettlers_TakeNearestForVehicle(game::simulation::CSettlers *self, uint32_t vehicleId, uint32_t settlerClass); /* 0x455CD0 (ret 8) */

void CC_THISCALL S4R_CSettlers_Load(game::simulation::CSettlers *self, io::CMapFile *file); /* 0x454DD0 (ret 4) */
game::roles::ISettlerRole *CC_CDECL S4R_CSettlers_LoadRole(io::stream::TextReader *stream, int kind); /* 0x4563B0 (plain ret) */

#endif
