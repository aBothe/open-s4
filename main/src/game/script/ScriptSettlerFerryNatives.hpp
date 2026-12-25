/* game/script/ScriptSettlerFerryNatives.hpp - Lua C function of the script code that puts settlers on a ferry (ScriptSettlerFerryNatives.cpp):
   cdecl, plain ret; it reads its Lua arguments itself (holder select and LuaCheckArg before each read). */
#ifndef S4R_GAME_SCRIPT_SCRIPTSETTLERFERRYNATIVES_HPP
#define S4R_GAME_SCRIPT_SCRIPTSETTLERFERRYNATIVES_HPP

#include "msvc6.h"

namespace game::script {

/* 0x47FC10 (cdecl, plain ret; Lua name "AddSettlersToFerry", three arguments: the object id, the kind, the count). The object of the
   id (an id above the last id, or an empty entry, gives nothing) must be a vehicle (kind byte 2 or 4), and the cast of it to the ferry
   type (0x62A028, from CVehicle 0x62C198, __RTDynamicCast) must succeed. The kind must be 1 to 66 with a nonzero byte in the table
   0x72E0B4. Then count (at least 1) times: CJobGate::CanAdd(1, kind) must pass, CSettlers::AddSettler(1, 1, owner, kind, 0) makes
   a settler of the ferry's owner, and CJobGate::Assign of that settler's index must succeed; the loop stops at the first failure.
   Pushes nothing. */
void CC_CDECL S4R_LuaAddSettlersToFerry(void);

}

#endif
