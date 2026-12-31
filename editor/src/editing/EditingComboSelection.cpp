/* EditingComboSelection.cpp - 0x42BA00 to 0x42BB26 (stdcall, ret 0x10; each returns eax = 0). The imports (USER32:
 * GetDlgItem, SendMessageA) are called by name. */
#include "editing/EditingComboSelection.hpp"

#include <windows.h>

#include "Original.hpp"
#include "ControlMessage.hpp"
#include "controls/DestroyBuildingsControl.hpp"

namespace editor {
namespace editing {

namespace {

/* the eight handlers differ only in the control id and the byte they store */
int32_t StoreComboSelection(void *dialog, int32_t controlId, uintptr_t byteAddress) {
    HWND combo = GetDlgItem(static_cast<HWND>(dialog), controlId);
    LRESULT selection = SendMessageA(combo, ControlMessage::ComboBoxGetCurrentSelection, 0, 0);
    OriginalGlobal<uint8_t>(byteAddress) = static_cast<uint8_t>(selection);
    return 0;
}

} // namespace

int32_t CC_STDCALL S4R_ComboSelectionToByte_51D(void *dialog, uint32_t, uint32_t, uint32_t) {
    return StoreComboSelection(dialog, DestroyBuildingsControl::Condition2Party, 0x4A475C);
}

int32_t CC_STDCALL S4R_ComboSelectionToByte_51F(void *dialog, uint32_t, uint32_t, uint32_t) {
    return StoreComboSelection(dialog, DestroyBuildingsControl::Condition3Party, 0x4A475E);
}

int32_t CC_STDCALL S4R_ComboSelectionToByte_521(void *dialog, uint32_t, uint32_t, uint32_t) {
    return StoreComboSelection(dialog, DestroyBuildingsControl::Condition4Party, 0x4A4760);
}

int32_t CC_STDCALL S4R_ComboSelectionToByte_523(void *dialog, uint32_t, uint32_t, uint32_t) {
    return StoreComboSelection(dialog, DestroyBuildingsControl::Condition5Party, 0x4A4762);
}

int32_t CC_STDCALL S4R_ComboSelectionToByte_525(void *dialog, uint32_t, uint32_t, uint32_t) {
    return StoreComboSelection(dialog, DestroyBuildingsControl::Condition6Party, 0x4A4764);
}

int32_t CC_STDCALL S4R_ComboSelectionToByte_527(void *dialog, uint32_t, uint32_t, uint32_t) {
    return StoreComboSelection(dialog, DestroyBuildingsControl::Condition7Party, 0x4A4766);
}

int32_t CC_STDCALL S4R_ComboSelectionToByte_529(void *dialog, uint32_t, uint32_t, uint32_t) {
    return StoreComboSelection(dialog, DestroyBuildingsControl::Condition8Party, 0x4A4768);
}

int32_t CC_STDCALL S4R_ComboSelectionToByte_52B(void *dialog, uint32_t, uint32_t, uint32_t) {
    return StoreComboSelection(dialog, DestroyBuildingsControl::Condition9Party, 0x4A476A);
}

} // namespace editing
} // namespace editor
