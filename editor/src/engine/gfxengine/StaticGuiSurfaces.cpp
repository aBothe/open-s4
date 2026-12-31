/* StaticGuiSurfaces.cpp - see StaticGuiSurfaces.hpp */
#include "engine/gfxengine/GfxImports.hpp"
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/StaticGuiSurfaces.hpp"
#include "engine/gfxengine/StaticGuiSurfaceEntry.hpp"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"

namespace engine::gfxengine {

/* the traces of this function have level 0 (GFX_TRACE is level 1) */
#define GFX_TRACE0(text) (engine::gfxengine::GfxImports::trace(0, text))

bool StaticGuiSurfaces::CreateOne(IGfxEngine *engine, int index, int32_t width, int32_t height)
{
    GfxGuiSurfaceDescription desc = {};
    desc.width = width;
    desc.height = height;
    desc.flags = 1; /* the original writes only the low byte; the rest is stack contents */
    return RebuiltGfxEngine::From(engine)->CreateGuiSurface(index, &desc) != -1;
}

/* 0x18C08A40 */
bool StaticGuiSurfaces::Create(IGfxEngine *engine)
{
    GFX_TRACE0("GFX ENGINE: Begin creating static gui surfaces...");
    uint8_t &guiMode = reinterpret_cast<uint8_t &>(RenderConfig().guiMode);
    const uint8_t savedGuiMode = guiMode;
    const bool flag40 = RenderConfig().Has(GraphicsFlags::Unknown40);
    guiMode = 1;

    if (flag40) {
        if (!CreateOne(engine, 0, RenderConfig().width, RenderConfig().height) ||
            !CreateOne(engine, 1, 0x400, 0x400)) {
            GFX_TRACE0("GFX ENGINE: Error while creating static editor gui surface!");
            return false;
        }
    } else {
        const int32_t width = RenderConfig().width;
        const int32_t height = RenderConfig().height;
        int sizeClass = 0;
        if (width > 800 || height > 600)
            sizeClass = 1;
        if (width > 1024 || height > 768)
            sizeClass++;
        for (int i = 0; i < StaticGuiSurfaceEntry::kCount; i++) {
            const StaticGuiSurfaceEntry &entry = StaticGuiSurfaceEntry::At(i);
            const StaticGuiSurfaceEntry::Size size = entry.size[sizeClass];
            if (entry.minimumClass > sizeClass + 1)
                continue;
            if (!CreateOne(engine, i, size.width, size.height)) {
                GFX_TRACE0("GFX ENGINE: Error while creating static gui surfaces!");
                return false;
            }
        }
    }

    GFX_TRACE0("GFX ENGINE: Static gui surfaces successfully created.");
    guiMode = savedGuiMode;
    return true;
}

} // namespace engine::gfxengine
