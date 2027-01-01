/* game/PointerCursor.hpp - the object of 0x410A70: a cursor over a vector of element pointers */
#pragma once

#include "msvc6.h"
#include "msvc6_vector.h"
#include "game/PointerCursorElement.hpp"

namespace game {

struct PointerCursor {
    msvc6::Vector<PointerCursorElement *> *range;  /* +0x00 */
    PointerCursorElement                 **cursor; /* +0x04: the current element slot */
};
static_assert(offsetof(PointerCursor, cursor) == 4, "cursor");

}
