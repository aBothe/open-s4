/* BBSupportImports.hpp - the exports of BB_Support.dll that the editor calls (the DLL's C++ names as the importing exe spells
 * them). Each accessor returns the export's function pointer, resolved by name once (ImportResolution.hpp). */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor::imports::bbsupport {

/* thiscall: the exception object is the first argument (ecx), the constructor of CBBFileException(int, const char *) */
using FileExceptionConstructorFunction = void(CC_THISCALL *)(void *exception, int32_t cause, const char *name);
using OpenTraceFileFunction = void(CC_STDCALL *)(int32_t enable, const char *path);
/* cdecl, variadic: the level, the format and its arguments */
using TracePrintFFunction = void(CC_CDECL *)(unsigned level, const char *format, ...);
using DllVersionFunction = uint32_t(CC_STDCALL *)();
using DbgReportFunction = int32_t(CC_STDCALL *)(int32_t level, const char *file, uint32_t line, const char *message);

FileExceptionConstructorFunction FileExceptionConstructor();
OpenTraceFileFunction OpenTraceFile();
TracePrintFFunction TracePrintF();
DllVersionFunction DllVersion();
DbgReportFunction DbgReport();

} // namespace editor::imports::bbsupport
