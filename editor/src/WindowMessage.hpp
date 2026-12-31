/* WindowMessage.hpp - the window messages that the editor's window and dialog procedures handle or send. */
#pragma once

#include <windows.h>

namespace editor {

/* unscoped, so that a value is a UINT without a cast; write it qualified (WindowMessage::Notify) */
enum WindowMessage : UINT {
    Notify = WM_NOTIFY,
    InitDialog = WM_INITDIALOG,
    Command = WM_COMMAND,
    Close = WM_CLOSE,
};

} // namespace editor
