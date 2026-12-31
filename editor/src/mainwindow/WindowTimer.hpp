/* WindowTimer.hpp - the WM_TIMER case (0x113) of the map editor's window procedure 0x4086C0: the block 0x40BCAA to 0x40C015
 * (WindowTimer.cpp). Free function: the procedure has no class. The procedure returns 0 after it. */
#ifndef S4E_MAINWINDOW_WINDOWTIMER_HPP
#define S4E_MAINWINDOW_WINDOWTIMER_HPP

#include <windows.h>

namespace editor::mainwindow {

/* 0x40BCAA (the WM_TIMER case of 0x4086C0; the timer id in wParam and the callback in lParam are not read by the original).
 * Returns nothing: every exit of the original leaves eax = 0, so the caller returns 0 after this call. */
void HandleTimerMessage(HWND window, WPARAM wParam, LPARAM lParam);

} // namespace editor::mainwindow

#endif
