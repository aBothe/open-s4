/* game/script/CFileCheckState.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CFILECHECKSTATE_HPP
#define S4R_CFILECHECKSTATE_HPP

#include <stdint.h>
#include "msvc6.h"

namespace game::script {
/* The state of the installation's file checks (ScriptFileChecks.cpp, InstallationCheck.cpp of the original). No object:
 * the two globals are only used through these accessors. */
class CFileCheckState {
public:
    static uint8_t &Result() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B89E6)); } /* AND of all checks; cleared by an invalid call */
    static int &Mask() { return GAME_VAR(int, EXE_ADDRESS(0x007B89E8)); }          /* flags every check starts with */
};
}

#endif
