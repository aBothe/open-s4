/* RenderConfigurationCheck.cpp - see RenderConfigurationCheck.hpp */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/RenderConfigurationCheck.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"

namespace engine::gfxengine {

/* 0x18C10520 */
bool RenderConfigurationCheck::Run(engine::SGfxRenderConfiguration *cfg)
{
    /* the three flags are read as bytes, as the original does */
    const uint8_t &fullscreen = reinterpret_cast<const uint8_t &>(cfg->fullscreen);
    const uint8_t &guiMode = reinterpret_cast<const uint8_t &>(cfg->guiMode);
    const uint8_t &isNT4 = reinterpret_cast<const uint8_t &>(cfg->isNT4);

    if (isNT4 != 0)
        cfg->Set(GraphicsFlags::LandscapeHardware, false);

    GFX_TRACE("GFX ENGINE: ---------------------");
    GFX_TRACE("GFX ENGINE: Requested render configuration is:");
    GFX_TRACE("GFX ENGINE: Hardware(Lsc): %d", cfg->Has(GraphicsFlags::LandscapeHardware) ? 1 : 0);
    GFX_TRACE("GFX ENGINE: Hardware(Obj): %d", cfg->Has(GraphicsFlags::LandscapeAndObjectHardware) ? 1 : 0);
    GFX_TRACE("GFX ENGINE: HQTextQuality: %d", cfg->Has(GraphicsFlags::HighTextureQuality) ? 1 : 0);
    GFX_TRACE("GFX ENGINE: Filtering:     %d", cfg->Has(GraphicsFlags::TextureFiltering) ? 1 : 0);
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
        cfg->y = 0;
        cfg->x = 0;
        if (!ScreenMode::IsLegal(cfg->mode))
            GFX_TRACE("GFX ENGINE: Illegal resolution requested! Default resolution assumed: 800x600.");
        const ScreenMode mode = ScreenMode::Of(cfg->mode);
        cfg->width = mode.width;
        cfg->height = mode.height;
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
    const engine::ScreenMode::Id mode = cfg.mode;
    if (!engine::ScreenMode::IsLegal(mode))
        return false;

    Run(&cfg);

    RebuiltGfxEngine *gfx = RebuiltGfxEngine::From(self);
    const bool landscapeHw = cfg.Has(GraphicsFlags::LandscapeHardware);
    const bool renderer = landscapeHw ? gfx->IsHardwareRenderingPossible() : gfx->IsSoftwareRenderingPossible();
    if (!renderer) {
        GFX_TRACE("GFX ENGINE: The requested renderer is not available!");
        return false;
    }

    if (!RebuiltGfxEngine::EnumerateModesFor(mode))
        return false;

    /* the resolution is possible, or the window is not fullscreen */
    return GfxDevice::Current()->resolutionPossible[mode] != 0 || reinterpret_cast<const uint8_t &>(RenderConfig().fullscreen) == 0;
}

/* the hook of 0x18C0FE60: the engine and the configuration are pushed by the caller (stdcall, ret 0x2C) */
bool CC_STDCALL S4R_RenderConfigurationCheck_CheckRenderConfiguration(engine::IGfxEngine *self,
                                                                      engine::SGfxRenderConfiguration cfg)
{
    return RenderConfigurationCheck::CheckRenderConfiguration(self, cfg);
}

} // namespace engine::gfxengine
