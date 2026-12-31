/* EditingCheckboxDialog.cpp - 0x42B510 (stdcall, ret 0x10). The imports (USER32: IsDlgButtonChecked, CheckDlgButton) are
 * called by name. The check box ids and bytes are the original's jump table (0x42B77C) and its cases. */
#include "editing/EditingCheckboxDialog.hpp"

#include <windows.h>

#include "Original.hpp"
#include "editing/EditingRecordCopy.hpp"

namespace editor {
namespace editing {

namespace {

constexpr UINT kMessageNotify = 0x4E;
constexpr UINT kMessageInitDialog = 0x110;
constexpr UINT kMessageCommand = 0x111;
constexpr UINT kNotifyCodeCopyRecord = 0xFFFFFF36; /* NMHDR code -202 */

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
    {0x515, 0x4A4750}, {0x516, 0x4A4751}, {0x517, 0x4A4752}, {0x518, 0x4A4753}, {0x519, 0x4A4754},
    {0x51A, 0x4A4755}, {0x520, 0x4A4756}, {0x521, 0x4A4757}, {0x522, 0x4A4758},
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
    case kMessageNotify: {
        NMHDR *header = reinterpret_cast<NMHDR *>(static_cast<uintptr_t>(lParam));
        if (header->code == kNotifyCodeCopyRecord) {
            S4R_CopyRecordMapEightToFf(OriginalGlobal<uint8_t[0x53]>(kSettingsRecordAddress),
                                       OriginalGlobal<uint8_t[0x53]>(kStoredRecordAddress));
            OriginalGlobal<uint32_t>(kChangedFlagAddress) = 1;
        }
        return 0;
    }
    case kMessageInitDialog:
        SetCheckboxesFromBytes(window);
        return 0;
    case kMessageCommand: {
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
