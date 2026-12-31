/* EditingTwoByteRecordConstructors.cpp - 0x428CB0, 0x428CD0 and 0x428CF0 (thiscall, ret 8). The original copies the two
 * byte arguments into the object and sets the vtable pointer; eax is this, set first by the original (mov eax, ecx). */
#include "editing/EditingTwoByteRecordConstructors.hpp"

namespace editor {
namespace editing {

namespace {

constexpr uintptr_t kFirstKindVtable = 0x448558;
constexpr uintptr_t kSecondKindVtable = 0x448560;
constexpr uintptr_t kThirdKindVtable = 0x448568;
constexpr uint32_t kFirstByteOffset = 4;
constexpr uint32_t kSecondByteOffset = 5;

void *InitTwoByteRecord(void *self, uint8_t first, uint8_t second, uintptr_t vtable) {
    uint8_t *record = static_cast<uint8_t *>(self);
    record[kFirstByteOffset] = first;
    record[kSecondByteOffset] = second;
    *reinterpret_cast<uintptr_t *>(record) = vtable;
    return self;
}

} // namespace

void *CC_THISCALL S4R_TwoByteRecord_InitFirstKind(void *self, uint8_t first, uint8_t second) {
    return InitTwoByteRecord(self, first, second, kFirstKindVtable);
}

void *CC_THISCALL S4R_TwoByteRecord_InitSecondKind(void *self, uint8_t first, uint8_t second) {
    return InitTwoByteRecord(self, first, second, kSecondKindVtable);
}

void *CC_THISCALL S4R_TwoByteRecord_InitThirdKind(void *self, uint8_t first, uint8_t second) {
    return InitTwoByteRecord(self, first, second, kThirdKindVtable);
}

} // namespace editing
} // namespace editor
