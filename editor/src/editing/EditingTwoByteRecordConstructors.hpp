/* EditingTwoByteRecordConstructors.hpp - three constructors of the two-byte record made by S4R_CreateTwoByteRecord
 * (guess: a record class with two byte fields at offsets 4 and 5, its vtable at offset 0). Each is thiscall with the two
 * bytes as stack arguments (ret 8), stores the first byte at +4 and the second at +5, sets the vtable pointer and returns
 * this in eax. The three vtables differ: 0x448558, 0x448560 and 0x448568 (addresses in S4Editor.exe). */
#ifndef S4E_EDITING_EDITINGTWOBYTERECORDCONSTRUCTORS_HPP
#define S4E_EDITING_EDITINGTWOBYTERECORDCONSTRUCTORS_HPP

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

#endif
