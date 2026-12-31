/*
 * GfxViewState.cpp - 0x18C05420 of GfxEngine.dll: the swap between the main view and the camera view.
 */
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/GfxViewState.hpp"
#include "engine/gfxengine/GfxCameraRect.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxScrollState.hpp"
#include "engine/gfxengine/GfxViewSize.hpp"

__attribute__((used)) uint32_t S4R_renderMask = 0xFFFF0000u;
__attribute__((used)) float S4R_viewWidthFloat = 24.0f;

namespace engine::gfxengine {

namespace {

template <typename T>
inline void Exchange(T &a, T &b)
{
    const T value = a;
    a = b;
    b = value;
}

} /* namespace */

void GfxViewState::Swap(uint32_t toCamera)
{
    GfxCameraRect &camera = GfxCameraRect::Instance();
    if (static_cast<uint8_t>(toCamera) != 0) {
        SetPair408F4(camera.x, camera.y);
        const int32_t x = camera.x;
        const int32_t y = camera.y;
        OriginX() = x;
        OriginY() = y;
        Table76738() = GFX_ADDR(S4R_cameraLift);
        TwentyFourthPointer() = reinterpret_cast<uintptr_t>(&CameraViewState::CameraTriangleTwentyFourth());
    } else {
        SetPair408F4(0, 0);
        OriginY() = 0;
        OriginX() = 0;
        Table76738() = GFX_ADDR(S4R_mainLift);
        TwentyFourthPointer() = reinterpret_cast<uintptr_t>(&GfxHardwareState::CacheDivisor());
    }

    GfxScrollState &scroll = GfxScrollState::Main();
    GfxScrollState &cameraScroll = GfxScrollState::Camera();
    Exchange(scroll.x, cameraScroll.x);
    Exchange(scroll.y, cameraScroll.y);
    Exchange(scroll.fracX, cameraScroll.fracX);
    Exchange(scroll.fracY, cameraScroll.fracY);

    Exchange(GfxViewSize::Main().width, GfxViewSize::Camera().width);
    Exchange(GfxViewSize::Main().height, GfxViewSize::Camera().height);

    /* the screen rectangle of the render configuration against the camera window */
    engine::SGfxRenderConfiguration &cfg = RenderConfig();
    Exchange(cfg.x, camera.x);
    Exchange(cfg.y, camera.y);
    Exchange(cfg.width, camera.width);
    Exchange(cfg.height, camera.height);

    Exchange(LeftBorder(), CameraLeftBorder());
    Exchange(TriangleScaleBits(), CameraTriangleScaleBits());
    Exchange(HeightScaleBits(), CameraHeightScaleBits());
}

int32_t CC_CDECL S4R_GfxViewState_SetPair408F4(int32_t x, int32_t y)
{
    return GfxViewState::SetPair408F4(x, y);
}

} /* namespace engine::gfxengine */
