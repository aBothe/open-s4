/* engine/SDisplayInfo.hpp - the display info object the start-up reads the display values from */
#ifndef S4R_SDISPLAYINFO_HPP
#define S4R_SDISPLAYINFO_HPP

#include "msvc6.h"

namespace engine {
struct SDisplayInfo {
    /* 0x653B1C: pointer to the display info object (at 0x7B89EC); its virtual slots 0..3 give the display values */
    static void *&Object() { return GAME_VAR(void *, EXE_ADDRESS(0x00653B1C)); }
};
}

#endif
