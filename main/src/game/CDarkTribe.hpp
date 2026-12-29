/* game/CDarkTribe.hpp - the dark tribe object (RTTI ".?AVCDarkTribe@@", vtable 0x005D69E0). It is the fixed global object at 0x0077986C;
 * only its base-part vptr store is rebuilt here, and the vtable slots 0, 1, 2, 3, 4, 5, 6 and 7 (0x48F0C0, 0x48F1F0, 0x48F2D0,
 * 0x48F330, 0x48F640, 0x48F840, 0x48EE30, 0x48F9A0). */
#ifndef S4R_CDARKTRIBE_HPP
#define S4R_CDARKTRIBE_HPP

#include "msvc6.h"
#include "WrapperTrace.hpp"
#include "game/objects/ObjectBase.hpp"

class CDarkTribe {
public:
    static inline const uint32_t kVtable = 0x005D69E0u; /* stored at +0x00 of the object */
    /* the global object, its vptr only */
    static uint32_t &Object() { static uint32_t vptr{}; return vptr; }

    /* 0x0048FB20 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
    static void SetVtableOnly();

    /* 0x0048F0C0 (thiscall, one argument: the id; ret 4; vtable slot 0). The original never reads ecx, so it is static: the
       thunk passes the object and this does not use it. The building of the player of the id's object (kind 8, type 0x31),
       when the search of 0x48EE70 finds a building with bit 0x02000000 for that player: a tile record of the two buildings
       (CellOfPoint4C, then the record word of the cell) must match; then the object index that 0x42F630 gives (above 0) gets
       the id through 0x454700 and the event through its vtable slot 20. Returns -1, 0, or that index (see CDarkTribe.cpp). */
    __attribute__((noinline)) static int32_t Slot0(uint32_t id);

    /* 0x0048F1F0 (thiscall, two arguments: the id and a flag; ret 8; vtable slot 1). For a settler of kind 1 at the id: the
       building that Slot6 gives for its player, then an event to the settler (0x454700, then slot 20); or, with no building,
       its goal (GoalTable::SendOwnGoal) and 0. Returns -1 for no settler, else 0 or 1 (see CDarkTribe.cpp). */
    __attribute__((noinline)) int32_t Slot1(uint32_t id, uint32_t flag);

    /* 0x0048F2D0 (thiscall, one argument: the id; ret 4; vtable slot 2): the slaved-settler branch of the id; returns eax as
       the original leaves it on each path (see CDarkTribe.cpp) */
    __attribute__((noinline)) uint32_t Slot2(uint32_t id);

    /* 0x0048F330 (thiscall, three arguments a, b and flag; ret 0xC; vtable slot 3): walks 7 (flag low byte nonzero) or 1
       (zero) offset pairs from 0x66E6ED (4-byte stride, dx at -1, dy at 0). Pairs 2 to 6 (not the 7th, at 0x66E705) are
       skipped when the new seed of the shared game random ([0xA32A04]+0x4C) masked with 0xFFFF0000 is below 0x40000000.
       A pair x = a + dx, y = b + dy is used when the cell's flag byte (0x681CF0, index y * width + x) has bit 4 clear, its
       kind (byte +1 of the 4-byte cell at 0x6829A0) has no bit 0x10 in the table at 0x681CF8, and its high nibble is not
       0x20. Each used pair calls 0x48F500 and then 0x48F410 with (x, y, 1, 0). Returns 0 (eax is 0 at the ret). */
    __attribute__((noinline)) uint32_t Slot3(uint32_t a, uint32_t b, uint32_t flag);

    /* 0x0048F640 (thiscall, three arguments; ret 0xC; vtable slot 4): 0x48F500 then 0x48F410 with the arguments; returns the
       eax of 0x48F410 */
    __attribute__((noinline)) uint32_t Slot4(uint32_t a, uint32_t b, uint32_t c);

    /* 0x0048EE30 (thiscall, one argument: the id; ret 4; vtable slot 6): the building of the cell lookup when its field14
       has bit 0x02000000, else null */
    __attribute__((noinline)) game::simulation::ObjectBase *Slot6(uint32_t id);

    /* 0x0048F840 (thiscall, three arguments: the player, x and y; ret 0xC; vtable slot 5): false when (x, y) is within 0x10
       cells of the map edge (the bounds use the map width for both), or when a building of a race-3 player (CPlayerInfo
       race) with bit 0x03000000 lies nearer than 0x28 cells (the player itself) or 0x3C cells (the others) in the building
       lists of kind 0x32 or 0x33; true otherwise. See CDarkTribe.cpp. */
    __attribute__((noinline)) bool Slot5(uint32_t player, uint32_t x, uint32_t y);

    /* 0x0048F9A0 (thiscall, two arguments: the cell and a flag byte; ret 8; vtable slot 7). The original never reads ecx, so
       it is static: the thunk passes the object and this does not use it. Walks the six neighbour cells of the cell. */
    static bool Slot7(uint32_t cell, uint8_t flag);

    /* 0x0048EED0 (stdcall, one argument: the id; ret 4; static): the id of the best building candidate near the object of the id
       (see CDarkTribe.cpp), 0 when none */
    static int32_t SearchNearestId(uint32_t id);

    /* 0x00410740 (stdcall, five arguments: x, y, kind, &foundX, &foundY; ret 0x14; static): the ring search of the kind's offsets (see
       CDarkTribe.cpp). Writes the found cell to foundX and foundY and returns the object id; 0 when no cell fits */
    static uint32_t SearchRing(int32_t x, int32_t y, uint32_t kind, int32_t *foundX, int32_t *foundY);

    /* 0x0048F020 (stdcall, two arguments: the settler id and the building id; ret 8; static, reads no ecx; not virtual): the
       building's role gets 0x42E610 (its counter at +0x18C goes up), then the settler gets the event {0x5C2524, 1, 0, building id,
       0, 0} through its vtable slot 20. Returns the eax of that call (see CDarkTribe.cpp) */
    static uint32_t SettlerTakesBuilding(uint32_t settlerId, uint32_t buildingId);

    /* 0x0048F670 (thiscall on no object, so static: four arguments the id, x, y and flag; ret 0x10): for a deco object of the id,
       the deco table's cell mark or the event sender's event, then the cell's bit 0x04 and the engine's SetDarkLand (see CDarkTribe.cpp).
       No result: the callers do not read the eax of its exits */
    static void SetDarkLandFromDeco(uint32_t id, uint32_t x, uint32_t y, uint32_t flag);

    /* 0x0048F500 (thiscall, four arguments x, y, flag and extra; ret 0x10; not virtual): sets or clears bit 0x04 of the cell's
       flag byte (0 when the flag's low byte is 0), tells the engine (SetDarkLand) and then does the cell's update; returns the
       eax of the last step (see CDarkTribe.cpp; on the early exit it is (x & ~0xFF) | the old flag byte) */
    uint32_t SetDarkLandCell(uint32_t x, uint32_t y, uint32_t flag, uint32_t extra);

    /* 0x0048F410 (thiscall, four arguments x, y, flag and extra; ret 0x10; not virtual): for the six ring neighbours (x', y') of
       (x, y) whose bit 0x04 differs from the flag, and for each of their six neighbours, the walk of SetDarkLandCell; returns
       the eax of the last step (see CDarkTribe.cpp) */
    uint32_t DarkLandRing(uint32_t x, uint32_t y, uint32_t flag, uint32_t extra);

    /* 0x0048F770 (thiscall, three arguments x, y and flag; ret 0xC). The object (ecx) is passed on to the recursive call and never
       read, so the member is static. Sets the cell's bit 0x04 for a nonzero flag byte (else clears it) and tells the engine
       (SetDarkLand) when the bit changed; then each of the six ring neighbours (0x66E6F0 table) inside the map, without bit 0x40 and
       with the bit different from the flag, gets the same call. Nothing in the executable calls it except itself (dead code of the
       original); the port is checked by reading the listing only. */
    static void SpreadDarkLand(uint32_t x, uint32_t y, uint32_t flag);

    /* The vtable slots that the callers reach through game::GoalFinder::Current() (the static object at 0x0077986C, every
       slot has one body: vtcmp.py). One wrapper each (WrapperTrace.hpp): the vtable slot of the same number is called when
       S4R_WRAPPER_VIRTUAL is set for the wrapper; otherwise the member above is called. */
    int32_t CallSlot0(uint32_t id)
    {
        S4R_COUNT_WRAPPER(CDarkTribe_Slot0);
        if (S4R_WRAPPER_VIRTUAL(CDarkTribe_Slot0))
            return reinterpret_cast<int32_t (CC_THISCALL *)(void *, uint32_t)>(VFUNC(this, 0))(this, id);
        return Slot0(id);
    }
    int32_t CallSlot1(uint32_t id, uint32_t flag)
    {
        S4R_COUNT_WRAPPER(CDarkTribe_Slot1);
        if (S4R_WRAPPER_VIRTUAL(CDarkTribe_Slot1))
            return reinterpret_cast<int32_t (CC_THISCALL *)(void *, uint32_t, uint32_t)>(VFUNC(this, 1))(this, id, flag);
        return Slot1(id, flag);
    }
    uint32_t CallSlot2(uint32_t id)
    {
        S4R_COUNT_WRAPPER(CDarkTribe_Slot2);
        if (S4R_WRAPPER_VIRTUAL(CDarkTribe_Slot2))
            return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, uint32_t)>(VFUNC(this, 2))(this, id);
        return Slot2(id);
    }
    uint32_t CallSlot3(uint32_t a, uint32_t b, uint32_t flag)
    {
        S4R_COUNT_WRAPPER(CDarkTribe_Slot3);
        if (S4R_WRAPPER_VIRTUAL(CDarkTribe_Slot3))
            return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t)>(VFUNC(this, 3))(this, a, b, flag);
        return Slot3(a, b, flag);
    }
    uint32_t CallSlot4(uint32_t a, uint32_t b, uint32_t c)
    {
        S4R_COUNT_WRAPPER(CDarkTribe_Slot4);
        if (S4R_WRAPPER_VIRTUAL(CDarkTribe_Slot4))
            return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t)>(VFUNC(this, 4))(this, a, b, c);
        return Slot4(a, b, c);
    }
    bool CallSlot5(uint32_t player, uint32_t x, uint32_t y)
    {
        S4R_COUNT_WRAPPER(CDarkTribe_Slot5);
        if (S4R_WRAPPER_VIRTUAL(CDarkTribe_Slot5))
            return reinterpret_cast<bool (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t)>(VFUNC(this, 5))(this, player, x, y);
        return Slot5(player, x, y);
    }
    game::simulation::ObjectBase *CallSlot6(uint32_t id)
    {
        S4R_COUNT_WRAPPER(CDarkTribe_Slot6);
        if (S4R_WRAPPER_VIRTUAL(CDarkTribe_Slot6))
            return reinterpret_cast<game::simulation::ObjectBase *(CC_THISCALL *)(void *, uint32_t)>(VFUNC(this, 6))(this, id);
        return Slot6(id);
    }
};

/* hook thunks: CDarkTribe::SetVtableOnly (0x0048FB20), and the vtable slots 0, 1, 2, 3, 4, 5, 6 and 7 */
void CC_CDECL S4R_CDarkTribe_SetVtableOnly();
int32_t CC_THISCALL S4R_CDarkTribe_Slot0(CDarkTribe *self, uint32_t id); /* 0x0048F0C0 */
int32_t CC_THISCALL S4R_CDarkTribe_Slot1(CDarkTribe *self, uint32_t id, uint32_t flag); /* 0x0048F1F0 */
uint32_t CC_THISCALL S4R_CDarkTribe_Slot2(CDarkTribe *self, uint32_t id); /* 0x0048F2D0 */
uint32_t CC_THISCALL S4R_CDarkTribe_Slot3(CDarkTribe *self, uint32_t a, uint32_t b, uint32_t flag); /* 0x0048F330 */
uint32_t CC_THISCALL S4R_CDarkTribe_Slot4(CDarkTribe *self, uint32_t a, uint32_t b, uint32_t c); /* 0x0048F640 */
bool CC_THISCALL S4R_CDarkTribe_Slot5(CDarkTribe *self, uint32_t player, uint32_t x, uint32_t y); /* 0x0048F840 */
game::simulation::ObjectBase *CC_THISCALL S4R_CDarkTribe_Slot6(CDarkTribe *self, uint32_t id); /* 0x0048EE30 */
bool CC_THISCALL S4R_CDarkTribe_Slot7(CDarkTribe *self, uint32_t cell, uint8_t flag); /* 0x0048F9A0 */
int32_t CC_STDCALL S4R_CDarkTribe_SearchNearestId(uint32_t id); /* 0x0048EED0 (stdcall, ret 4) */
uint32_t CC_STDCALL S4R_CDarkTribe_SearchRing(int32_t x, int32_t y, uint32_t kind, int32_t *foundX, int32_t *foundY); /* 0x00410740 (stdcall, ret 0x14) */
uint32_t CC_STDCALL S4R_CDarkTribe_SettlerTakesBuilding(uint32_t settlerId, uint32_t buildingId); /* 0x0048F020 (stdcall, ret 8) */
uint32_t CC_THISCALL S4R_CDarkTribe_DarkLandRing(CDarkTribe *self, uint32_t x, uint32_t y, uint32_t flag, uint32_t extra); /* 0x0048F410 (ret 0x10) */
uint32_t CC_THISCALL S4R_CDarkTribe_SetDarkLandCell(CDarkTribe *self, uint32_t x, uint32_t y, uint32_t flag, uint32_t extra); /* 0x0048F500 (ret 0x10) */
void CC_THISCALL S4R_CDarkTribe_SpreadDarkLand(CDarkTribe *self, uint32_t x, uint32_t y, uint32_t flag); /* 0x0048F770 (ret 0xC) */
void CC_THISCALL S4R_CDarkTribe_SetDarkLandFromDeco(CDarkTribe *self, uint32_t id, uint32_t x, uint32_t y, uint32_t flag); /* 0x0048F670 (ret 0x10) */
int32_t CC_STDCALL S4R_CDarkTribe_FirstObjectOfKind32Or33(uint32_t id); /* 0x0048EE00 (stdcall, ret 4) */
bool CC_STDCALL S4R_CDarkTribe_BuildingWithBit25OfPlayer(uint32_t player, game::simulation::ObjectBase **building, uint32_t *value); /* 0x0048EE70 (stdcall, ret 0xC) */

#endif
