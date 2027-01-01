/**
 * @file ShiftBufferPointers.cpp
 * @brief game::unnamed::ShiftBufferPointers (ShiftBufferPointers.hpp): moves three buffer end pointers of an object.
 */
#include "game/unowned/UnownedObject49B660.hpp"
#include "msvc6.h"
#include "game/unnamed/ShiftBufferPointers.hpp"

namespace game::unnamed {

/* 0x49B660 (thiscall; plain ret). The first loop of each block starts and ends at the same pointer (esi is loaded twice and both
 * comparisons are with it), so it never runs; the blocks then only move the end pointers. */
uint32_t ShiftBufferPointers(void *self)
{
    ::game::unowned::UnownedObject49B660 *object = static_cast<::game::unowned::UnownedObject49B660 *>(self);
    object->target0 = object->end0;
    object->target1 = object->end1;
    const uint32_t oldBlockEnd = object->target2;
    object->target2 = object->end2;
    return oldBlockEnd;
}

} /* namespace game::unnamed */

uint32_t CC_THISCALL S4R_ShiftBufferPointers_49B660(void *self)
{
    const uint32_t result = game::unnamed::ShiftBufferPointers(self);
    S4R_NO_TAIL_JUMP();
    return result;
}
