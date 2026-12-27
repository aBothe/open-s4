/**
 * @file TraceFormatted.cpp
 * @brief S4R_TraceFormatted (0x4F6970): printf-style trace at level 0 (no class owns it; the name is a guess from its job).
 * @details
 *   Original listing (cdecl, plain ret):
 *     mov ecx, [esp+4]              ; the format
 *     sub esp, 0x800                ; the message buffer
 *     _vsnprintf(buf, 0x7FF, format, &first variadic argument)   ; IAT 0x5C1774
 *     BBSupportTracePrint(0, buf)                                ; IAT 0x5C104C
 *   Unlike AILog (level 0xBE), the buffer is not terminated after the call, as in the original.
 */

#include <stdarg.h>
#include "util/TraceFormatted.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"

/* 0x4F6970 (cdecl, a format and the arguments that follow it; plain ret) */
void CC_CDECL S4R_TraceFormatted(const char *format, ...)
{
    char buf[0x800];
    va_list arguments;
    va_start(arguments, format);
    crt_vsnprintf(buf, 0x7FF, format, arguments);
    va_end(arguments);
    BBSupportTracePrint(0, buf);
    S4R_NO_TAIL_JUMP();   /* keeps the plain ret here (no tail jump to the trace print) */
}
