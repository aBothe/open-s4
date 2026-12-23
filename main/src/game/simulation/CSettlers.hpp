/* game/simulation/CSettlers.hpp - the settler manager at 0x72C450 (CSettlers is our name: no RTTI class; a guess from its contents). Its first
   member is the settlers' block pool (the same util::BlockPool as the animals', piles', buildings' and deco objects'); then come
   three tables of 9 x 67 dwords (the savegame writes them after the settler list, chunk 0xA1). The object is not constructed by
   the rebuild (it lives at its fixed address), so sizeof(CSettlers) is only a lower bound of the original's size. */
#ifndef S4R_CSETTLERS_HPP
#define S4R_CSETTLERS_HPP

#include "s4.h"
#include "msvc6.h"
#include "util/BlockPool.hpp"

namespace game::simulation {

class CSettlers {
public:
    static CSettlers &Instance() { return GAME_VAR(CSettlers, 0x0072C450); } /* the object at 0x72C450 */

    /* +0x00: the settlers' block pool (CSettler::AllocBlock / FreeBlock) */
    util::BlockPool pool;
    /* +0x18: the settler count of the lookup 0x4551D0 (AddSettler): raised by each add, the add is refused at 0x7FFF */
    uint16_t settlerCount;
    uint16_t word1A;                 /* +0x1A: not read by the rebuilt code */
    /* +0x1C, +0x988, +0x12F4: three tables of 9 rows x 67 columns (Lookup reads the first; the save writes all three) */
    uint32_t grids[3][9 * 67];

    /* 0x455660 (thiscall, three arguments: the settler's id, x, y; ret 0xC): searches the cells around (x, y) for a free cell with a
       record (the neighbour offset table 0x66E6ED..0x66F68D: pairs of signed bytes, x then y). In the first free cell the id is
       stored in the cell word table (0x681E08); the settler's position (+0x18) is set to the cell's packed value and the settler
       sends its own goal (GoalTable::SendOwnGoal). Returns true when a cell was found, false when none is free. */
    bool Report(int id, int x, int y);

    /* 0x455720 (thiscall, two arguments: a and b; ret 8): the dword of the first table at row a, column b (67 * a + b) */
    uint32_t Lookup(uint32_t a, uint32_t b) const { return grids[0][67 * a + b]; }

    /* 0x454AF0 (thiscall, no arguments; ret 0): zeroes the three grids (they lie back to back, so the three zeroings of the
       original are one memset), then calls virtual slot 5 (+0x14) of the CHJBMgr object at the global 0x629BCC with that object
       as ecx. */
    void ClearGrids();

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

    /* 0x455570 (thiscall, one stack argument: the object id; ret 4): the manager releases the object of the id. Its player (high
       nibble of +0x20) and type (+0x0C) decide the work: for a type below 0x43 and flags with low nibble 0, the eco sector of the
       object's cell (tile word table 0x681DFC, record of TileRecord) loses the object (flag 0x40) and gets AddToWord24 (unless the
       flags or the role's slot 18 say no); flags with a low nibble go to 0x4557C0 (not rebuilt). Then 0x4558A0 (not rebuilt) runs
       with the player and the type when the type is below 0x43. The counter settlerCount goes down, and the global at 0x629BC8
       becomes 0 when it equals the id. */
    void ReleaseById(unsigned id);

    /* 0x455370 (thiscall, six arguments; ret 0x18; still the original): the placement order of the big temple role */
    void PlaceOrder(int x, int y, int kind, int entryValue, int arg5, int arg6)
    {
        reinterpret_cast<void (CC_THISCALL *)(CSettlers *, int, int, int, int, int, int)>(0x00455370)(this, x, y, kind, entryValue, arg5, arg6);
    }
};

static_assert(offsetof(CSettlers, pool) == 0x00, "pool");
static_assert(offsetof(CSettlers, settlerCount) == 0x18, "settlerCount");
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
uint32_t CC_THISCALL S4R_CSettlers_ReleaseSettlerToBuilding(game::simulation::CSettlers *self, uint32_t buildingId, uint32_t settlerId); /* 0x455A90 (ret 8) */
void CC_THISCALL S4R_CSettlers_ReleaseById(game::simulation::CSettlers *self, unsigned id); /* 0x455570 (ret 4) */

#endif
