/* BB_Support.dll (Blue Byte support library: tracing, crash handling, exceptions), through the game's import slots. */
#ifndef S4R_BBSUPPORT_IMPORTS_H
#define S4R_BBSUPPORT_IMPORTS_H

#include "msvc6.h"

#define BBSupportSmartOpenTraceFile              ((void(CC_STDCALL*)(const char*, const char*))IAT_PTR(EXE_ADDRESS(0x005C1018)))
#define BBSupportLoadDbgHelpDll                  ((int(CC_STDCALL*)(int))IAT_PTR(EXE_ADDRESS(0x005C101C)))
#define BBSupportActivateUnhandledExceptionFilter ((void(CC_STDCALL*)(void))IAT_PTR(EXE_ADDRESS(0x005C1020)))
#define BBSupportOpenTraceFile                   ((void(CC_STDCALL*)(int, const char*))IAT_PTR(EXE_ADDRESS(0x005C1024)))
#define BBSupportActivateNewHandler              ((void(CC_STDCALL*)(void))IAT_PTR(EXE_ADDRESS(0x005C1028)))
#define BBSupportActivateDbgReportHook           ((void(CC_STDCALL*)(void))IAT_PTR(EXE_ADDRESS(0x005C102C)))
#define BBSupportTraceDumpModules                ((void(CC_STDCALL*)(void))IAT_PTR(EXE_ADDRESS(0x005C1030)))
#define BBSupportDllVersionString                ((const char*(CC_CDECL*)(void))IAT_PTR(EXE_ADDRESS(0x005C1034)))
#define BBSupportDevelopmentMachineId            ((uint32_t(CC_STDCALL*)(void))IAT_PTR(EXE_ADDRESS(0x005C1038)))
#define BBSupportGetModuleTimeDateStamp          ((int32_t(CC_STDCALL*)(void*))IAT_PTR(EXE_ADDRESS(0x005C103C)))
#define BBSupportSetErrorHandlingMode            ((void(CC_STDCALL*)(int))IAT_PTR(EXE_ADDRESS(0x005C1040)))
#define BBSupportIsDevelopmentMachine            ((bool(CC_STDCALL*)(void))IAT_PTR(EXE_ADDRESS(0x005C1048)))
#define BBSupportTracePrint                      ((void(CC_STDCALL*)(unsigned, const char*))IAT_PTR(EXE_ADDRESS(0x005C104C)))
#define BBSupportDbgReportF                      ((int(CC_CDECL*)(int, const char*, unsigned, const char*, ...))IAT_PTR(EXE_ADDRESS(0x005C1050)))
#define BBSupportDbgReport                       ((int(CC_STDCALL*)(int, const char*, unsigned, const char*))IAT_PTR(EXE_ADDRESS(0x005C1054)))
#define BBSupportFileExceptionConstruct          ((void(CC_THISCALL*)(void*, int, const char*))IAT_PTR(EXE_ADDRESS(0x005C1058)))
#define BBSupportTracePrintF                     ((void(CC_CDECL*)(unsigned, const char*, ...))IAT_PTR(EXE_ADDRESS(0x005C1064)))
#define BBSupportExceptionDestruct               ((void(CC_THISCALL*)(void*))IAT_PTR(EXE_ADDRESS(0x005C1068)))
#define BBSupportDisableTraceLevel               ((void(CC_STDCALL*)(uint32_t))IAT_PTR(EXE_ADDRESS(0x005C1074)))
#define BBSupportEnableTraceLevel                ((void(CC_STDCALL*)(uint32_t))IAT_PTR(EXE_ADDRESS(0x005C1078)))

#endif /* S4R_BBSUPPORT_IMPORTS_H */
