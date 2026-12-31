/* EditorStartup.hpp - the entry of S4Editor.exe (0x405900, a WinMain): the registry checks, the language module, the
 * GfxEngine and its GfxManager, the main window and the message loop. See EditorStartup.cpp. */
#ifndef S4E_STARTUP_EDITORSTARTUP_HPP
#define S4E_STARTUP_EDITORSTARTUP_HPP

#include <stdint.h>

#include <windows.h>

#include "msvc6.h"

namespace editor::startup {

/* 0x405900 (stdcall, four stack arguments: instance, previous instance, command line, show command; ret 0x10; returns the
 * wParam of the last message, or 0 when the editor does not run). The hook entry of editor\hooks\editor_startup.txt. */
int32_t CC_STDCALL EditorWinMain(HINSTANCE instance, HINSTANCE previousInstance, char *commandLine, int32_t showCommand);

} // namespace editor::startup

#endif
