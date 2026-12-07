/* game/movement/CWalkingNormal.hpp - the walker of the normal kind (RTTI CWalkingNormal, vtable 0x5F93C8), see CWalking.hpp */
#ifndef S4R_CWALKINGNORMAL_HPP
#define S4R_CWALKINGNORMAL_HPP

#include "msvc6.h"
#include "game/movement/CWalking.hpp"

/* CWalkingNormal.cpp */

namespace game {
namespace movement {

class CWalkingNormal {
public:
    /* 0x524D90 (thiscall, one argument): the walker of the normal kind (RTTI CWalkingNormal, vtable 0x5F93C8); kind 0, the int at +0x34 is arg */
    static CWalking *Construct(CWalking *self, int arg);
};

}
}

CC_THISCALL game::movement::CWalking *S4R_CWalkingNormal_Construct(game::movement::CWalking *self, int arg);

#endif
