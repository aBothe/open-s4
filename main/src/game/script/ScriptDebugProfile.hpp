/* game/script/ScriptDebugProfile.hpp - the two profiling Lua functions of the debug script library (Debug.ProfileCheckBuild and
 * Debug.ProfileMiniMap). Both are cdecl with no stack arguments and plain ret. */
#ifndef S4R_GAME_SCRIPT_SCRIPTDEBUGPROFILE_HPP
#define S4R_GAME_SCRIPT_SCRIPTDEBUGPROFILE_HPP

#include "msvc6.h"

namespace game::script {

/* 0x481880 (cdecl, no arguments, plain ret; Lua C function Debug.ProfileCheckBuild(n)): argument 1 is the building kind n, and
 * 0 < n < 0x53 (signed) is needed. It calls CBuildingLists::FindSite427610 (x, y, 1, n, 0) for every cell of the square map,
 * then traces the elapsed time with the level 2 trace. */
void ProfileCheckBuild();

/* 0x481940 (cdecl, no arguments, plain ret; Lua C function Debug.ProfileMiniMap()): ten passes over every cell of the square map with
 * the minimap colour (S4R_GfxMiniMapColor), then the level 2 trace of the elapsed time. */
void ProfileMiniMap();

}

/* the hook thunks (cdecl, no arguments, plain ret) */
void CC_CDECL S4R_ProfileCheckBuild(); /* 0x481880 */
void CC_CDECL S4R_ProfileMiniMap();    /* 0x481940 */

#endif
