/* BB_Support.dll (Blue Byte support library: tracing, crash handling, exceptions), through the game's import slots. */
#ifndef S4R_BBSUPPORT_IMPORTS_H
#define S4R_BBSUPPORT_IMPORTS_H

#include "msvc6.h"

#define BBSupportSmartOpenTraceFile              ((void(CC_STDCALL*)(const char*, const char*))IAT_PTR(0x005C1018u))
#define BBSupportOpenTraceFile                   ((void(CC_STDCALL*)(int, const char*))IAT_PTR(0x005C1024u))
#define BBSupportActivateNewHandler              ((void(CC_STDCALL*)(void))IAT_PTR(0x005C1028u))
#define BBSupportDllVersionString                ((const char*(CC_CDECL*)(void))IAT_PTR(0x005C1034u))
#define BBSupportDevelopmentMachineId            ((uint32_t(CC_STDCALL*)(void))IAT_PTR(0x005C1038u))
#define BBSupportGetModuleTimeDateStamp          ((int32_t(CC_STDCALL*)(void*))IAT_PTR(0x005C103Cu))
#define BBSupportSetErrorHandlingMode            ((void(CC_STDCALL*)(int))IAT_PTR(0x005C1040u))
#define BBSupportIsDevelopmentMachine            ((bool(CC_STDCALL*)(void))IAT_PTR(0x005C1048u))
#define BBSupportFileExceptionConstruct          ((void(CC_THISCALL*)(void*, int, const char*))IAT_PTR(0x005C1058u))
#define BBSupportExceptionDestruct               ((void(CC_THISCALL*)(void*))IAT_PTR(0x005C1068u))
#define BBSupportDisableTraceLevel               ((void(CC_STDCALL*)(uint32_t))IAT_PTR(0x005C1074u))
#define BBSupportEnableTraceLevel                ((void(CC_STDCALL*)(uint32_t))IAT_PTR(0x005C1078u))

/* Diagnostics of BB_Support.dll, replaced: the rebuild has its own log and crash logger (dllmain.cpp). The arguments are
   still evaluated. The trace file is still opened and the trace levels set, for the traces of the engine DLLs. A report answers
   0: go on, as after "ignore". */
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
