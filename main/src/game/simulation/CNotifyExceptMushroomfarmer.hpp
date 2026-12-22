/* game/simulation/CNotifyExceptMushroomfarmer.hpp - a notify filter that accepts every object except a mushroom farmer (RTTI
   CNotifyExceptMushroomfarmer, vtable 0x5C5318). Its only virtual function is slot 0 (0x42E700, Filter); the other slots
   of the vtable are data. The caller (0x42E680, the notify with the counter at +0x190 of the notifying object) stays original.
   The class name is from RTTI; the field meanings are guesses from the predicate: the byte at +0x0A is the object's kind
   (ObjectBase::kind) and the word at +0x0C is compared with 0x35 (its meaning is not known; it is not the role id 0xF). */
#ifndef S4R_CNOTIFYEXCEPTMUSHROOMFARMER_HPP
#define S4R_CNOTIFYEXCEPTMUSHROOMFARMER_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"

namespace game::simulation {

class CNotifyExceptMushroomfarmer {
public:
    /* 0x42E700 (thiscall, one argument: the object; ret 4): virtual slot 0. Returns 0 for a settler (kind 1) whose word at
       +0x0C is 0x35, otherwise 1. The notifying object (this) is not read. */
    int Filter(const ObjectBase *object);
};

}

/* the hook entry (thiscall, one argument) */
int CC_THISCALL S4R_CNotifyExceptMushroomfarmer_Filter(game::simulation::CNotifyExceptMushroomfarmer *self, const game::simulation::ObjectBase *object);

#endif
