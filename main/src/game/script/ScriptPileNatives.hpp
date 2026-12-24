/* game/script/ScriptPileNatives.hpp - two Lua C functions about the piles of an area (ScriptPileNatives.cpp): cdecl, plain ret.
   Both are registered in the script table of S4_Main.exe (names from the table at 0x62FB7C). Namespace game::script. */
#ifndef S4R_GAME_SCRIPT_SCRIPTPILENATIVES_HPP
#define S4R_GAME_SCRIPT_SCRIPTPILENATIVES_HPP

#include "msvc6.h"

namespace game::script {

/* 0x485800 (cdecl, plain ret, five Lua arguments; the number is pushed): GetAmountInArea. The sum of the amount bytes of the piles
   in a ring of cells, see the .cpp. */
void CC_CDECL S4R_LuaGetAmountInArea(void);

/* 0x485A50 (cdecl, plain ret, four Lua arguments; no result): Delete. Takes the unclaimed items of the piles in a ring of cells,
   see the .cpp. */
void CC_CDECL S4R_LuaDeletePileAmounts(void);

}

#endif
