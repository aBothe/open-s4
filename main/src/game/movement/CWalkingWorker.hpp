/* game/movement/CWalkingWorker.hpp - the walker of the worker kind (RTTI CWalkingWorker, vtable 0x5F9414), see CWalking.hpp */
#ifndef S4R_CWALKINGWORKER_HPP
#define S4R_CWALKINGWORKER_HPP

#include "msvc6.h"
#include "game/movement/CWalking.hpp"

/* CWalkingWorker.cpp */

namespace game {
namespace movement {

class CWalkingWorker {
public:
    /* 0x524E00 (thiscall, one argument): the walker of the worker kind (RTTI CWalkingWorker, vtable 0x5F9414); kind 0, the int at +0x34 is arg | 0x10 */
    static CWalking *Construct(CWalking *self, int arg);
};

}
}

CC_THISCALL game::movement::CWalking *S4R_CWalkingWorker_Construct(game::movement::CWalking *self, int arg);

#endif
