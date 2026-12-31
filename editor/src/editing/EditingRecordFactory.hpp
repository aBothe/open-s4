/* EditingRecordFactory.hpp - 0x428E50: makes an 8 byte object of an unknown class (guess: a record with two byte fields)
 * and returns it. The three constructors it chooses from (0x428CB0, 0x428CD0, 0x428CF0) store a vptr into the middle of
 * the original vtable at 0x448558 and are still in S4Editor.exe, so they are called through Original<>. No class of the
 * rebuild owns the factory, so it is a free function. */
#ifndef S4E_EDITING_EDITINGRECORDFACTORY_HPP
#define S4E_EDITING_EDITINGRECORDFACTORY_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace editing {

/* 0x428E50 (cdecl, two byte arguments: the first, then the second; ret; returns eax = the object, or 0 when the 8 bytes
 * cannot be allocated). Only the low byte of each argument is looked at, as the original tests bl. The first argument
 * decides: nonzero gives constructor 0x428CB0 with (first, second); zero with a nonzero second gives 0x428CD0 with (0,
 * second); both zero give 0x428CF0 with (0, 0). */
void *CC_CDECL S4R_CreateTwoByteRecord(uint8_t first, uint8_t second);

} // namespace editing
} // namespace editor

#endif
