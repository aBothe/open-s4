/* RenderConfigurationCheck.cpp - see RenderConfigurationCheck.hpp */
#include "s4.h"
#include "engine/gfxengine/RenderConfigurationCheck.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"

namespace {

constexpr uint32_t kResolutionModeCount = 5;

/* the imm32 operand at a code address of the original (the resolution table reads its immediates from the code) */
inline int32_t &CodeImmediate(uint32_t address) { return GAME_VAR(int32_t, address); }

} /* namespace */

namespace engine::gfxengine {

void RenderConfigurationCheck::ResolutionSize(uint32_t mode, int32_t &width, int32_t &height)
{
    /* the addresses of the imm32 of "mov ebp, width" and "mov ebx, height"; the last pair is the default */
    static const uint32_t kImmediates[6][2] = {
        {0x18C10676, 0x18C1067B}, {0x18C10682, 0x18C10687}, {0x18C1068E, 0x18C10693},
        {0x18C1069A, 0x18C1069F}, {0x18C106A6, 0x18C106AB}, {0x18C106B9, 0x18C106BE},
    };
    const uint32_t i = mode <= 4 ? mode : 5;
    if (i == 5)
        GFX_TRACE("GFX ENGINE: Illegal resolution requested! Default resolution assumed: 800x600.");
    width = CodeImmediate(kImmediates[i][0]);
    height = CodeImmediate(kImmediates[i][1]);
}

/* 0x18C10520 */
bool RenderConfigurationCheck::Run(engine::SGfxRenderConfiguration *cfg)
{
    /* the three flags are read as bytes, as the original does */
    const uint8_t *bytes = reinterpret_cast<const uint8_t *>(cfg);
    const uint8_t &fullscreen = bytes[1];
    const uint8_t &guiMode = bytes[2];
    const uint8_t &isNT4 = bytes[3];

    if (isNT4 != 0)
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
