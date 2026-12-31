/* EditingEditPairDialog.hpp - two message handlers of an editor dialog with a pair of edit boxes (0x42C880 and 0x42C9E0,
 * stdcall, four arguments: the dialog, the message, wParam, lParam; ret 0x10; both return eax = 0).
 * Handled messages: WM_NOTIFY (0x4E) with NMHDR code -202 copies the default record at 0x4906F8 into 0x4A4750 (through
 * EditingRecordCopy's mapping) and sets the flag 0x4A87A4; WM_INITDIALOG (0x110) limits the first edit box to 0x1FFF
 * characters, sets the second text; WM_COMMAND (0x111) with notification 0x100 selects the text of both boxes, then
 * reads the box named by the control id into its buffer. 0x42C880 uses the boxes 0x3F4 and 0x3F5 (buffers 0x49274C and
 * 0x4A47A4); 0x42C9E0 uses 0x542 and 0x543 (buffers 0x4A67A4 and 0x49074C). The text buffers are 0x2000 bytes. */
#ifndef S4E_EDITING_EDITINGEDITPAIRDIALOG_HPP
#define S4E_EDITING_EDITINGEDITPAIRDIALOG_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace editing {

/* 0x42C880: boxes 0x3F4 and 0x3F5 */
int32_t CC_STDCALL S4R_EditPairDialog_NameAndNote(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam);

/* 0x42C9E0: boxes 0x542 and 0x543 */
int32_t CC_STDCALL S4R_EditPairDialog_SecondPair(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam);

} // namespace editing
} // namespace editor

#endif
