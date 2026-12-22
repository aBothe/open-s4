/**
 * @file SUShortVector.cpp
 * @brief SUShortVector (= `msvc6::Vector<uint16_t>`, `msvc6_vector.h`: first +4, last +8, end +0xC)
 * @details
 *   the fill insert 0x41E3F0 (the generic `msvc6::Vector<T>::InsertN`: count copies of the value at a position; reallocation makes
 *   the size plus the larger of size and count). The vector is the selection of CInputProcessor (selectedIds at +0x70) and the other
 *   uint16 vectors that call the insert; the code moves 2-byte words only, so the instance is this one.
 */

/*
 * SUShortVector.cpp - the hook entry of 0x41E3F0 (thiscall, pos, count and value as stack arguments, ret 0xC).
 */
#include "s4.h"
#include "util/SUShortVector.hpp"

/* 0x41E3F0 (thiscall, ret 0xC): the fill insert of msvc6::Vector<uint16_t> */
void CC_THISCALL S4R_SUShortVector_InsertN(util::SUShortVector *self, uint16_t *pos, uint32_t count, const uint16_t *value)
{
    self->InsertN(pos, count, value);
}
