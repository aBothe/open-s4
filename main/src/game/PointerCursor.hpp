/* game/PointerCursor.hpp - the object of 0x410A70: a cursor over a vector of element pointers */
#ifndef S4R_POINTERCURSOR_HPP
#define S4R_POINTERCURSOR_HPP

#include "s4.h"
#include "msvc6_vector.h"
#include "game/PointerCursorElement.hpp"

namespace game {

struct PointerCursor {
    msvc6::Vector<PointerCursorElement *> *range;  /* +0x00 */
    PointerCursorElement                 **cursor; /* +0x04: the current element slot */
};
static_assert(offsetof(PointerCursor, cursor) == 4, "cursor");

}

#endif
