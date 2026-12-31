/* WindowMouse.hpp - the mouse messages (0x200 to 0x233) of the window procedure of the editor's main window, 0x4086C0
 * (see WindowMouse.cpp; the switch at 0x40C016 and its blocks). */
#ifndef S4E_MAINWINDOW_WINDOWMOUSE_HPP
#define S4E_MAINWINDOW_WINDOWMOUSE_HPP

#include <windows.h>

namespace editor::mainwindow {

/* The mouse part of 0x4086C0 (the switch at 0x40C016): WM_MOUSEMOVE (0x200), WM_LBUTTONDOWN (0x201), WM_LBUTTONUP (0x202),
 * WM_RBUTTONDOWN (0x204), WM_RBUTTONUP (0x205) and WM_DROPFILES (0x233). Returns true and sets result (0 in every block
 * of the original) when the message is handled. Returns false for the other messages: the caller calls DefWindowProc. */
bool HandleMouseMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam, LRESULT &result);

} // namespace editor::mainwindow

#endif
