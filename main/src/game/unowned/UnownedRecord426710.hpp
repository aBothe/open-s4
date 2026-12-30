/* game/unowned/UnownedRecord426710.hpp - the record SetLogicCallback gets in lParam and passes to 0x426710: only its type is read */
#ifndef S4R_UNOWNEDRECORD426710_HPP
#define S4R_UNOWNEDRECORD426710_HPP

#include "msvc6.h"

namespace game::unowned {

struct UnownedRecord426710 {
    uint32_t unknown00;
    int32_t  type;      /* +0x04: 0x1C is handled */
};
static_assert(offsetof(UnownedRecord426710, type) == 4, "type");

}

#endif
