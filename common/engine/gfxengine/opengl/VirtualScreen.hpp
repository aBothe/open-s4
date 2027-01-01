/*
 * VirtualScreen.hpp - VirtualScreen: borderless fullscreen. The display mode of the desktop is never changed; the game
 * sees a screen of the mode it asked for, with its window at 0,0, and that picture is scaled into the desktop: the menus
 * over all of it, as the original's display mode showed them, the game keeping its shape, with black bars at two sides.
 * The static functions named like Windows functions answer for the game's window in
 * the game's coordinates while this is on, and are the Windows functions otherwise. No original counterpart.
 */
#pragma once

#include <stdint.h>
#include <windows.h>

namespace engine::gfxengine::opengl {

class VirtualScreen {
public:
    /* from SetDisplayMode: `window` covers the desktop and shows a screen of width x height */
    static void Enable(HWND window, uint32_t width, uint32_t height);
    static void Disable();
    /* whether the picture fills the desktop whatever its shape; set before the mode it belongs to */
    static void SetStretched(bool on) { stretched = on; }
    static bool Enabled() { return window != NULL; }
    static uint32_t Width() { return screenWidth; }
    static uint32_t Height() { return screenHeight; }
    /* where the picture lies in the desktop, in pixels */
    static RECT Picture();

    static BOOL GetCursorPos(POINT *point);
    static BOOL SetCursorPos(int x, int y);
    static BOOL ClientToScreen(HWND hwnd, POINT *point);
    static BOOL ScreenToClient(HWND hwnd, POINT *point);
    static BOOL GetClientRect(HWND hwnd, RECT *rectangle);
    static BOOL GetWindowRect(HWND hwnd, RECT *rectangle);
    /* the game sizes its window to the mode: the size is kept, the real window stays on the desktop */
    static BOOL SetWindowPos(HWND hwnd, HWND after, int x, int y, int width, int height, UINT flags);
    /* the position in a mouse message's lParam, from the window's pixels to the game's */
    static LPARAM MouseParameter(UINT message, LPARAM lParam);

private:
    static POINT ToGame(POINT desktop);
    static POINT ToDesktop(POINT game);

    static inline HWND window = NULL;
    static inline bool stretched = false;
    static inline uint32_t screenWidth = 0, screenHeight = 0;
    static inline int windowWidth = 0, windowHeight = 0;
};

} // namespace engine::gfxengine::opengl
