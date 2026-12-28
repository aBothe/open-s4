/*
 * BBSupportReport.hpp - engine::bbsupport::BBSupportReport: the error and assertion report of BB_Support.dll (image base
 * 0x18000000). The report levels index the tables of the DLL: 0 warning, 1 error, 2 assert, 3 info (the tables at 0x180051AC
 * prefixes, 0x180051BC names, 0x1800519C titles, 0x1800518C trace levels 2, 3, 3, 1). Warnings and info are not reported.
 * Bit 30 of the level selects the "CRT " prefix. The class is a guess: the functions have no this.
 */
#ifndef S4R_ENGINE_BBSUPPORT_BBSUPPORTREPORT_HPP
#define S4R_ENGINE_BBSUPPORT_BBSUPPORTREPORT_HPP

#include <stdarg.h>
#include "msvc6.h"

namespace engine {
namespace bbsupport {

class BBSupportReport {
public:
    /* 0x180012E9 (stdcall, four arguments: level, file, line, message; ret 0x10; returns eax): reports an error or assertion. Returns
       -1 for a level outside 0..3 (after the level flag is cleared), -1 after a re-entrance (it breaks with int3), 0 for warnings and
       info, otherwise (after the message box) 1 when the user chose Retry, else 0. The process exits (raise 22, _exit 3) when the
       message box offers no choice or the user chose Abort, and when the error handling mode 0x18007B30 is 3. */
    static int32_t ReportLine(int32_t level, const char *file, unsigned line, const char *message);
    /* 0x18001637 (cdecl, level, file, line, format, arguments; plain ret; returns eax): vsnprintf of the format into a 0xC00 buffer
       (0xBFF characters; the buffer is null when format is null), then ReportLine. The result of ReportLine stays in eax. */
    static int32_t ReportFormattedArguments(int32_t level, const char *file, unsigned line, const char *format, va_list arguments);
    /* the variadic entry of 0x18001637 (cdecl): ReportFormattedArguments with the variable arguments */
    static int32_t ReportFormatted(int32_t level, const char *file, unsigned line, const char *format, ...);
};

/* the hook thunks: each keeps the calling convention and the ret N of its original entry */
int32_t CC_STDCALL S4R_BBSupportReport_ReportLine(int32_t level, const char *file, unsigned line, const char *message);
int32_t CC_CDECL S4R_BBSupportReport_ReportFormatted(int32_t level, const char *file, unsigned line, const char *format, ...);

} /* namespace bbsupport */
} /* namespace engine */

#endif
