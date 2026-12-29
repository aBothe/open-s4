/* game/ScreenshotCounter.hpp - the number of the next screenshot file (Grab\frameNNNNNN.bmp), the original's counter. The
 * struct is new: no class owns the address; the user is Screenshot.cpp. Holds only static accessors. */
#ifndef S4R_SCREENSHOTCOUNTER_HPP
#define S4R_SCREENSHOTCOUNTER_HPP

#include "config/ConfigVariables.hpp"
#include "msvc6.h"

namespace game {

struct ScreenshotCounter {
    static int &Next() { return GAME_VAR(int, 0x007B89E0u); }
    /* the quality that SaveJpeg of Utility.DLL gets (Screenshot.cpp) */
    static int &JpegQuality() { return ::config::ConfigVariables::Value(::config::ConfigVariable::COMMANDLINE_grabjpegquality); }
};

} /* namespace game */

#endif
