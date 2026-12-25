/* RenderConfigurationCheck.cpp - see RenderConfigurationCheck.hpp */
#include "s4.h"
#include "engine/gfxengine/RenderConfigurationCheck.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/opengl/DirectDrawBackend.hpp"
#include <stdlib.h>

namespace {

constexpr uint32_t kResolutionModeCount = 5;

/* the sizes of the resolution modes (the switch of 0x18C10520); the last entry is the default for an illegal mode */
struct ResolutionEntry {
    int32_t width, height;
};
constexpr ResolutionEntry kResolutions[kResolutionModeCount + 1] = {
    {640, 480}, {800, 600}, {1024, 768}, {1280, 1024}, {1600, 1200}, {800, 600},
};

/* the mode whose size the user may replace (the 1920x1080 patch of GfxEngine.dll replaced this one) */
constexpr uint32_t kCustomMode = 2;

/* S4REBUILD_MODE2=WIDTHxHEIGHT (for example 1920x1080) replaces the size of mode 2; anything else is ignored */
void ApplyCustomSize(int32_t &width, int32_t &height)
{
    char text[32];
    const DWORD length = GetEnvironmentVariableA("S4REBUILD_MODE2", text, sizeof text);
    if (length == 0 || length >= sizeof text)
        return;
    char *end = nullptr;
    const long w = strtol(text, &end, 10);
    if (w <= 0 || (*end != 'x' && *end != 'X'))
        return;
    const long h = strtol(end + 1, &end, 10);
    if (h <= 0 || *end != '\0')
        return;
    width = static_cast<int32_t>(w);
    height = static_cast<int32_t>(h);
}

} /* namespace */

namespace engine::gfxengine {

void RenderConfigurationCheck::ResolutionSize(uint32_t mode, int32_t &width, int32_t &height)
{
    const uint32_t i = mode < kResolutionModeCount ? mode : kResolutionModeCount;
    if (i == kResolutionModeCount)
        GFX_TRACE("GFX ENGINE: Illegal resolution requested! Default resolution assumed: 800x600.");
    width = kResolutions[i].width;
    height = kResolutions[i].height;
    if (i == kCustomMode)
        ApplyCustomSize(width, height);
}

/* 0x18C10520 */
bool RenderConfigurationCheck::Run(engine::SGfxRenderConfiguration *cfg)
{
    /* the three flags are read as bytes, as the original does */
    const uint8_t *bytes = reinterpret_cast<const uint8_t *>(cfg);
    const uint8_t &fullscreen = bytes[1];
    const uint8_t &guiMode = bytes[2];
    const uint8_t &isNT4 = bytes[3];

    /* rebuild difference: the OpenGL backend has no Direct3D, so a request for hardware rendering is a software
     * request (without this the engine refuses the configuration and the game falls back to 800x600) */
    if (isNT4 != 0 || (opengl::DirectDrawBackend::Enabled() && !opengl::DirectDrawBackend::HardwareEnabled()))
        cfg->Set(engine::GfxConfigFlags::LandscapeHw | engine::GfxConfigFlags::ObjectHw, false);

    GFX_TRACE("GFX ENGINE: ---------------------");
    GFX_TRACE("GFX ENGINE: Requested render configuration is:");
    GFX_TRACE("GFX ENGINE: Hardware(Lsc): %d", cfg->Has(engine::GfxConfigFlags::LandscapeHw) ? 1 : 0);
    GFX_TRACE("GFX ENGINE: Hardware(Obj): %d", cfg->Has(engine::GfxConfigFlags::ObjectHw) ? 1 : 0);
    GFX_TRACE("GFX ENGINE: HQTextQuality: %d", cfg->Has(engine::GfxConfigFlags::TextureHq) ? 1 : 0);
    GFX_TRACE("GFX ENGINE: Filtering:     %d", cfg->Has(engine::GfxConfigFlags::Filtering) ? 1 : 0);
    GFX_TRACE("GFX ENGINE: Fullscreen:    %d", fullscreen);
    GFX_TRACE("GFX ENGINE: DD3-Interface: %d", isNT4);
    GFX_TRACE("GFX ENGINE: GUI only mode: %d", guiMode);
    GFX_TRACE("GFX ENGINE: Resolution:    %d", static_cast<int>(cfg->mode));
    GFX_TRACE("GFX ENGINE: Width:         %d", cfg->width);
    GFX_TRACE("GFX ENGINE: Height:        %d", cfg->height);
    GFX_TRACE("GFX ENGINE: X:             %d", cfg->x);
    GFX_TRACE("GFX ENGINE: Y:             %d", cfg->y);
    GFX_TRACE("GFX ENGINE: hWnd:          %d", cfg->hwnd);
    GFX_TRACE("GFX ENGINE: ---------------------");

    if (fullscreen != 0) {
        const uint32_t mode = static_cast<uint32_t>(cfg->mode);
        cfg->y = 0;
        cfg->x = 0;
        int32_t width, height;
        ResolutionSize(mode, width, height);
        cfg->width = width;
        cfg->height = height;
    }
    if (cfg->width < 1)
        cfg->width = 1;
    if (cfg->height < 1)
        cfg->height = 1;
    GFX_TRACE("GFX ENGINE: Set window setup: x:%d y:%d excl:%d width:%d height:%d", cfg->x, cfg->y, fullscreen,
              cfg->width, cfg->height);
    return true;
}

/* 0x18C0FE60: IGfxEngine::CheckRenderConfiguration. Run corrects the configuration first (this is the copy the original
 * passes to it). The landscape bit selects the renderer (the engine's hardware or software availability). The device must
 * be set up; GetCaps and the two surface queries give the free video memory; the display modes are enumerated (isNT4:
 * the DirectDraw object, else the render target); in fullscreen the resolution must be possible. The original returns
 * al, so the result is a bool. */
bool RenderConfigurationCheck::CheckRenderConfiguration(engine::IGfxEngine *self, engine::SGfxRenderConfiguration cfg)
{
    const int32_t mode = static_cast<int32_t>(cfg.mode);
    if (mode < 0 || mode >= static_cast<int32_t>(kResolutionModeCount))
        return false;

    Run(&cfg);

    RebuiltGfxEngine *gfx = RebuiltGfxEngine::From(self);
    const bool landscapeHw = cfg.Has(engine::GfxConfigFlags::LandscapeHw);
    const bool renderer = landscapeHw ? gfx->IsHardwareRenderingPossible() : gfx->IsSoftwareRenderingPossible();
    if (!renderer) {
        GFX_TRACE("GFX ENGINE: The requested renderer is not available!");
        return false;
    }

    if (!RebuiltGfxEngine::EnumerateModesFor(mode))
        return false;

    /* the resolution is possible, or the window is not fullscreen */
    const uint8_t *configBytes = reinterpret_cast<const uint8_t *>(&RenderConfig());
    return GfxDevice::Current()->resolutionPossible[mode] != 0 || configBytes[1] == 0;
}

/* the hook of 0x18C0FE60: the engine and the configuration are pushed by the caller (stdcall, ret 0x2C) */
bool CC_STDCALL S4R_RenderConfigurationCheck_CheckRenderConfiguration(engine::IGfxEngine *self,
                                                                      engine::SGfxRenderConfiguration cfg)
{
    return RenderConfigurationCheck::CheckRenderConfiguration(self, cfg);
}

} // namespace engine::gfxengine
