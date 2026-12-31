/* WindowProcedure.hpp - 0x4086C0 of S4Editor.exe: the window procedure of the editor's second window class (see
 * application\EditorApplicationWindowClass.cpp). The timer and mouse messages are in WindowTimer and WindowMouse. */
#ifndef S4E_MAINWINDOW_WINDOWPROCEDURE_HPP
#define S4E_MAINWINDOW_WINDOWPROCEDURE_HPP

#include <windows.h>

namespace editor::mainwindow {

/* 0x4086C0 (stdcall, four arguments; ret 0x10; the result is returned in eax). Free function: the procedure has no class. */
LRESULT CALLBACK WindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

} // namespace editor::mainwindow

#endif
