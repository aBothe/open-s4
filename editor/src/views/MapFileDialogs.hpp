/* MapFileDialogs.hpp - the open and save boxes for map files (0x428020 and 0x428300). Free functions: no object is
 * passed. */
#ifndef S4E_VIEWS_MAPFILEDIALOGS_HPP
#define S4E_VIEWS_MAPFILEDIALOGS_HPP

#include <windows.h>

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace views {

/* 0x428020 (cdecl, five arguments: the path (in: proposed, out: chosen), the owner window, the module of the strings,
 * the extension, the filter index; ret; returns the result of GetOpenFileNameA) */
BOOL CC_CDECL S4R_ShowOpenMapDialog(char *path, HWND owner, HINSTANCE strings, const char *extension, DWORD filterIndex);
/* 0x428300, the same arguments, with GetSaveFileNameA */
BOOL CC_CDECL S4R_ShowSaveMapDialog(char *path, HWND owner, HINSTANCE strings, const char *extension, DWORD filterIndex);

} // namespace views
} // namespace editor

#endif
