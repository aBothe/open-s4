/**
 * @file CFerrySearch.cpp
 * @brief CFerrySearch (guess: no RTTI class; the ferry ship type is not rebuilt)
 * @details
 *   `src/game/CFerrySearch.cpp` (with `CFerrySearch.hpp`)
 *   Find (0x46C610, cdecl, x and y, ret 0; hooked): scans the neighbour table (0x66E6ED, count word 0x66E5C6, inclusive) for the first occupied cell (cell word 0x681E08, the cell index = width * (y + byte at ebx) + (x + byte at ebx-1)); that object is passed to the original runtime cast 0x5B03B0 (__RTDynamicCast to the ferry ship type 0x62A028 from 0x626AD8), whose result is returned even when null; otherwise null. Boundary (original): the RTTI import 0x5B03B0. Checked: checkrets 2145 hooks, 0 mismatches; dark-test seed with the hook skipped and on (see the table above).
 */

/* CFerrySearch.cpp - CFerrySearch (CFerrySearch.hpp, a guess): 0x46C610 (Find) */
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "game/CFerrySearch.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"

using game::simulation::CObjectList;

namespace game {

namespace {

/* the neighbour offsets: pairs of signed bytes, 4 bytes per step (the byte at p[-1] pairs with x, the byte at p[0] with y) */
#define FERRY_OFFSET_TABLE   ((const int8_t *)0x0066E6ED)
/* the number of steps after the first one (the scan is inclusive: 0..count) */
#define FERRY_OFFSET_COUNT   GAME_VAR(uint16_t, 0x0066E5C6)
/* a word per cell: the object id that occupies it */
/* the original's __RTDynamicCast import (a jump to the runtime) and its type descriptors */
#define FERRY_RTDYNAMICCAST  ((void *(CC_CDECL *)(void *, int, const void *, const void *, int))0x005B03B0)
#define FERRY_SRC_TYPE       ((const void *)0x00626AD8)
#define FERRY_DST_TYPE       ((const void *)0x0062A028)

}

/* 0x46C610 (cdecl, two arguments; ret 0) */
void *CFerrySearch::Find(int x, int y)
{
    const int width = (game::map::Landscape::Get().Size());
    const int8_t *p = FERRY_OFFSET_TABLE;
    for (unsigned i = 0; i <= FERRY_OFFSET_COUNT; ++i, p += 4) {
        const int nx = x + p[-1];
        const int ny = y + p[0];
        /* both inside the square map (the unsigned compare also refuses negative values) */
        if (static_cast<unsigned>(nx) >= static_cast<unsigned>(width) || static_cast<unsigned>(ny) >= static_cast<unsigned>(width)) {
            continue;
        }
        const int cell = width * ny + nx;
        const uint16_t id = ::game::map::Landscape::Get().CellWords()[cell];
        if (id == 0) {
            continue;
        }
        game::simulation::ObjectBase *obj = CObjectList::Instance()[id];
        /* the first occupied cell decides: the cast result is returned even when it is null */
        return FERRY_RTDYNAMICCAST(obj, 0, FERRY_SRC_TYPE, FERRY_DST_TYPE, 0);
    }
    return nullptr;
}

}

void *CC_CDECL S4R_CFerrySearch_Find(int x, int y)
{
    void *found = game::CFerrySearch::Find(x, y);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret (checkrets) */
    return found;
}
