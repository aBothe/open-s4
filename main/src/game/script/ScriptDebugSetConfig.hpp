/* game/script/ScriptDebugSetConfig.hpp - the Lua command "scv" of the debug library dbg (0x62F7C0 table, name at 0x62F870) */
#ifndef S4R_GAME_SCRIPT_SCRIPTDEBUGSETCONFIG_HPP
#define S4R_GAME_SCRIPT_SCRIPTDEBUGSETCONFIG_HPP

#include "msvc6.h"

namespace game::script {

/* 0x484670 (cdecl, no arguments, plain ret; Lua name "scv", dbg.scv(section, key, value [, index])): writes a number into a
 * configuration variable of the config manager (g_pConfig, 0xA32A34). Arguments 1 and 2 are strings, argument 3 a number
 * truncated like _ftol; argument 4 is optional. See ScriptDebugSetConfig.cpp. */
void CC_CDECL S4R_LuaDbgSetConfigValue(void);

}

#endif
