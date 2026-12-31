/* EditingCheckboxSettings.cpp - 0x42B5D0, 0x42B5F1, 0x42B611, 0x42B632, 0x42B653, 0x42B673 and 0x42B74C (stdcall, ret 0x10). */
#include "editing/EditingCheckboxSettings.hpp"

#include "Original.hpp"
#include "editing/EditingRecordCopy.hpp"
#include "NotificationCode.hpp"
#include "controls/DestroyPartiesControl.hpp"

namespace editor {
namespace editing {

namespace {

constexpr uintptr_t kSettingsRecordAddress = 0x4A4750;  /* the settings block: one byte per check box */
constexpr uintptr_t kStoredRecordAddress = 0x4906F8;   /* where the settings block is copied to on apply */
constexpr uintptr_t kChangedFlagAddress = 0x4A87A4;     /* set to 1 after the copy */

/* IsDlgButtonChecked(dialog, control) == 1, stored as 0 or 1 */
void StoreCheckboxByte(HWND dialog, int controlId, uintptr_t byteAddress) {
    OriginalGlobal<uint8_t>(byteAddress) = IsDlgButtonChecked(dialog, controlId) == 1 ? 1 : 0;
}

/* CheckDlgButton(dialog, control, byte) with the byte of the settings block (zero-extended) */
void CheckboxFromByte(HWND dialog, int controlId, uintptr_t byteAddress) {
    CheckDlgButton(dialog, controlId, OriginalGlobal<uint8_t>(byteAddress));
}

} // namespace

int32_t CC_STDCALL S4R_CheckboxToByte_519(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam) {
    (void)message; (void)wParam; (void)lParam;
    StoreCheckboxByte(dialog, DestroyPartiesControl::Party4, 0x4A4754);
    return 0;
}

int32_t CC_STDCALL S4R_CheckboxToByte_51A(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam) {
    (void)message; (void)wParam; (void)lParam;
    StoreCheckboxByte(dialog, DestroyPartiesControl::Party5, 0x4A4755);
    return 0;
}

int32_t CC_STDCALL S4R_CheckboxToByte_520(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam) {
    (void)message; (void)wParam; (void)lParam;
    StoreCheckboxByte(dialog, DestroyPartiesControl::Party6, 0x4A4756);
    return 0;
}

int32_t CC_STDCALL S4R_CheckboxToByte_521(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam) {
    (void)message; (void)wParam; (void)lParam;
    StoreCheckboxByte(dialog, DestroyPartiesControl::Party7, 0x4A4757);
    return 0;
}

int32_t CC_STDCALL S4R_CheckboxToByte_522(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam) {
    (void)message; (void)wParam; (void)lParam;
    StoreCheckboxByte(dialog, DestroyPartiesControl::Party8, 0x4A4758);
    return 0;
}

/* the order of the original: 0x515..0x518 (bytes 0x4A4750..0x4A4753), 0x519, 0x51A (0x4A4754, 0x4A4755), 0x520..0x522 */
int32_t CC_STDCALL S4R_ByteSettingsToCheckboxes(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam) {
    (void)message; (void)wParam; (void)lParam;
    CheckboxFromByte(dialog, DestroyPartiesControl::PartiesEnable, 0x4A4750);
    CheckboxFromByte(dialog, DestroyPartiesControl::Party1, 0x4A4751);
    CheckboxFromByte(dialog, DestroyPartiesControl::Party2, 0x4A4752);
    CheckboxFromByte(dialog, DestroyPartiesControl::Party3, 0x4A4753);
    CheckboxFromByte(dialog, DestroyPartiesControl::Party4, 0x4A4754);
    CheckboxFromByte(dialog, DestroyPartiesControl::Party5, 0x4A4755);
    CheckboxFromByte(dialog, DestroyPartiesControl::Party6, 0x4A4756);
    CheckboxFromByte(dialog, DestroyPartiesControl::Party7, 0x4A4757);
    CheckboxFromByte(dialog, DestroyPartiesControl::Party8, 0x4A4758);
    return 0;
}

/* lParam is the NMHDR of the notification */
int32_t CC_STDCALL S4R_CheckboxNotify_CopyDefault(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam) {
    (void)dialog; (void)message; (void)wParam;
    if (reinterpret_cast<const NMHDR *>(lParam)->code == NotificationCode::PropertySheetApply) {
        S4R_CopyRecordMapEightToFf(reinterpret_cast<const uint8_t *>(OriginalAddress(kSettingsRecordAddress)),
                                   reinterpret_cast<uint8_t *>(OriginalAddress(kStoredRecordAddress)));
        OriginalGlobal<uint32_t>(kChangedFlagAddress) = 1;
    }
    return 0;
}

} // namespace editing
} // namespace editor
