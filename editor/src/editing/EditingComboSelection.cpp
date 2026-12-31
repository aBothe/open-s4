/* EditingComboSelection.cpp - 0x42BA00 to 0x42BB26 (stdcall, ret 0x10; each returns eax = 0). The imports (USER32:
 * GetDlgItem, SendMessageA) are called by name. */
#include "editing/EditingComboSelection.hpp"

#include <windows.h>

#include "Original.hpp"

namespace editor {
namespace editing {

namespace {

constexpr UINT kGetCurrentSelectionMessage = 0x147; /* CB_GETCURSEL */

/* the eight handlers differ only in the control id and the byte they store */
int32_t StoreComboSelection(void *dialog, int32_t controlId, uintptr_t byteAddress) {
    HWND combo = GetDlgItem(static_cast<HWND>(dialog), controlId);
    LRESULT selection = SendMessageA(combo, kGetCurrentSelectionMessage, 0, 0);
    OriginalGlobal<uint8_t>(byteAddress) = static_cast<uint8_t>(selection);
    return 0;
}

} // namespace

int32_t CC_STDCALL S4R_ComboSelectionToByte_51D(void *dialog, uint32_t, uint32_t, uint32_t) {
    return StoreComboSelection(dialog, 0x51D, 0x4A475C);
}

int32_t CC_STDCALL S4R_ComboSelectionToByte_51F(void *dialog, uint32_t, uint32_t, uint32_t) {
    return StoreComboSelection(dialog, 0x51F, 0x4A475E);
}

int32_t CC_STDCALL S4R_ComboSelectionToByte_521(void *dialog, uint32_t, uint32_t, uint32_t) {
    return StoreComboSelection(dialog, 0x521, 0x4A4760);
}

int32_t CC_STDCALL S4R_ComboSelectionToByte_523(void *dialog, uint32_t, uint32_t, uint32_t) {
    return StoreComboSelection(dialog, 0x523, 0x4A4762);
}

int32_t CC_STDCALL S4R_ComboSelectionToByte_525(void *dialog, uint32_t, uint32_t, uint32_t) {
    return StoreComboSelection(dialog, 0x525, 0x4A4764);
}

int32_t CC_STDCALL S4R_ComboSelectionToByte_527(void *dialog, uint32_t, uint32_t, uint32_t) {
    return StoreComboSelection(dialog, 0x527, 0x4A4766);
}

int32_t CC_STDCALL S4R_ComboSelectionToByte_529(void *dialog, uint32_t, uint32_t, uint32_t) {
    return StoreComboSelection(dialog, 0x529, 0x4A4768);
}

int32_t CC_STDCALL S4R_ComboSelectionToByte_52B(void *dialog, uint32_t, uint32_t, uint32_t) {
    return StoreComboSelection(dialog, 0x52B, 0x4A476A);
}

} // namespace editing
} // namespace editor
