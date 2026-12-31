/* NotificationCode.hpp - the notification codes that the editor's dialog procedures test: the code of an NMHDR
 * (WM_NOTIFY) or the high word of wParam (WM_COMMAND). */
#pragma once

#include <windows.h>

#include <prsht.h>

namespace editor {

/* unscoped, so that a value is a UINT without a cast; write it qualified (NotificationCode::PropertySheetApply) */
enum NotificationCode : UINT {
    EditSetFocus = EN_SETFOCUS,
    PropertySheetApply = static_cast<UINT>(PSN_APPLY),
};

} // namespace editor
