/* game/script/ScriptFlyingNatives.hpp - Lua C functions of the script code about the flying entities (ScriptFlyingNatives.cpp):
   cdecl, plain ret; each reads its Lua arguments itself (holder select and LuaCheckArg before each read). */
#ifndef S4R_GAME_SCRIPT_SCRIPTFLYINGNATIVES_HPP
#define S4R_GAME_SCRIPT_SCRIPTFLYINGNATIVES_HPP

#include "msvc6.h"

namespace game::script {

/* 0x487320 (cdecl, plain ret, three Lua arguments): FlyingEntityBuckets::Spawn of kind 1 with the arguments as lo, hi and owner,
   and flag 1 */
void CC_CDECL S4R_LuaSpawnFlyingEntity(void);

/* 0x4873C0 (cdecl, plain ret, two Lua arguments): the flying entity of the list's last spawned id (when it is one, with kind 0x40)
   gets SetTarget with the two arguments; there is no test of the entity for null, as in the original */
void CC_CDECL S4R_LuaSetFlyingTarget(void);

}

#endif
