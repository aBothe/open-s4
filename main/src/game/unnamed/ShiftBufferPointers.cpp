/**
 * @file ShiftBufferPointers.cpp
 * @brief game::unnamed::ShiftBufferPointers (ShiftBufferPointers.hpp): moves three buffer end pointers of an object.
 */
#include "s4.h"
#include "game/unnamed/ShiftBufferPointers.hpp"

namespace {

uint32_t &DwordAt(void *self, uintptr_t offset)
{
    return *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(self) + offset);
}

} /* namespace */

namespace game::unnamed {

/* 0x49B660 (thiscall; plain ret). The first loop of each block starts and ends at the same pointer (esi is loaded twice and both
 * comparisons are with it), so it never runs; the blocks then only move the end pointers. */
uint32_t ShiftBufferPointers(void *self)
{
    DwordAt(self, 0x1B0) = DwordAt(self, 0x1AC);
    DwordAt(self, 0x1C0) = DwordAt(self, 0x1BC);
    const uint32_t oldBlockEnd = DwordAt(self, 0x1D0);
    DwordAt(self, 0x1D0) = DwordAt(self, 0x1CC);
    return oldBlockEnd;
}

} /* namespace game::unnamed */

uint32_t CC_THISCALL S4R_ShiftBufferPointers_49B660(void *self)
{
    const uint32_t result = game::unnamed::ShiftBufferPointers(self);
    S4R_NO_TAIL_JUMP();
    return result;
}
