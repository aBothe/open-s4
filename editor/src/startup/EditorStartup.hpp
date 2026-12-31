/* EditorStartup.hpp - the entry of S4Editor.exe (0x405900, a WinMain): the registry checks, the language module, the
 * GfxEngine and its GfxManager, the main window and the message loop. See EditorStartup.cpp. */
#pragma once

#include <stdint.h>

#include <windows.h>

#include "msvc6.h"

namespace editor::startup {

/* 0x405900 (stdcall, four stack arguments: instance, previous instance, command line, show command; ret 0x10; returns the
 * wParam of the last message, or 0 when the editor does not run). The hook entry of editor\hooks\editor_startup.txt. */
int32_t CC_STDCALL EditorWinMain(HINSTANCE instance, HINSTANCE previousInstance, char *commandLine, int32_t showCommand);

/* false in the hybrid (S4EditorRebuild.dll): the texts come from the game's language DLL. The standalone exe sets it to true
 * before EditorWinMain: its own module then holds the menus, dialogs, strings and accelerators, and the language DLL only
 * the artwork (see mainwindow::ArtModule). */
bool &OwnResourceModule();

} // namespace editor::startup
