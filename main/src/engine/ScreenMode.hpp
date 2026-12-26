/*
 * ScreenMode.hpp - the game's screen modes: the value of the GAMESETTINGS "Screenmode" entry and the size it stands for.
 * The graphics menu and F2..F4 offer 1..3; mode 4 is set in GameSettings.cfg.
 */
#ifndef S4R_ENGINE_SCREENMODE_HPP
#define S4R_ENGINE_SCREENMODE_HPP

#include <stdint.h>

namespace engine {

struct ScreenMode {
    /* what the settings and the render configuration store */
    enum Id : int {
        kUnchanged = -1, /* argument of S4R_SetGuiGfxMode: rebuild with the mode as it is */
        k640x480 = 0,
        kMenu800x600 = 1, /* the menus' mode; also the fallback after a failed hardware init (S4R_SetupRenderConfig) */
        k1024x768 = 2,
        k1280x1024 = 3,
        kConfigured = 4, /* WindowWidth x WindowHeight; 1600x1200 in the original */
    };
    static constexpr int kCount = 5; /* the modes 0..4 */

    Id      id;
    int32_t width;
    int32_t height;

    static bool IsLegal(Id id) { return id >= 0 && static_cast<int>(id) < kCount; }

    /* the mode with its current size; an illegal id gets 800x600. kConfigured reads the settings on each call and keeps
     * 1600x1200 when they are below 800x600 */
    static ScreenMode Of(Id id);
};

} // namespace engine

#endif
