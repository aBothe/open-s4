/* game/movement/CWalkingShip.hpp - the walker of the ship kind (RTTI CWalkingShip, vtable 0x5F94AC), see CWalking.hpp */
#ifndef S4R_CWALKINGSHIP_HPP
#define S4R_CWALKINGSHIP_HPP

#include "msvc6.h"
#include "game/movement/CWalking.hpp"

/* CWalkingShip.cpp */

namespace game {
namespace movement {

class CWalkingShip {
public:
    /* 0x5253C0 (fastcall, no argument): the walker of the ship kind (RTTI CWalkingShip, vtable 0x5F94AC); kind 4, the int at +0x34 is 0x100 */
    static CWalking *Construct(CWalking *self);
};

}
}

CC_FASTCALL game::movement::CWalking *S4R_CWalkingShip_Construct(game::movement::CWalking *self);

#endif
