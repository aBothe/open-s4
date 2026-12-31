/* EditorTextDialogGlobals.hpp - a global of S4Editor.exe used by the dialogs of 0x40A000 - 0x40EFFF (dialogs_40a000.txt).
 * The name comes from its use; a guess is marked. */
#ifndef S4E_DIALOGS_EDITORTEXTDIALOGGLOBALS_HPP
#define S4E_DIALOGS_EDITORTEXTDIALOGGLOBALS_HPP

#include <stdint.h>
#include <windows.h>

#include "Original.hpp"

namespace editor {
namespace dialogs {

/* 0x46CEA8: the LPARAM the text dialog EditTextDialogProc was opened with (guess: a pointer to a record whose
 * second dword is the text shown in the edit control). */
inline LPARAM &EditTextSource() { return OriginalGlobal<LPARAM>(0x46CEA8); }

} // namespace dialogs
} // namespace editor

#endif
