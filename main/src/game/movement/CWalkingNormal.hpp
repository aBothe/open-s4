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
    /* 0x524DD0 (thiscall, one argument): the deleting destructor of CWalkingNormal (vtable 0x5F93C8): the base
       destructor, then free when bit 0 of flags is set. The same code as CWalkingBase's 0x523820 */
    static void *DeletingDestructor(CWalking *self, int flags);
    /* 0x524DC0 (thiscall, no argument; slot 15 of the vtable 0x5F93C8): the kind of the normal walker, 0 */
    static int Kind();
};

}
}

CC_THISCALL game::movement::CWalking *S4R_CWalkingNormal_Construct(game::movement::CWalking *self, int arg);
CC_THISCALL void *S4R_CWalkingNormal_DeletingDestructor(game::movement::CWalking *self, int flags);
CC_THISCALL int S4R_CWalkingNormal_Kind(game::movement::CWalking *self);

#endif
