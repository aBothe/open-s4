/* game/misc/CPerformanceDisplay.hpp - CPerformanceDisplay (no original counterpart): measures frames per second and game ticks
 * per second, and shows both with a verdict under the map timer (F7). Only the
 * timer the player opened gets the lines, not a script's countdown in the same dialog (CGuiEventHandler::ShowsPerformanceDisplay).
 *
 * The verdict compares the time per tick with the one the game speed asks for, not the frame rate: the world changes only
 * with a game tick, so about 14 frames per second at normal speed (71 ms per tick) is the full pace. */
#ifndef S4R_GAME_MISC_CPERFORMANCEDISPLAY_HPP
#define S4R_GAME_MISC_CPERFORMANCEDISPLAY_HPP

#include "msvc6.h"

namespace game::misc {

class CPerformanceDisplay {
public:
    /* once per drawn frame of the running game, before it is rendered: counts it and updates the lines */
    static void OnFrame();
    /* a game starts (new or loaded) or is paused: the average begins again */
    static void Reset();

private:
    static void Measure();
    static void Present();
};

} /* namespace game::misc */

#endif
