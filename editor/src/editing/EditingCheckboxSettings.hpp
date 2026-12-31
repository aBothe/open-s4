/* EditingCheckboxSettings.hpp - the check boxes of the settings block 0x4A4750..0x4A4758 (guess: the settings of a dialog
 * page). Five readers store one check box as a 0/1 byte, one writer sets nine check boxes from their bytes, and one WM_NOTIFY
 * handler copies the settings record on apply. All are stdcall with four arguments (ret 0x10); the dialog is the first. The return
 * value is 0 (FALSE), as the original leaves it in eax. */
#ifndef S4E_EDITING_EDITINGCHECKBOXSETTINGS_HPP
#define S4E_EDITING_EDITINGCHECKBOXSETTINGS_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace editing {

/* 0x42B5D0: check box 0x519 -> byte 0x4A4754 */
int32_t CC_STDCALL S4R_CheckboxToByte_519(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* 0x42B5F1: check box 0x51A -> byte 0x4A4755 */
int32_t CC_STDCALL S4R_CheckboxToByte_51A(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* 0x42B611: check box 0x520 -> byte 0x4A4756 */
int32_t CC_STDCALL S4R_CheckboxToByte_520(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* 0x42B632: check box 0x521 -> byte 0x4A4757 */
int32_t CC_STDCALL S4R_CheckboxToByte_521(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* 0x42B653: check box 0x522 -> byte 0x4A4758 */
int32_t CC_STDCALL S4R_CheckboxToByte_522(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* 0x42B673: bytes 0x4A4750..0x4A4758 -> check boxes 0x515..0x518, 0x519, 0x51A, 0x520..0x522 (CheckDlgButton) */
int32_t CC_STDCALL S4R_ByteSettingsToCheckboxes(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* 0x42B74C: WM_NOTIFY with NMHDR code -202 copies the settings record 0x4A4750 to 0x4906F8 and sets 0x4A87A4 to 1 */
int32_t CC_STDCALL S4R_CheckboxNotify_CopyDefault(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

} // namespace editing
} // namespace editor

#endif
