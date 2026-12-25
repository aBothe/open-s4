/* game/script/ScriptDebugAccessViolation.hpp - the Lua command "av" of the debug library dbg (0x62F7C0 table; also the
 * Debug.AccessViolation entry of the Debug table at 0x62F920) */
#ifndef S4R_GAME_SCRIPT_SCRIPTDEBUGACCESSVIOLATION_HPP
#define S4R_GAME_SCRIPT_SCRIPTDEBUGACCESSVIOLATION_HPP

#include "msvc6.h"

namespace game::script {

/* 0x482B70 (cdecl, no arguments, plain ret; Lua name "av", dbg.av; the Debug table names it AccessViolation): the first call
 * sets bit 0 of the flag byte at 0x7792C6 and then reads the dword at address 0 into 0x7792C0, which raises an access violation
 * on purpose. Calls after that do nothing. */
void CC_CDECL S4R_LuaDbgAccessViolation(void);

}

#endif
