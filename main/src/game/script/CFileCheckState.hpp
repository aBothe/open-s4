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
    static uint8_t &Result() { static uint8_t value{}; return value; } /* AND of all checks; cleared by an invalid call */
    static int &Mask() { static int value{}; return value; }          /* flags every check starts with */
};
}

#endif
