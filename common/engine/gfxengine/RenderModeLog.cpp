/* RenderModeLog.cpp - see RenderModeLog.hpp */
#include "engine/gfxengine/RenderModeLog.hpp"
#include "engine/gfxengine/GfxSpriteAtlas.hpp"
#include "util/Log.hpp"

/* GameStart.cpp */
void S4R_Log(const char *fmt, ...);

namespace engine::gfxengine {

void RenderModeLog::Update(bool landscapeHardware, bool objectHardware, int width, int height)
{
    static bool logged = false, lastLandscape, lastObject;
    static const char *lastAtlas;
    static int lastWidth, lastHeight;

    const char *const atlas = GfxSpriteAtlas::StateText();
    if (logged && landscapeHardware == lastLandscape && objectHardware == lastObject && atlas == lastAtlas &&
        width == lastWidth && height == lastHeight)
        return;
    logged = true;
    lastLandscape = landscapeHardware;
    lastObject = objectHardware;
    lastAtlas = atlas;
    lastWidth = width;
    lastHeight = height;
    S4R_Log("render mode: landscape %s, objects %s, sprite atlas %s, %d x %d",
            landscapeHardware ? "hardware" : "software", objectHardware ? "hardware" : "software", atlas, width, height);
}

} // namespace engine::gfxengine
