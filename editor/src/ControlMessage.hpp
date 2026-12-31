/* ControlMessage.hpp - the messages that the editor sends to its controls. */
#pragma once

#include <windows.h>

#include <commctrl.h>

namespace editor {

/* unscoped, so that a value is a UINT without a cast; write it qualified (ControlMessage::EditSetSelection) */
enum ControlMessage : UINT {
    EditSetSelection = EM_SETSEL,
    EditLimitText = EM_LIMITTEXT,
    ComboBoxAddString = CB_ADDSTRING,
    ComboBoxGetCurrentSelection = CB_GETCURSEL,
    ComboBoxSetCurrentSelection = CB_SETCURSEL,
    ListBoxAddString = LB_ADDSTRING,
    ListBoxSetCurrentSelection = LB_SETCURSEL,
    ListBoxGetCurrentSelection = LB_GETCURSEL,
    StatusBarSetText = SB_SETTEXTA,
    ToolBarCheckButton = TB_CHECKBUTTON,
    UpDownSetRange = UDM_SETRANGE,
};

} // namespace editor
