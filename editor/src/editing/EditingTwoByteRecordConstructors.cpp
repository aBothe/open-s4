/* EditingTwoByteRecordConstructors.cpp - 0x428CB0, 0x428CD0 and 0x428CF0 (thiscall, ret 8): the constructors of the three
 * kinds of EditingTwoByteRecord. The vptr is written by the compiler; the original's eax (this) is returned here. */
#include "editing/EditingTwoByteRecordConstructors.hpp"

#include "editing/EditingTwoByteRecordFirstKind.hpp"
#include "editing/EditingTwoByteRecordSecondKind.hpp"
#include "editing/EditingTwoByteRecordThirdKind.hpp"

namespace editor {
namespace editing {

void *CC_THISCALL S4R_TwoByteRecord_InitFirstKind(void *self, uint8_t first, uint8_t second) {
    return new (self) EditingTwoByteRecordFirstKind(first, second);
}

void *CC_THISCALL S4R_TwoByteRecord_InitSecondKind(void *self, uint8_t first, uint8_t second) {
    return new (self) EditingTwoByteRecordSecondKind(first, second);
}

void *CC_THISCALL S4R_TwoByteRecord_InitThirdKind(void *self, uint8_t first, uint8_t second) {
    return new (self) EditingTwoByteRecordThirdKind(first, second);
}

} // namespace editing
} // namespace editor
