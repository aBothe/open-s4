/* game/simulation/AddToOwnerBucket.hpp - 0x46BD00 (thiscall on the owner table at 0x731EF8, six stack arguments; ret 0x18):
   the add side of RemoveFromOwnerBucket. It creates an object (0x46BDC0, not rebuilt yet, called by address), puts it at the
   head of its owner's bucket, counts it in the owner's uint16 counter array at +0x1C (index 3 * (kind + 6 * owner) + weight) and
   adds one to the statistic (CStatistic::AddToTableB68AndB80). Returns the new object id, or 0 when none was created. */
#pragma once

#include "msvc6.h"

namespace game::simulation {

uint32_t AddToOwnerBucket(void *self, uint32_t pairA, uint32_t pairB, uint32_t owner, uint32_t counterKindArg,
                          uint32_t productKind, uint32_t weightFlag);

}

CC_THISCALL uint32_t S4R_AddToOwnerBucket(void *self, uint32_t pairA, uint32_t pairB, uint32_t owner,
                                          uint32_t counterKindArg, uint32_t productKind, uint32_t weightFlag); /* 0x46BD00 */
