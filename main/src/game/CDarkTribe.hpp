/* game/CDarkTribe.hpp - the dark tribe object (RTTI ".?AVCDarkTribe@@", vtable 0x005D69E0). It is the fixed global object at 0x0077986C;
 * only its base-part vptr store is rebuilt here, and the vtable slots 2, 3, 4, 5, 6 and 7 (0x48F2D0, 0x48F330, 0x48F640,
 * 0x48F840, 0x48EE30, 0x48F9A0). */
#ifndef S4R_CDARKTRIBE_HPP
#define S4R_CDARKTRIBE_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"

class CDarkTribe {
public:
    static const uint32_t kVtable = 0x005D69E0; /* stored at +0x00 of the object */
    static const uint32_t kInstance = 0x0077986C; /* the global object */

    /* 0x0048FB20 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
    static void SetVtableOnly();

    /* 0x0048F2D0 (thiscall, one argument: the id; ret 4; vtable slot 2): the slaved-settler branch of the id; returns eax as
       the original leaves it on each path (see CDarkTribe.cpp) */
    uint32_t Slot2(uint32_t id);

    /* 0x0048F330 (thiscall, three arguments a, b and flag; ret 0xC; vtable slot 3): walks 7 (flag low byte nonzero) or 1
       (zero) offset pairs from 0x66E6ED (4-byte stride, dx at -1, dy at 0). Pairs 2 to 6 (not the 7th, at 0x66E705) are
       skipped when the new seed of the shared game random ([0xA32A04]+0x4C) masked with 0xFFFF0000 is below 0x40000000.
       A pair x = a + dx, y = b + dy is used when the cell's flag byte (0x681CF0, index y * width + x) has bit 4 clear, its
       kind (byte +1 of the 4-byte cell at 0x6829A0) has no bit 0x10 in the table at 0x681CF8, and its high nibble is not
       0x20. Each used pair calls 0x48F500 and then 0x48F410 with (x, y, 1, 0). Returns 0 (eax is 0 at the ret). */
    uint32_t Slot3(uint32_t a, uint32_t b, uint32_t flag);

    /* 0x0048F640 (thiscall, three arguments; ret 0xC; vtable slot 4): 0x48F500 then 0x48F410 with the arguments; returns the
       eax of 0x48F410 */
    uint32_t Slot4(uint32_t a, uint32_t b, uint32_t c);

    /* 0x0048EE30 (thiscall, one argument: the id; ret 4; vtable slot 6): the building of the cell lookup when its field14
       has bit 0x02000000, else null */
    game::simulation::ObjectBase *Slot6(uint32_t id);

    /* 0x0048F840 (thiscall, three arguments: the player, x and y; ret 0xC; vtable slot 5): false when (x, y) is within 0x10
       cells of the map edge (the bounds use the map width for both), or when a building of a race-3 player (CPlayerInfo
       race) with bit 0x03000000 lies nearer than 0x28 cells (the player itself) or 0x3C cells (the others) in the building
       lists of kind 0x32 or 0x33; true otherwise. See CDarkTribe.cpp. */
    bool Slot5(uint32_t player, uint32_t x, uint32_t y);

    /* 0x0048F9A0 (thiscall, two arguments: the cell and a flag byte; ret 8; vtable slot 7). The original never reads ecx, so
       it is static: the thunk passes the object and this does not use it. Walks the six neighbour cells of the cell. */
    static bool Slot7(uint32_t cell, uint8_t flag);
};

/* hook thunks: CDarkTribe::SetVtableOnly (0x0048FB20), and the vtable slots 2, 3, 4, 5, 6 and 7 */
void CC_CDECL S4R_CDarkTribe_SetVtableOnly();
uint32_t CC_THISCALL S4R_CDarkTribe_Slot2(CDarkTribe *self, uint32_t id); /* 0x0048F2D0 */
uint32_t CC_THISCALL S4R_CDarkTribe_Slot3(CDarkTribe *self, uint32_t a, uint32_t b, uint32_t flag); /* 0x0048F330 */
uint32_t CC_THISCALL S4R_CDarkTribe_Slot4(CDarkTribe *self, uint32_t a, uint32_t b, uint32_t c); /* 0x0048F640 */
bool CC_THISCALL S4R_CDarkTribe_Slot5(CDarkTribe *self, uint32_t player, uint32_t x, uint32_t y); /* 0x0048F840 */
game::simulation::ObjectBase *CC_THISCALL S4R_CDarkTribe_Slot6(CDarkTribe *self, uint32_t id); /* 0x0048EE30 */
bool CC_THISCALL S4R_CDarkTribe_Slot7(CDarkTribe *self, uint32_t cell, uint8_t flag); /* 0x0048F9A0 */

#endif
