/* EditingTwoByteRecordConstructors.hpp - three constructors of the two-byte record made by S4R_CreateTwoByteRecord: the
 * hook entries of 0x428CB0, 0x428CD0 and 0x428CF0 (thiscall, the two bytes as stack arguments, ret 8, returns this in eax).
 * Each places the kind class (EditingTwoByteRecordFirstKind, SecondKind, ThirdKind) into the object. */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace editing {

/* 0x428CB0 (thiscall, two byte arguments, ret 8; vtable 0x448558) */
void *CC_THISCALL S4R_TwoByteRecord_InitFirstKind(void *self, uint8_t first, uint8_t second);

/* 0x428CD0 (thiscall, two byte arguments, ret 8; vtable 0x448560) */
void *CC_THISCALL S4R_TwoByteRecord_InitSecondKind(void *self, uint8_t first, uint8_t second);

/* 0x428CF0 (thiscall, two byte arguments, ret 8; vtable 0x448568) */
void *CC_THISCALL S4R_TwoByteRecord_InitThirdKind(void *self, uint8_t first, uint8_t second);

} // namespace editing
} // namespace editor
