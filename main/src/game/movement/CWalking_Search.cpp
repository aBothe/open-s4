/**
 * @file CWalking_Search.cpp
 * @brief CWalkingBase::Search (0x523A00, slot 17 of the base and Normal) and CWalkingWorker::Search (0x524EE0)
 * @details
 *   the search wrappers: each forwards (start, goal, out) to the CAStar64 search on its fixed object (0x81FE00 base and Normal, 0x81FDF0 Worker) and returns the byte result. Checked: the save 1-walk-test with the wrappers on and skipped: seed traces identical (8 of 8 lines); a mutation that makes the search report failure changes the trace from the first search on, so the searches run in the save and matter.
 */

/*
 * game/movement/CWalking_Search.cpp - the walkers' search wrappers. CWalkingBase slot 17 (0x523A00, thiscall, three
 * arguments: start, goal, out; ret 0xC) and the Worker's (0x524EE0, the same shape). Each one ignores its own object and
 * calls the game::astar::CAStar64 search 0x5194B0 (the rebuilt game::astar::CAStar64::Search) on its fixed search object: 0x81FE00 for the base
 * (and Normal), 0x81FDF0 for the Worker. The result is the search's (the caller masks it to a byte).
 */
#include "msvc6.h"
#include "game/movement/CWalking.hpp"
#include "game/movement/CWalkingBase.hpp"
#include "game/movement/CWalkingWorker.hpp"
#include "game/astar/CAStar64.hpp"
#include "game/movement/CAStar64Normal.hpp"
#include "game/movement/CAStar64Worker.hpp"

namespace game {
namespace movement {


/* the forwarding: the object's search with the three arguments, as the wrappers pass them */
static int SearchOn(uintptr_t object, int start, int goal, uint8_t *out)
{
    game::astar::CAStar64 *search = reinterpret_cast<game::astar::CAStar64 *>(object);
    return search->Search(game::map::MapPosition(start), game::map::MapPosition(goal), out) ? 1 : 0;
}

}
}

/* 0x523A00 (thiscall, three arguments; ret 0xC): CWalkingBase slot 17 */
int game::movement::CWalkingBase::Search(int start, int goal, uint8_t *out)
{
    return game::movement::SearchOn(reinterpret_cast<uintptr_t>(&game::movement::CAStar64Normal::Instance()), start, goal, out);
}

int CC_THISCALL S4R_CWalkingBase_Search(game::movement::CWalking *self, int start, int goal, uint8_t *out)
{
    return static_cast<game::movement::CWalkingBase *>(self)->CWalkingBase::Search(start, goal, out);
}

/* 0x524EE0 (thiscall, three arguments; ret 0xC): the Worker's slot 17 */
int game::movement::CWalkingWorker::Search(int start, int goal, uint8_t *out)
{
    return game::movement::SearchOn(reinterpret_cast<uintptr_t>(&game::movement::CAStar64Worker::Instance()), start, goal, out);
}

int CC_THISCALL S4R_CWalkingWorker_Search(game::movement::CWalking *self, int start, int goal, uint8_t *out)
{
    return static_cast<game::movement::CWalkingWorker *>(self)->CWalkingWorker::Search(start, goal, out);
}
