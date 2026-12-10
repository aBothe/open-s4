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
    /* 0x524E50 (thiscall, one argument): the deleting destructor of CWalkingWorker (vtable 0x5F9414): the base
       destructor, then free when bit 0 of flags is set */
    static void *DeletingDestructor(CWalking *self, int flags);
};

}
}

CC_THISCALL game::movement::CWalking *S4R_CWalkingWorker_Construct(game::movement::CWalking *self, int arg);
CC_THISCALL void *S4R_CWalkingWorker_DeletingDestructor(game::movement::CWalking *self, int flags);

#endif
