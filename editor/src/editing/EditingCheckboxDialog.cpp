/* EditingCheckboxDialog.cpp - 0x42B510 (stdcall, ret 0x10). The imports (USER32: IsDlgButtonChecked, CheckDlgButton) are
 * called by name. The check box ids and bytes are the original's jump table (0x42B77C) and its cases. */
#include "editing/EditingCheckboxDialog.hpp"

#include <windows.h>

#include "Original.hpp"
#include "editing/EditingRecordCopy.hpp"
#include "NotificationCode.hpp"
#include "WindowMessage.hpp"
#include "controls/DestroyPartiesControl.hpp"

namespace editor {
namespace editing {

namespace {

constexpr uintptr_t kStoredRecordAddress = 0x4906F8;
constexpr uintptr_t kSettingsRecordAddress = 0x4A4750;
constexpr uintptr_t kChangedFlagAddress = 0x4A87A4;

/* a check box and the byte that keeps its state (the byte is 1 when checked) */
struct CheckboxBinding {
    UINT controlId;
    uintptr_t byteAddress;
};

/* in the order of the original's WM_INITDIALOG calls */
constexpr CheckboxBinding kCheckboxes[] = {
    {DestroyPartiesControl::PartiesEnable, 0x4A4750}, {DestroyPartiesControl::Party1, 0x4A4751}, {DestroyPartiesControl::Party2, 0x4A4752}, {DestroyPartiesControl::Party3, 0x4A4753}, {DestroyPartiesControl::Party4, 0x4A4754},
    {DestroyPartiesControl::Party5, 0x4A4755}, {DestroyPartiesControl::Party6, 0x4A4756}, {DestroyPartiesControl::Party7, 0x4A4757}, {DestroyPartiesControl::Party8, 0x4A4758},
};

/* the binding of a control id, or null for the ids the jump table sends to the default (0x51B to 0x51F) */
const CheckboxBinding *FindCheckbox(UINT controlId) {
    for (const CheckboxBinding &binding : kCheckboxes) {
        if (binding.controlId == controlId)
            return &binding;
    }
    return nullptr;
}

void SetCheckboxesFromBytes(HWND dialog) {
    for (const CheckboxBinding &binding : kCheckboxes) {
        UINT state = OriginalGlobal<uint8_t>(binding.byteAddress);
        CheckDlgButton(dialog, binding.controlId, state);
    }
}

} // namespace

int32_t CC_STDCALL S4R_CheckboxDialogProc(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam) {
    HWND window = static_cast<HWND>(dialog);
    switch (message) {
    case WindowMessage::Notify: {
        NMHDR *header = reinterpret_cast<NMHDR *>(static_cast<uintptr_t>(lParam));
        if (header->code == NotificationCode::PropertySheetApply) {
            S4R_CopyRecordMapEightToFf(OriginalGlobal<uint8_t[0x53]>(kSettingsRecordAddress),
                                       OriginalGlobal<uint8_t[0x53]>(kStoredRecordAddress));
            OriginalGlobal<uint32_t>(kChangedFlagAddress) = 1;
        }
        return 0;
    }
    case WindowMessage::InitDialog:
        SetCheckboxesFromBytes(window);
        return 0;
    case WindowMessage::Command: {
        UINT controlId = static_cast<UINT>(wParam & 0xFFFF);
        if (const CheckboxBinding *binding = FindCheckbox(controlId))
            OriginalGlobal<uint8_t>(binding->byteAddress) = IsDlgButtonChecked(window, controlId) == 1 ? 1 : 0;
        return 0;
    }
    default:
        return 0;
    }
}

} // namespace editing
} // namespace editor
