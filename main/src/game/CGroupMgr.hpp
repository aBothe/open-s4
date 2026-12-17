/* game/CGroupMgr.hpp - the group manager (RTTI CGroupMgr, vtable 0x5CC298). Only the two indexing slots are rebuilt here:
 * the table of 204-byte entries that starts at +0x68 and is indexed by 11 * a + b (a and b are the two stack arguments).
 * Slot 3 (0x474650) reads the dword at the entry's +0x68; slot 4 (0x474680) returns the address of the entry's +0x6C. */
#ifndef S4R_GAME_CGROUPMGR_HPP
#define S4R_GAME_CGROUPMGR_HPP

#include "msvc6.h"

class CGroupMgr {
public:
    /* the entry table index for (a, b): 11 * a + b */
    static uint32_t EntryIndex(uint32_t a, uint32_t b) { return 11u * a + b; }

    /* 0x474650 (vtable slot 3; thiscall, two stack arguments, ret 8): the dword at the entry's +0x68 */
    int32_t ValueAt68(uint32_t a, uint32_t b);

    /* 0x474680 (vtable slot 4; thiscall, two stack arguments, ret 8): the address of the entry's +0x6C */
    uint8_t *AddressAt6C(uint32_t a, uint32_t b);
};

int32_t CC_THISCALL S4R_CGroupMgr_ValueAt68(CGroupMgr *self, uint32_t a, uint32_t b);
uint8_t *CC_THISCALL S4R_CGroupMgr_AddressAt6C(CGroupMgr *self, uint32_t a, uint32_t b);

#endif
