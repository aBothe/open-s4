/* EditingRecordFactory.cpp - 0x428E50 (cdecl, two stack arguments, ret). The object is 8 bytes from malloc (the editor's
 * heap, as the original's operator new). */
#include "editing/EditingRecordFactory.hpp"

#include <stdlib.h>

#include "Original.hpp"

namespace editor {
namespace editing {

namespace {

constexpr uintptr_t kFirstNonZeroConstructor = 0x428CB0;
constexpr uintptr_t kSecondOnlyConstructor = 0x428CD0;
constexpr uintptr_t kNoBytesConstructor = 0x428CF0;
constexpr size_t kRecordBytes = 8;

/* thiscall, two byte arguments on the stack; the constructor returns this in eax */
using RecordConstructor = void *(CC_THISCALL *)(void *self, uint8_t first, uint8_t second);

void *MakeRecord(uintptr_t constructorAddress, uint8_t first, uint8_t second) {
    void *object = malloc(kRecordBytes);
    if (object == nullptr)
        return nullptr;
    return Original<RecordConstructor>(constructorAddress)(object, first, second);
}

} // namespace

void *CC_CDECL S4R_CreateTwoByteRecord(uint8_t first, uint8_t second) {
    if (first != 0)
        return MakeRecord(kFirstNonZeroConstructor, first, second);
    if (second != 0)
        return MakeRecord(kSecondOnlyConstructor, 0, second);
    return MakeRecord(kNoBytesConstructor, 0, 0);
}

} // namespace editing
} // namespace editor
