/* BB_Support.dll (Blue Byte support library: tracing, crash handling, exceptions) is not loaded: the calls of the game's code go
 * to engine::BBSupport and the exception classes of thrown/. The functions of the game's own import slots are filled by
 * engine::BBSupportImportSlots. */
#ifndef S4R_BBSUPPORT_IMPORTS_H
#define S4R_BBSUPPORT_IMPORTS_H

#include "msvc6.h"
#include "engine/BBSupport.hpp"
#include "thrown/CBBException.hpp"
#include "thrown/CBBFileException.hpp"

inline void BBSupportSmartOpenTraceFile(const char *, const char *) { engine::BBSupport::CreateLogDirectory(); }
inline void BBSupportActivateNewHandler() { engine::BBSupport::ActivateNewHandler(); }
inline const char *BBSupportDllVersionString() { return engine::BBSupport::DllVersionString(); }
inline uint32_t BBSupportDevelopmentMachineId() { return engine::BBSupport::DevelopmentMachineId(); }
inline int32_t BBSupportGetModuleTimeDateStamp(void *module)
{
    return static_cast<int32_t>(engine::BBSupport::GetModuleTimeDateStamp(module));
}
inline bool BBSupportIsDevelopmentMachine() { return engine::BBSupport::IsDevelopmentMachine(); }
/* constructs the exception in `object`, which is then thrown with the game's throw info 0x60D930 */
inline void BBSupportFileExceptionConstruct(void *object, int cause, const char *name)
{
    ::new (object) CBBFileException(static_cast<io::FileExceptionCause>(cause), name);
}
/* CBBException's destructor, which the destructors of the game's exception classes call (a tail jump there) */
inline void BBSupportExceptionDestruct(void *object) { static_cast<CBBException *>(object)->CBBException::~CBBException(); }

/* Diagnostics, not rebuilt: the rebuild has its own log and crash logger (GameStart.cpp). The arguments are still evaluated. A
   report answers 0: go on, as after "ignore". */
inline void BBSupportOpenTraceFile(int, const char *) {}
inline void BBSupportSetErrorHandlingMode(int) {}
inline void BBSupportEnableTraceLevel(uint32_t) {}
inline void BBSupportDisableTraceLevel(uint32_t) {}
inline int BBSupportLoadDbgHelpDll(int) { return 1; }
inline void BBSupportActivateUnhandledExceptionFilter() {}
inline void BBSupportActivateDbgReportHook() {}
inline void BBSupportTraceDumpModules() {}
/* the trace lines go to S4Rebuild.log, every level. No caller uses a floating point format (wvsprintfA has none) */
void S4R_Log(const char *fmt, ...);
inline void BBSupportTracePrint(unsigned, const char *text) { S4R_Log("%s", text); }
inline void BBSupportTracePrintF(unsigned, const char *format, ...)
{
    char line[1025];
    va_list arguments;
    va_start(arguments, format);
    wvsprintfA(line, format, arguments);
    va_end(arguments);
    S4R_Log("%s", line);
}
inline int BBSupportDbgReport(int, const char *, unsigned, const char *) { return 0; }
inline int BBSupportDbgReportF(int, const char *, unsigned, const char *, ...) { return 0; }

#endif /* S4R_BBSUPPORT_IMPORTS_H */
