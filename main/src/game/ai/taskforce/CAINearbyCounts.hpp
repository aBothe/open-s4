/* game/ai/taskforce/CAINearbyCounts.hpp - CAINearbyCounts (no RTTI, the name is a guess): the six counts of the objects around a
   position that 0x51D380 fills (it writes all six dwords, +0x00..+0x14). TimedRetarget (0x516DD0) fills one per member and passes
   it to the priests' slot 12, whose four rolls (0x516F40, 0x5171B0, 0x517380, 0x517580) read +0x0C, +0x10 and +0x14. What each
   count stands for is at the fields. Namespace game::ai::taskforce. */
#ifndef S4R_CAINEARBYCOUNTS_HPP
#define S4R_CAINEARBYCOUNTS_HPP

#include "msvc6.h"

namespace game::ai::taskforce {

/* 0x51D380 counts the objects in the cell lists whose low nibble of +0x14 is 2 to 5, three times in pairs: those with nibble 3
   (what that nibble stands for is not known), and all of them. */
struct CAINearbyCounts {
    int32_t ownNibble3;    /* +0x00: of the player that was asked for */
    int32_t own;           /* +0x04 */
    int32_t alliedNibble3; /* +0x08: of the players on that player's team, the player itself included (the mask 0x807700) */
    int32_t allied;        /* +0x0C */
    int32_t enemyNibble3;  /* +0x10: of the players whose bit is not in that mask */
    int32_t enemy;         /* +0x14 */

    /* 0x51D380 (cdecl, five stack arguments: out, x, y, radius, owner; ret 0): fills the six counts of the objects within the
       radius of (x, y), for the player owner. The original's name is not known; the function has no this (static). */
    static void Fill(CAINearbyCounts *out, uint32_t x, uint32_t y, uint32_t radius, uint32_t owner);
};

static_assert(sizeof(CAINearbyCounts) == 0x18, "CAINearbyCounts size");
static_assert(offsetof(CAINearbyCounts, allied) == 0x0C, "allied");
static_assert(offsetof(CAINearbyCounts, enemyNibble3) == 0x10, "enemyNibble3");
static_assert(offsetof(CAINearbyCounts, enemy) == 0x14, "enemy");

} /* namespace game::ai::taskforce */

/* hook entry point (cdecl, five stack arguments; the rebuilt code of CAINearbyCounts.cpp) */
void CC_CDECL S4R_CAINearbyCounts_Fill_51D380(game::ai::taskforce::CAINearbyCounts *out, uint32_t x, uint32_t y, uint32_t radius, uint32_t owner); /* 0x51D380 */

#endif
