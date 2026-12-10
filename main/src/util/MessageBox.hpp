/* util/MessageBox.hpp - the message boxes of the rebuilt code, with one switch for the tests */
#ifndef S4R_UTIL_MESSAGEBOX_HPP
#define S4R_UTIL_MESSAGEBOX_HPP

#include "msvc6.h"

namespace util {
/* MessageBoxA with the same arguments. Every message is also written to the log; the dialog is shown unless the
 * environment variable S4REBUILD_QUIET is set (tools\test\run.ps1 sets it), then the answer is the default one:
 * IDYES for MB_YESNO, IDOK otherwise. */
int ShowMessage(HWND owner, const char *text, const char *caption, UINT flags);
}

#endif
