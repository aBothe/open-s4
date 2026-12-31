/* game/ScreenshotCounter.hpp - the number of the next screenshot file (Grab\frameNNNNNN.bmp), the original's counter. The
 * struct is new: no class owns the address; the user is Screenshot.cpp. Holds only static accessors. */
#pragma once

#include "config/ConfigVariables.hpp"

namespace game {

struct ScreenshotCounter {
    static int &Next() { static int value{}; return value; }
    /* the quality of the JPEG screenshot (Screenshot.cpp) */
    static int &JpegQuality() { return ::config::ConfigVariables::Value(::config::ConfigVariable::COMMANDLINE_grabjpegquality); }
};

} /* namespace game */
