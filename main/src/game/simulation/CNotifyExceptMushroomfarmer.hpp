/* game/simulation/CNotifyExceptMushroomfarmer.hpp - a notify filter that accepts every object except a mushroom farmer (RTTI
   CNotifyExceptMushroomfarmer, derived from INotifyFilter). Its only virtual function is slot 0 (0x42E700, Filter). The user
   is CDarkMushroomFarmRole::CounterEventSlot30 (0x42E670).
   The class name is from RTTI; the field meanings are guesses from the predicate: the byte at +0x0A is the object's kind
   (ObjectBase::kind) and the word at +0x0C is compared with 0x35 (its meaning is not known; it is not the role id 0xF). */
#ifndef S4R_CNOTIFYEXCEPTMUSHROOMFARMER_HPP
#define S4R_CNOTIFYEXCEPTMUSHROOMFARMER_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/INotifyFilter.hpp"

namespace game::simulation {

class CNotifyExceptMushroomfarmer final : public INotifyFilter {
public:
    /* 0x42E700 (thiscall, one argument: the object; ret 4): virtual slot 0. Returns 0 for a settler (kind 1) whose word at
       +0x0C is 0x35, otherwise 1. The notifying object (this) is not read. */
    int Filter(const ObjectBase *object) override;
};

}

/* the hook entry (thiscall, one argument) */
int CC_THISCALL S4R_CNotifyExceptMushroomfarmer_Filter(game::simulation::CNotifyExceptMushroomfarmer *self, const game::simulation::ObjectBase *object);

#endif
