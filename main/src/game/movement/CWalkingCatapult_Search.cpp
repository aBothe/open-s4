/*
 * game/movement/CWalkingCatapult_Search.cpp - CWalkingCatapult::Search (0x525090, slot 17 of the catapult vtable 0x5F9460;
 * thiscall, three arguments: start, goal, out; ret 0xC). The catapult's path search.
 *
 * From the listing (the names are by use):
 *  - the six neighbours of the start cell: a neighbour whose cost word (0x681E08) equals its direction number k + 1 is
 *    marked and its cost set to 0 (closed) for the search; the others are not marked.
 *  - the game::astar::CAStar64 search 0x5194B0 on the catapult's object 0x81FE04 with the three arguments as given; its result is the
 *    result of this function.
 *  - the marked neighbours get their cost word back (k + 1).
 *
 * The neighbour loop is the part BUGS row 131 refers to; the search itself is game::astar::CAStar64::Search (rebuilt, hooked).
 * The original's start cell is computed from the packed start position as y * W + x.
 */
#include "game/map/Landscape.hpp"
#include "msvc6.h"
#include "game/movement/CWalking.hpp"
#include "game/movement/CWalkingCatapult.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/movement/CAStar64Catapult.hpp"

namespace game {
namespace movement {


} /* namespace movement */
} /* namespace game */

/* 0x525090 (thiscall, three arguments; ret 0xC). The original ignores the object pointer in ECX. */
int game::movement::CWalkingCatapult::Search(int start, int goal, uint8_t *out)
{
    const int W = game::map::Landscape::Get().Size();
    int cell0 = (start >> 16) * W + (start & 0xFFFF);     /* 0x52509C: y * W + x of the start position */

    /* 0x5250C5 to 0x525114: the neighbour k (k = 0 to 5) with cost k + 1 is marked and closed for the search */
    bool marked[6];
    for (int k = 0; k < 6; k++) {
        int n = game::movement::WalkTables::NearOffsets()[k] + cell0;
        if (::game::map::Landscape::Get().CellWords()[n] == k + 1) {
            ::game::map::Landscape::Get().CellWords()[n] = 0;
            marked[k] = true;
        } else {
            marked[k] = false;
        }
    }

    /* 0x525125: the search with the arguments as given */
    int result = game::movement::CAStar64Catapult::Instance().Search(game::map::MapPosition(start), game::map::MapPosition(goal), out) ? 1 : 0;

    /* 0x525131 to 0x52515A: the marked neighbours get their cost back */
    for (int k = 0; k < 6; k++) {
        if (marked[k]) {
            int n = game::movement::WalkTables::NearOffsets()[k] + cell0;
            ::game::map::Landscape::Get().CellWords()[n] = (uint16_t)(k + 1);
        }
    }
    return result;
}

int CC_THISCALL S4R_CWalkingCatapult_Search(game::movement::CWalking *self, int start, int goal, uint8_t *out)
{
    return static_cast<game::movement::CWalkingCatapult *>(self)->CWalkingCatapult::Search(start, goal, out);
}
