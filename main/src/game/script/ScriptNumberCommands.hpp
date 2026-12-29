/* game/script/ScriptNumberCommands.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_GAME_SCRIPT_SCRIPTNUMBERCOMMANDS_HPP
#define S4R_GAME_SCRIPT_SCRIPTNUMBERCOMMANDS_HPP

#include "msvc6.h"

/* the number commands of the scripts (ScriptNumberCommands.cpp): cdecl Lua C functions without arguments. They read their
 * arguments from the Lua stack (1, 2, ...), and most push one number. The names after the address are the job of the
 * original; the ones with 50EB40, 4B72F0 and so on are named after the call they make (their own job is not known). */
namespace game::script {

int CC_CDECL S4R_LuaGet50EB40(void);            /* 0x483E90: pushes 0x50EB40(arg1) for arg1 in 1..255, else 0 */
int CC_CDECL S4R_LuaGetRecord48(void);          /* 0x484170: pushes the dword at 0x7D19B4 + 48 * arg1 */
int CC_CDECL S4R_LuaRingAllFlag4(void);         /* 0x4841C0: pushes RingAllFlag4(x, y, ring) (al), 0 when out of range */
int CC_CDECL S4R_LuaRingFreeOfFlag4(void);      /* 0x4842A0: pushes RingFreeOfFlag4(x, y, ring) (al), 0 when out of range */
int CC_CDECL S4R_LuaGet51DF30(void);            /* 0x484380: pushes 0x51DF30(x, y, ring, player) (al) for a player in 1..8 */
int CC_CDECL S4R_LuaSetFlagSlot11(void);        /* 0x484630: calls slot 11 of the object at 0x66063C with arg1 != 0 */
int CC_CDECL S4R_LuaScaledQuotient60(void);     /* 0x484C60: pushes (int)(object+0x20 * 0.071) / 60 */
int CC_CDECL S4R_LuaPlayerFlag144(void);        /* 0x484F00: pushes ((record byte at 0x7D1B64 + 144 * player) - 1) & 1, default 1 */
int CC_CDECL S4R_LuaSetValue79F3A4(void);       /* 0x485190: stores arg1 at 0x79F3A4 unless it is 0 or below and below 0x7D207C */
int CC_CDECL S4R_LuaCheckVictory(void);         /* 0x4851D0: CheckVictory(string arg1, string arg2); eax is the result */
int CC_CDECL S4R_LuaGet4B72F0(void);            /* 0x485D80: pushes 0x4B72F0(player) for a player in 1..8 with a team, else 0 */
int CC_CDECL S4R_LuaCall4B7760(void);           /* 0x485E00: 0x4B7760(arg1, arg2) when arg1 - 1 < 0x7D207C and arg2 > 0 */
int CC_CDECL S4R_LuaCall4B77A0(void);           /* 0x485E80: 0x4B77A0(arg1, arg2) when arg1 - 1 < 0x7D207C and arg2 > 0 */
int CC_CDECL S4R_LuaCall4B7940(void);           /* 0x485F00: 0x4B7940(arg1); eax is the result */
int CC_CDECL S4R_LuaRandomRoll(void);           /* 0x484500: a random number in [0, arg1) for 1.0 <= arg1 <= 10000.0, else 0 */

} /* namespace game::script */


namespace game::script {

/* the seconds per game tick (0.071; 0x005D6548 of the original), read by the scaled quotient and the state teardown */
inline constexpr float kSecondsPerTick = 0x1.22d0e60000000p-4f;
inline const float &SecondsPerTick() { return kSecondsPerTick; }

} /* namespace game::script */

#endif
