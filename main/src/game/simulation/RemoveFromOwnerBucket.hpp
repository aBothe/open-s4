/* game/simulation/RemoveFromOwnerBucket.hpp - two functions of one removal path.
   0x46C3A0 (thiscall, one stack argument: the object id; ret 4): removes the object from its owner's bucket chain (UnlinkFromBucket),
   takes one off the owner's per-kind counter (uint16 array at +0x1C of the owner, index 3 * (kind + 6 * owner) + weight, saturating
   at zero), and takes one off the statistic (SubtractStatTable5). The weight is 1 when field14 has bit 0x1000000, or when neither
   0x2000000 nor 0x1000000 is set and bit 0x100000 is; otherwise 2. The owner is byte +0x20 >> 4 of the object; the kind is its uint16 at +0xC.
   0x4B96D0 (thiscall on the CStatistic at 0x795938, three stack arguments: player, kind, amount; ret 0xC): the same shape as
   CStatistic::Subtract but on its own table: the count of (player, kind) at block(player) + 0xB68 + 4 * kind, the total at
   block(player) + 0xB80, where block(player) = stat + 0x1128 * player. It takes off the amount, no more than the count.
   Names are by table offset (the game's own names are unknown). */
#pragma once

#include "msvc6.h"

namespace game::simulation {

void SubtractStatTable5(void *stat, int player, uint32_t kind, int amount);
void RemoveFromOwnerBucket(void *self, uint32_t id);
/* 0x46BCD0 (thiscall, no arguments; ret 0): clears the counter tables of the object at self (see the .cpp) */
void ClearOwnerTables(void *self);

}

CC_THISCALL void S4R_SubtractStatTable5(void *self, int player, uint32_t kind, int amount);
CC_THISCALL void S4R_RemoveFromOwnerBucket(void *self, uint32_t id);
CC_THISCALL void S4R_ClearOwnerTables(void *self); /* 0x46BCD0 (thiscall, ret 0) */
