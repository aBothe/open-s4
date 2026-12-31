/* EditingCheckboxDialog.hpp - 0x42B510: the dialog procedure of an editor dialog with nine check boxes (guess: options of
 * the editor). Stdcall, four arguments (the dialog, the message, wParam, lParam); ret 0x10; eax = 0 in every case.
 *  - WM_INITDIALOG (0x110): sets each check box from its byte of the settings block 0x4A4750..0x4A4758.
 *  - WM_COMMAND (0x111): a check box id (0x515 to 0x51A, 0x520 to 0x522; the jump table at 0x42B77C) stores whether it is
 *    checked (1) or not (0) in its byte. The ids 0x51B to 0x51F do nothing.
 *  - WM_NOTIFY (0x4E) with NMHDR code -202 copies the default record 0x4906F8 into 0x4A4750 and sets 0x4A87A4 to 1.
 * The code at 0x42B5D0 to 0x42B6xx and 0x42B74C is part of this procedure (its jump-table targets), so it is ported with it. */
#ifndef S4E_EDITING_EDITINGCHECKBOXDIALOG_HPP
#define S4E_EDITING_EDITINGCHECKBOXDIALOG_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace editing {

/* 0x42B510 (stdcall, four arguments; ret 0x10; returns eax = 0) */
int32_t CC_STDCALL S4R_CheckboxDialogProc(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam);

} // namespace editing
} // namespace editor

#endif
