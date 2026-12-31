/* EditingRecordFactory.cpp - 0x428E50 (cdecl, two stack arguments, ret). The object is 8 bytes from malloc (the editor's
 * heap, as the original's operator new). */
#include "editing/EditingRecordFactory.hpp"

#include <stdlib.h>

#include "editing/EditingTwoByteRecordConstructors.hpp"

namespace editor {
namespace editing {

namespace {

constexpr size_t kRecordBytes = 8;

} // namespace

void *CC_CDECL S4R_CreateTwoByteRecord(uint8_t first, uint8_t second) {
    void *object = malloc(kRecordBytes);
    if (object == nullptr)
        return nullptr;
    if (first != 0)
        return S4R_TwoByteRecord_InitFirstKind(object, first, second);
    if (second != 0)
        return S4R_TwoByteRecord_InitSecondKind(object, 0, second);
    return S4R_TwoByteRecord_InitThirdKind(object, 0, 0);
}

} // namespace editing
} // namespace editor
