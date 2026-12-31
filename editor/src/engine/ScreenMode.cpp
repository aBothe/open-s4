/* ScreenMode.cpp - the editor's copy of main\src\engine\ScreenMode.cpp (see ScreenMode.hpp). The game's version reads the window
 * size of the game's configuration (config::CConfigManager); the editor has no such configuration, so kConfigured is the
 * original's default of 1600x1200. */
#include "engine/ScreenMode.hpp"

namespace engine {

ScreenMode ScreenMode::Of(Id id)
{
    static constexpr ScreenMode kModes[kCount] = {
        {k640x480, 640, 480},       {kMenu800x600, 800, 600},     {k1024x768, 1024, 768},
        {k1280x1024, 1280, 1024},   {kConfigured, 1600, 1200},
    };
    if (!IsLegal(id))
        return {id, kModes[kMenu800x600].width, kModes[kMenu800x600].height};
    return kModes[id];
}

} // namespace engine
