/* ViewAndFileCommandGlobals.hpp - globals and GfxEngine.dll import slots of S4Editor.exe used by the command handlers of
 * ViewAndFileCommands.hpp and not declared elsewhere in this folder. Names come from their use; a guess is marked. */
#ifndef S4E_MAINWINDOW_VIEWANDFILECOMMANDGLOBALS_HPP
#define S4E_MAINWINDOW_VIEWANDFILECOMMANDGLOBALS_HPP

#include <stdint.h>
#include <windows.h>

#include "Original.hpp"
#include "msvc6.h"
#include "views/CursorPreview.hpp"

namespace editor::mainwindow {

/* 0x46CDE8: 1 while a command shows a dialog (guess) */
inline int32_t &CommandDialogOpen() { return OriginalGlobal<int32_t>(0x46CDE8); }

/* 0x46CDD0: set to 1 once a map was opened or saved under a name (guess) */
inline int32_t &MapHasFileName() { return OriginalGlobal<int32_t>(0x46CDD0); }

/* 0x463A00: the path of the map to open */
inline char *PendingMapPath() { return &OriginalGlobal<char>(0x463A00); }

/* 0x46CD98, 0x46CD9C: the mouse position in the window's client area */
inline int32_t &MouseClientX() { return OriginalGlobal<int32_t>(0x46CD98); }
inline int32_t &MouseClientY() { return OriginalGlobal<int32_t>(0x46CD9C); }

/* 0x46CE54: the picture under the cursor; may be null */
inline views::CursorPreview *CursorPicture() { return OriginalGlobal<views::CursorPreview *>(0x46CE54); }

/* 0x46CDC4: the pen whose width is the zoom level's triangle size */
inline HPEN &ZoomPen() { return OriginalGlobal<HPEN>(0x46CDC4); }

/* 0x46CDB4: the tool selection window (dialog 117); null while it is closed */
inline HWND &ToolSelectionWindow() { return OriginalGlobal<HWND>(0x46CDB4); }

/* 0x46CE64: the window that gets the save command after a load while 0x46CE5E is set (guess) */
inline HWND &SaveCommandWindow() { return OriginalGlobal<HWND>(0x46CE64); }

/* GfxEngine.dll IGfxEngine (stdcall, the engine first), read from the import slots at each use */
inline void ForceMiniMapRefresh(void *engine) { OriginalGlobal<void(CC_STDCALL *)(void *)>(0x4450C8)(engine); }
inline void SetTriangleSize(void *engine, int32_t size) {
    OriginalGlobal<void(CC_STDCALL *)(void *, int32_t)>(0x445080)(engine, size);
}

} // namespace editor::mainwindow

#endif
