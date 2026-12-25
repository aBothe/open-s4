/* game/script/ScriptNumberCommandsRest.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_GAME_SCRIPT_SCRIPTNUMBERCOMMANDSREST_HPP
#define S4R_GAME_SCRIPT_SCRIPTNUMBERCOMMANDSREST_HPP

#include "msvc6.h"

/* the rest of the number commands of the scripts (ScriptNumberCommandsRest.cpp): cdecl Lua C functions without arguments.
 * They read their arguments from the Lua stack (1, 2, ...). The names after the address are guesses: the original's
 * names of these commands are not known. A command that pushes a number returns the Lua state pointer (as the
 * commands of ScriptNumberCommands.cpp do); the others return nothing. */
namespace game::script {

void CC_CDECL S4R_LuaMessageByName(void);            /* 0x484AB0: LookupNameValue(string arg1); unless 0xEFC, ShowMessageAtFmt(id, 0x10000000, arg2, arg3, 0, 1) */
void CC_CDECL S4R_LuaDepositPile(void);              /* 0x485670: DepositNear(x, y, arg3, arg4) on the pile manager 0x68CF60 */
int  CC_CDECL S4R_LuaKindCountOfPlayer(void);        /* 0x485750: pushes CStatistic::KindCount(arg1, arg2) for a team player and a kind 1..0x2A, else 0 */
int  CC_CDECL S4R_LuaScreenOffsetIs3(void);          /* 0x485FA0: pushes 1.0 when GetScreenOffsetsByMapIndices(arg1, arg2) is 3, else 0.0; nothing without the engine */
void CC_CDECL S4R_LuaMarkCellIfFree(void);           /* 0x486130: MarkCell(x, y, kind, 0, 1) when the 0..3 ring cells are free (flags 0x79) and kind is 1..0x122 */
void CC_CDECL S4R_LuaRemoveRingFlag40(void);         /* 0x4862A0: RemoveCellObject(x', y', 1) for each cell of ring arg3 (1..0x4A) with flag 0x40 */
void CC_CDECL S4R_LuaMarkKindIfFree(void);           /* 0x4863C0: CreateObjectMarkingKind(x, y, kind, 0, 1) when the 0..3 ring cells are free (flags 0x78); kind 0x6C->0x6B, 0x6E->0x6D */
void CC_CDECL S4R_LuaRemoveKind6BTo6E(void);         /* 0x486530: RemoveCellObjectWithA4(x, y, 1) when the object at (x, y) has kind 0x6B..0x6E */
int  CC_CDECL S4R_LuaPushZero(void);                 /* 0x486620: reads arg1 (the team table entry is not used); pushes 0.0 */
void CC_CDECL S4R_LuaDebugEventByName(void);         /* 0x486D80: event 0x263 for a name (flag 0/1), then OutputDebugStringA of the name and texts, GUI Resize(-1,-1,-1,-1) */
void CC_CDECL S4R_LuaAddSettlersAt(void);           /* 0x487440: AddSettler at (x, y), (x+2, y+2), (x-2, y-2) with CEntityEvent 0x1C on each new object */
void CC_CDECL S4R_LuaSendEvent26E(void);             /* 0x486C10: SendAMessage of a CEvn_Event (type 0x26E, wParam = arg1 << 16 | arg2 low word, lParam 1) */
void CC_CDECL S4R_LuaSendLogicEvent198(void);        /* 0x487110: SendAMessage of a CEvn_Logic (type 0x198, lParam = arg1 in 1..0x52, player = byte 0x7D2080) */

} /* namespace game::script */

#endif
