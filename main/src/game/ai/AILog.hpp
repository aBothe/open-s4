/**
 * @file AILog.hpp
 * @brief S4R_AILog: the game's printf-style trace log, used by the AI's task forces and sectors (0x508FA0).
 * @details
 *   No class owns this function: it is the game's own log helper, called from several classes of game::ai, so it is a free
 *   function (the S4R_ hook name, global scope). The original is cdecl and variadic (the caller cleans the stack).
 */

/* game/ai/AILog.hpp - S4R_AILog (0x508FA0): formats the message with _vsnprintf into a 0x800-byte stack buffer
   (at most 0x7FF characters) and sends it to BBSupportTracePrint at level 0xBE. Returns nothing. */
#ifndef S4R_GAME_AI_AILOG_HPP
#define S4R_GAME_AI_AILOG_HPP

#include "msvc6.h"

void CC_CDECL S4R_AILog(const char *fmt, ...); /* 0x508FA0 (cdecl, variadic; ret 0) */

#endif
