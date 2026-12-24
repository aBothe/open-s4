/*
 * GfxResolutionMode.hpp - the resolution index of the GAMESETTINGS "Screenmode" entry.
 * The index selects a row of the game's resolution table game::CGameStateHandler::Resolutions() (0x00665B40 in S4_Main.exe, 8 bytes per row,
 * read from the file: 640x480, 800x600, 1024x768, 1280x1024, 1600x1200). Row 1 (800x600) is the menus' mode.
 */
#ifndef S4R_ENGINE_GFXRESOLUTIONMODE_HPP
#define S4R_ENGINE_GFXRESOLUTIONMODE_HPP

namespace engine {

enum GfxResolutionMode : int {
    kGfxMode640x480 = 0,
    kGfxModeMenu800x600 = 1, /* the menus' mode; also the fallback after a failed hardware init (S4R_SetupRenderConfig) */
    kGfxMode1024x768 = 2,
    kGfxMode1280x1024 = 3,
    kGfxMode1600x1200 = 4,
    kGfxModeCount = 5,
};

} // namespace engine

#endif
