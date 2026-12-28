/* BB_Support.dll (Blue Byte support library: tracing, crash handling, exceptions), through the game's import slots. */
#ifndef S4R_BBSUPPORT_IMPORTS_H
#define S4R_BBSUPPORT_IMPORTS_H

#include "msvc6.h"

#define BBSupportSmartOpenTraceFile              ((void(CC_STDCALL*)(const char*, const char*))IAT_PTR(0x005C1018u))
#define BBSupportLoadDbgHelpDll                  ((int(CC_STDCALL*)(int))IAT_PTR(0x005C101Cu))
#define BBSupportActivateUnhandledExceptionFilter ((void(CC_STDCALL*)(void))IAT_PTR(0x005C1020u))
#define BBSupportOpenTraceFile                   ((void(CC_STDCALL*)(int, const char*))IAT_PTR(0x005C1024u))
#define BBSupportActivateNewHandler              ((void(CC_STDCALL*)(void))IAT_PTR(0x005C1028u))
#define BBSupportActivateDbgReportHook           ((void(CC_STDCALL*)(void))IAT_PTR(0x005C102Cu))
#define BBSupportTraceDumpModules                ((void(CC_STDCALL*)(void))IAT_PTR(0x005C1030u))
#define BBSupportDllVersionString                ((const char*(CC_CDECL*)(void))IAT_PTR(0x005C1034u))
#define BBSupportDevelopmentMachineId            ((uint32_t(CC_STDCALL*)(void))IAT_PTR(0x005C1038u))
#define BBSupportGetModuleTimeDateStamp          ((int32_t(CC_STDCALL*)(void*))IAT_PTR(0x005C103Cu))
#define BBSupportSetErrorHandlingMode            ((void(CC_STDCALL*)(int))IAT_PTR(0x005C1040u))
#define BBSupportIsDevelopmentMachine            ((bool(CC_STDCALL*)(void))IAT_PTR(0x005C1048u))
#define BBSupportTracePrint                      ((void(CC_STDCALL*)(unsigned, const char*))IAT_PTR(0x005C104Cu))
#define BBSupportDbgReportF                      ((int(CC_CDECL*)(int, const char*, unsigned, const char*, ...))IAT_PTR(0x005C1050u))
#define BBSupportDbgReport                       ((int(CC_STDCALL*)(int, const char*, unsigned, const char*))IAT_PTR(0x005C1054u))
#define BBSupportFileExceptionConstruct          ((void(CC_THISCALL*)(void*, int, const char*))IAT_PTR(0x005C1058u))
#define BBSupportTracePrintF                     ((void(CC_CDECL*)(unsigned, const char*, ...))IAT_PTR(0x005C1064u))
#define BBSupportExceptionDestruct               ((void(CC_THISCALL*)(void*))IAT_PTR(0x005C1068u))
#define BBSupportDisableTraceLevel               ((void(CC_STDCALL*)(uint32_t))IAT_PTR(0x005C1074u))
#define BBSupportEnableTraceLevel                ((void(CC_STDCALL*)(uint32_t))IAT_PTR(0x005C1078u))

#endif /* S4R_BBSUPPORT_IMPORTS_H */
