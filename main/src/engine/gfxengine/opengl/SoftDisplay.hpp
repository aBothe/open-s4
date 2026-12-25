/*
 * SoftDisplay.hpp - SoftDisplay: the screen as the software DirectDraw sees it: the game window, the display mode, the
 * primary surface and when it is shown. One instance. No original counterpart.
 */
#ifndef S4R_ENGINE_GFXENGINE_OPENGL_SOFTDISPLAY_HPP
#define S4R_ENGINE_GFXENGINE_OPENGL_SOFTDISPLAY_HPP

#include <windows.h>
#include "engine/gfxengine/opengl/GlPresenter.hpp"

namespace engine::gfxengine::opengl {

class SoftSurface;

class SoftDisplay {
public:
    static SoftDisplay &Instance();

    /* the DirectDraw objects alive; the display mode is restored when the last one goes */
    void AddDirectDraw() { ++directDraws; }
    void RemoveDirectDraw();

    void SetCooperativeLevel(HWND hwnd, bool fullscreen);
    bool SetDisplayMode(uint32_t width, uint32_t height);
    /* the window of a clipper, used while SetCooperativeLevel has given none */
    void SetClipperWindow(HWND hwnd);
    HWND Window() const { return window; }
    uint32_t Width() const;
    uint32_t Height() const;

    void SetPrimary(SoftSurface *surface) { primary = surface; }
    void Forget(const SoftSurface *surface);
    /* a surface was written; shows the primary surface now, or at the end of the frame */
    void Written(const SoftSurface *surface);
    void BeginFrame() { ++frameDepth; }
    void EndFrame();
    void Show();

private:
    void CoverScreen();
    bool ChangeMode();
    /* the window's messages are watched for alt-tab: exclusive DirectDraw minimizes and gives the desktop back */
    void Watch();
    void Unwatch();
    void Activate(bool on);
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

    HWND window = NULL;
    SoftSurface *primary = NULL;
    GlPresenter presenter;
    HWND watched = NULL;
    WNDPROC gameProc = NULL;
    uint32_t modeWidth = 0, modeHeight = 0;
    bool active = true;
    int directDraws = 0;
    int frameDepth = 0;
    bool dirty = false;
    bool fullscreen = false;
    bool modeChanged = false;
};

} // namespace engine::gfxengine::opengl

#endif
