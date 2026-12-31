/*
 * ScaledCursor.hpp - ScaledCursor: the mouse cursor on the virtual screen. Windows draws it on the desktop at its own
 * size, so a copy of the engine's cursor is made at the scale of the picture and set instead. No original counterpart.
 */
#pragma once

#include <windows.h>

namespace engine::gfxengine::opengl {

class ScaledCursor {
public:
    /* the cursor to show for `cursor`: a scaled copy on the virtual screen, else `cursor`. `cursor` is kept */
    static HCURSOR For(HCURSOR cursor);
    /* the scale changed: the kept cursor is set again as the cursor and the class cursor of `window` */
    static void Refresh(HWND window);

private:
    static HCURSOR Scale(HCURSOR cursor, int width, int height);

    static inline HCURSOR current = NULL;
};

} // namespace engine::gfxengine::opengl
