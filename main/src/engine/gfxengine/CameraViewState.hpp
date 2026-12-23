/*
 * CameraViewState.hpp - the GfxEngine globals of the view, the scroll and the camera window that the view and camera
 * exports (RebuiltGfxEngine_Camera.cpp) set. The names come from their use.
 */
#ifndef S4R_ENGINE_GFXENGINE_CAMERAVIEWSTATE_HPP
#define S4R_ENGINE_GFXENGINE_CAMERAVIEWSTATE_HPP

#include <stddef.h>
#include "msvc6.h"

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

    static Extent &View() { return GAME_VAR(Extent, 0x18C38FF8); }
    static Extent &CameraView() { return GAME_VAR(Extent, 0x18C39000); }
    static Scroll &ViewScroll() { return GAME_VAR(Scroll, 0x18C39014); }
    static Scroll &CameraScroll() { return GAME_VAR(Scroll, 0x18C39030); }
    static Window &CameraWindow() { return GAME_VAR(Window, 0x18C39040); }
    static Point &CameraBase() { return GAME_VAR(Point, 0x18C40C18); } /* read by the getters 0x18C08BE0 and 0x18C08BF0 */
    static int32_t &CameraMaxWidth() { return GAME_VAR(int32_t, 0x18C333E4); } /* EnableCameraWindow's bounds */
    static int32_t &CameraMaxHeight() { return GAME_VAR(int32_t, 0x18C333E8); }
    static uint8_t &CameraWindowFlag() { return GAME_VAR(uint8_t, 0x18C39093); }
    static int32_t &CameraMode() { return GAME_VAR(int32_t, 0x18C386E8); } /* 1: the height is half the width */

    /* change flags */
    static uint8_t &ViewChanged() { return GAME_VAR(uint8_t, 0x18C3906A); }
    static uint8_t &WorldChanged() { return GAME_VAR(uint8_t, 0x18C3906C); }
    static uint8_t &ScrollDirty() { return GAME_VAR(uint8_t, 0x18C3906E); }
    static uint8_t &CameraScrollDirty() { return GAME_VAR(uint8_t, 0x18C3906F); }

    /* the rows the delta draw redraws, and per row the highest changed cell height */
    static int32_t &RowMin() { return GAME_VAR(int32_t, 0x18C39080); }
    static int32_t &RowMax() { return GAME_VAR(int32_t, 0x18C39084); }
    static uint8_t &RowMaxHeight(int32_t row)
    { return *reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(0x18C76790) + row); }

    static void MarkRowChanged(int32_t row, uint8_t height)
    {
        if (height > RowMaxHeight(row))
            RowMaxHeight(row) = height;
        if (row < RowMin())
            RowMin() = row;
        if (row > RowMax())
            RowMax() = row;
        WorldChanged() = 1;
    }

    /* the triangle scale: float(view size) * ScaleConstant() */
    static float &TriangleScale() { return GAME_VAR(float, 0x18C39060); }
    static float &CameraTriangleScale() { return GAME_VAR(float, 0x18C39064); }
    static float ScaleConstant() { return GAME_VAR(float, 0x18C33458); } /* 2/3 / 2^20 */
    static float &ViewWidthFloat() { return GAME_VAR(float, 0x18C3A508); }
    static float &CameraWidthFloat() { return GAME_VAR(float, 0x18C3A50C); }
    static int32_t &TriangleTwentyFourth() { return GAME_VAR(int32_t, 0x18C3A028); } /* view width / 24 */
    static int32_t &CameraTriangleTwentyFourth() { return GAME_VAR(int32_t, 0x18C3A02C); }
    static uint32_t &RenderMask() { return GAME_VAR(uint32_t, 0x18C3A030); }         /* set to 0xFFFF0000 */
    static uint32_t &TriangleScaleCopy() { return GAME_VAR(uint32_t, 0x18C407A0); } /* the scale's bits */

    /* ShowCachePage's page and the two bits of its flags */
    static uint32_t &CachePage() { return GAME_VAR(uint32_t, 0x18C3907C); }
    static uint8_t &CachePageBit0() { return GAME_VAR(uint8_t, 0x18C39090); }
    static uint8_t &CachePageBit1() { return GAME_VAR(uint8_t, 0x18C39091); }

    /* DrawRectangle's rectangle and colour */
    static RECT *&Rectangle() { return GAME_VAR(RECT *, 0x18C3905C); }
    static uint16_t &RectangleColor() { return GAME_VAR(uint16_t, 0x18C39068); }
};

static_assert(sizeof(CameraViewState::Extent) == 0x39000 - 0x38FF8, "CameraViewState::Extent");
static_assert(sizeof(CameraViewState::Scroll) == 0x39024 - 0x39014, "CameraViewState::Scroll");
static_assert(offsetof(CameraViewState::Scroll, fracX) == 0x08, "CameraViewState::Scroll::fracX");
static_assert(sizeof(CameraViewState::Window) == 0x39050 - 0x39040, "CameraViewState::Window");
static_assert(offsetof(CameraViewState::Window, width) == 0x08, "CameraViewState::Window::width");
static_assert(offsetof(CameraViewState::Window, height) == 0x0C, "CameraViewState::Window::height");

} /* namespace engine::gfxengine */

#endif
