/* game/movement/WalkFrame.hpp - the state variables of one call of CWalkingBase::Walk (CWalking_Walk.cpp); the kinds'
   end handlers (WalkKinds.hpp) take it too */
#ifndef S4R_WALKFRAME_HPP
#define S4R_WALKFRAME_HPP

#include "game/MapPosition.hpp"

namespace game {
namespace movement {

/* [esp+0x20] of the original (the position argument) and the three flags of its bytes at [esp+0x11] (the waypoint failed),
   [esp+0x12] (the waypoint was blocked once) and [esp+0x13] (the search failed once) */
struct WalkFrame {
    game::MapPosition arg;
    bool wayFailed;
    bool blockedOnce;
    bool noPathOnce;
};

}
}

#endif