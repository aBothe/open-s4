/* game/movement/CWalkingCatapult.hpp - the walker of the catapult kind (RTTI CWalkingCatapult, vtable 0x5F9460), see CWalking.hpp */
#ifndef S4R_CWALKINGCATAPULT_HPP
#define S4R_CWALKINGCATAPULT_HPP

#include "msvc6.h"
#include "game/movement/CWalking.hpp"

/* CWalkingCatapult.cpp */

namespace game {
namespace movement {

class CWalkingCatapult {
public:
    /* 0x524F00 (fastcall, no argument): the walker of the catapult kind (RTTI CWalkingCatapult, vtable 0x5F9460); kind 3, the int at +0x34 is 0x200 */
    static CWalking *Construct(CWalking *self);
};

}
}

CC_FASTCALL game::movement::CWalking *S4R_CWalkingCatapult_Construct(game::movement::CWalking *self);

#endif
