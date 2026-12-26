/*
 * CameraViewState.hpp - the GfxEngine globals of the view, the scroll and the camera window that the view and camera
 * exports (RebuiltGfxEngine_Camera.cpp) set. The names come from their use.
 */
#ifndef S4R_ENGINE_GFXENGINE_CAMERAVIEWSTATE_HPP
#define S4R_ENGINE_GFXENGINE_CAMERAVIEWSTATE_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxGuiScreenRects.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include <stddef.h>
#include "msvc6.h"
#include "engine/gfxengine/DeltaRows.hpp"
#include "engine/gfxengine/GfxHardwareState.hpp"

namespace engine::gfxengine {

class CameraViewState {
public:
    /* the size of a view in 16.16 fixed point: the triangle width, and the height (half of it in camera mode 1) */
    struct Extent {
        int32_t width;
        int32_t height;
    };

    /* a scroll position split per axis: the quotient of (v << 15) by half of the view size, and the remainder >> 15 */
    struct Scroll {
        int32_t x, y;
        int32_t fracX, fracY;

        void Set(int32_t px, int32_t py, const Extent &view)
        {
            const int32_t halfWidth = view.width / 2;
            const int32_t halfHeight = view.height / 2;
            x = Fixed(px) / halfWidth;
            y = Fixed(py) / halfHeight;
            fracX = (Fixed(px) % halfWidth) >> 15; /* sar edx, 0xF */
            fracY = (Fixed(py) % halfHeight) >> 15;
        }
        static int32_t Fixed(int32_t v) { return static_cast<int32_t>(static_cast<uint32_t>(v) << 15); }
    };

    struct Point {
        int32_t x, y;
    };

    /* the camera window on the screen (EnableCameraWindow) */
    struct Window {
        Point origin;
        int32_t width, height; /* also camera::CameraWidth() and camera::CameraHeight() */
    };

    static Extent &View() { return GAME_VAR(Extent, (GFX_ADDR(S4R_viewState) + 0x8)); }
    static Extent &CameraView() { return GAME_VAR(Extent, (GFX_ADDR(S4R_viewState) + 0x10)); }
    static Scroll &ViewScroll() { return GAME_VAR(Scroll, (GFX_ADDR(S4R_viewState) + 0x24)); }
    static Scroll &CameraScroll() { return GAME_VAR(Scroll, (GFX_ADDR(S4R_viewState) + 0x40)); }
    static Window &CameraWindow() { return GAME_VAR(Window, (GFX_ADDR(S4R_viewState) + 0x50)); }
    /* the first dword of CameraWindow (0x18C39040), read as a number by the column code (GUESS) */
    static uint32_t &CameraWindowWord() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_viewState) + 0x50)); }
    static Point &CameraBase() { return reinterpret_cast<Point &>(s_guiScreenRects[9]); } /* read by the getters 0x18C08BE0 and 0x18C08BF0 */
    static const int32_t &CameraMaxWidth() { return constants::kCameraMaxWidth; } /* EnableCameraWindow's bounds */
    static const int32_t &CameraMaxHeight() { return constants::kCameraMaxHeight; }
    static uint8_t &CameraWindowFlag() { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_viewState) + 0xA3)); }
    /* the change flags (ViewChanged, Scrolled, CameraScrolled) are GfxFrameState's; the delta row range (Min, Max) and
     * its redraw byte (Changed) are DeltaRows' */
    /* per row the highest changed cell height */
    static uint8_t &RowMaxHeight(int32_t row)
    { return *reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(GFX_ADDR(S4R_rowMaxHeights)) + row); }

    static void MarkRowChanged(int32_t row, uint8_t height)
    {
        if (height > RowMaxHeight(row))
            RowMaxHeight(row) = height;
        if (row < DeltaRows::Min())
            DeltaRows::Min() = row;
        if (row > DeltaRows::Max())
            DeltaRows::Max() = row;
        DeltaRows::Changed() = 1;
    }

    /* the triangle scale: float(view size) * ScaleConstant() */
    static float &TriangleScale() { return GAME_VAR(float, (GFX_ADDR(S4R_viewState) + 0x70)); }
    static float &CameraTriangleScale() { return GAME_VAR(float, (GFX_ADDR(S4R_viewState) + 0x74)); }
    static const float &ScaleConstant() { return constants::kCameraScale; } /* 2/3 / 2^20 */
    /* ViewWidthFloat is MapViewGeometry's (0x18C3A508) */
    static float &CameraWidthFloat() { static float value = 24.0f; return value; }
    static int32_t &TriangleTwentyFourth() { return reinterpret_cast<int32_t &>(GfxHardwareState::CacheDivisor()); } /* view width / 24 */
    static int32_t &CameraTriangleTwentyFourth() { static int32_t value = 0x10000; return value; }
    /* RenderMask (0x18C3A030) is GfxHardwareState::CacheMask() */
    static uint32_t &TriangleScaleCopy() { return GAME_VAR(uint32_t, GFX_ADDR(S4R_scaleCopy)); } /* the scale's bits */

    /* ShowCachePage's page and the two bits of its flags */
    static uint32_t &CachePage() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_viewState) + 0x8C)); }
    static uint8_t &CachePageBit0() { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_viewState) + 0xA0)); }
    static uint8_t &CachePageBit1() { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_viewState) + 0xA1)); }

    /* the selection rectangle that the game hands to IGfxEngine::DrawRectangle (two opposite corners, null without one)
     * and its colour in the surface's format */
    static RECT *&SelectionRectangle() { return GAME_VAR(RECT *, (GFX_ADDR(S4R_viewState) + 0x6C)); }
    static uint16_t &SelectionRectangleColour() { return GAME_VAR(uint16_t, (GFX_ADDR(S4R_viewState) + 0x78)); }
};

static_assert(sizeof(CameraViewState::Extent) == 0x39000 - 0x38FF8, "CameraViewState::Extent");
static_assert(sizeof(CameraViewState::Scroll) == 0x39024 - 0x39014, "CameraViewState::Scroll");
static_assert(offsetof(CameraViewState::Scroll, fracX) == 0x08, "CameraViewState::Scroll::fracX");
static_assert(sizeof(CameraViewState::Window) == 0x39050 - 0x39040, "CameraViewState::Window");
static_assert(offsetof(CameraViewState::Window, width) == 0x08, "CameraViewState::Window::width");
static_assert(offsetof(CameraViewState::Window, height) == 0x0C, "CameraViewState::Window::height");

} /* namespace engine::gfxengine */

#endif
