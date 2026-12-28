/* game/ScreenshotCounter.hpp - the number of the next screenshot file (Grab\frameNNNNNN.bmp), the original's counter. The
 * struct is new: no class owns the address; the user is Screenshot.cpp. Holds only static accessors. */
#ifndef S4R_SCREENSHOTCOUNTER_HPP
#define S4R_SCREENSHOTCOUNTER_HPP

#include "msvc6.h"

namespace game {

struct ScreenshotCounter {
    static int &Next() { return GAME_VAR(int, EXE_ADDRESS(0x007B89E0)); }
    /* the quality that SaveJpeg of Utility.DLL gets (Screenshot.cpp) */
    static int &JpegQuality() { return GAME_VAR(int, EXE_ADDRESS(0x007B89D8)); }
};

} /* namespace game */

#endif
