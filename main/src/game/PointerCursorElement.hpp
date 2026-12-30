/* game/PointerCursorElement.hpp - an element of the range of 0x410A70: only its virtual slot 3 is called; the class is not known */
#ifndef S4R_POINTERCURSORELEMENT_HPP
#define S4R_POINTERCURSORELEMENT_HPP

#include "s4.h"

namespace game {

class PointerCursorElement {
public:
    virtual void Slot0() = 0;
    virtual void Slot1() = 0;
    virtual void Slot2() = 0;
    /* slot 3: the predicate of the scan */
    virtual uint8_t Matches(int32_t argument) = 0;
};

}

#endif
