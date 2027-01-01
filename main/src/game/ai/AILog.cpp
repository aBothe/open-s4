/**
 * @file AILog.cpp
 * @brief S4R_AILog (0x508FA0): the game's printf-style trace log of the AI
 * @details
 *   The game's variadic trace log: `_vsnprintf` into an 0x800-byte buffer, then BBSupportTracePrint at level 0xBE.
 *   No class owns it: it is called from the AI task forces and sectors (CAITaskForcePriests, CTaskForceWarShips,
 *   CAINormalSectorAI), so it stays a free function.
 *   Verification: checkrets 0 mismatches; romans1 and dark-test seed A/B identical with the hook skipped; no runtime hit seen.
 */

/* game/ai/AILog.cpp - S4R_AILog (0x508FA0). The original:
     the message is formatted by _vsnprintf (the IAT slot 0x5C1774) into an 0x800-byte stack buffer, with at most 0x7FF
     characters and the arguments that follow the format; the buffer goes to BBSupportTracePrint (IAT 0x5C104C) with level 0xBE.
   The rebuilt function does the same; it is variadic, so it cannot be a tail jump (S4R_NO_TAIL_JUMP keeps the ret 0). */
#include "msvc6.h"
#include "game/ai/AILog.hpp"

#include <stdarg.h>
#include "BBSupportImports.h"
#include "msvc6_crt.h"

void CC_CDECL S4R_AILog(const char *fmt, ...)
{
    char buf[0x800];
    va_list ap;
    va_start(ap, fmt);
    crt_vsnprintf(buf, 0x7FF, fmt, ap);
    va_end(ap);
    BBSupportTracePrint(0xBE, buf);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump to the trace print) */
}
