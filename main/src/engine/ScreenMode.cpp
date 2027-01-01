/* ScreenMode.cpp - see ScreenMode.hpp */
#include "msvc6.h"
#include "engine/ScreenMode.hpp"
#include "config/CConfigManager.hpp"

namespace engine {

ScreenMode ScreenMode::Of(Id id)
{
    /* the original's table (0x665B40 in S4_Main.exe, and the switch of 0x18C10520 in GfxEngine.dll) */
    static constexpr ScreenMode kModes[kCount] = {
        {k640x480, 640, 480},       {kMenu800x600, 800, 600},     {k1024x768, 1024, 768},
        {k1280x1024, 1280, 1024},   {kConfigured, 1600, 1200},
    };
    if (!IsLegal(id))
        return {id, kModes[kMenu800x600].width, kModes[kMenu800x600].height};

    ScreenMode mode = kModes[id];
    if (id == kConfigured) {
        const int32_t width = ::config::CConfigManager::WindowWidth();
        const int32_t height = ::config::CConfigManager::WindowHeight();
        if (width >= kModes[kMenu800x600].width && height >= kModes[kMenu800x600].height) {
            mode.width = width;
            mode.height = height;
        }
    }
    return mode;
}

} // namespace engine
