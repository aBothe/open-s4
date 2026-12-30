/* game/unowned/UnownedObject4075A0.hpp - the object of 0x4075A0 and 0x4075B0: it has a second base at +4; its class is not known */
#ifndef S4R_UNOWNEDOBJECT4075A0_HPP
#define S4R_UNOWNEDOBJECT4075A0_HPP

#include "msvc6.h"

namespace game::unowned {

struct UnownedObject4075A0 {
    /* the second base: a polymorphic object whose virtual slot 4 is forwarded to */
    struct SecondBase {
        virtual void     Slot0() = 0;
        virtual void     Slot1() = 0;
        virtual void     Slot2() = 0;
        virtual void     Slot3() = 0;
        virtual uint32_t Slot4() = 0;
    };

    uint32_t unknown00;
    uint32_t secondBase[1]; /* +0x04: the second base object starts here */

    SecondBase *Second() { return reinterpret_cast<SecondBase *>(secondBase); }
};
static_assert(offsetof(UnownedObject4075A0, secondBase) == 4, "secondBase");

}

#endif
