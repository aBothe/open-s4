/* BBSupportImports.cpp - the editor's stand-ins for the exports of BB_Support.dll. The editor no longer loads the DLL: its
 * version is the one the editor checks (0x145), the trace and debug calls do nothing (they were only for debugging), and a
 * failed file open still throws the common CBBFileException, so the editor's catch clauses report it as before. */
#include "imports/BBSupportImports.hpp"

#include <stdarg.h>

#include "engine/EditorEngineSupport.hpp"
#include "thrown/CBBFileException.hpp"

namespace editor::imports::bbsupport {

namespace {

/* the version of the BB_Support.dll the editor was built against (the editor's copy reports 0x145) */
constexpr uint32_t kBbSupportVersion = 0x145;

/* thiscall: constructs the CBBFileException at the memory the caller gives (ecx) */
void CC_THISCALL FileExceptionConstructorStub(void *exception, int32_t cause, const char *name)
{
    ::new (exception) CBBFileException(static_cast<io::FileExceptionCause>(cause), name);
}

/* stdcall: the trace file of the DLL; there is no trace file any more */
void CC_STDCALL OpenTraceFileStub(int32_t enable, const char *path)
{
    (void)enable;
    (void)path;
}

/* cdecl, variadic: the trace lines go to the program's log */
void CC_CDECL TracePrintFStub(unsigned level, const char *format, ...)
{
    (void)level;
    va_list arguments;
    va_start(arguments, format);
    char message[512];
    vsnprintf(message, sizeof message, format, arguments);
    va_end(arguments);
    S4R_Log("%s", message);
}

uint32_t CC_STDCALL DllVersionStub() { return kBbSupportVersion; }

/* stdcall: the DLL's debug report; it reports nothing and asks for no break (0) */
int32_t CC_STDCALL DbgReportStub(int32_t level, const char *file, uint32_t line, const char *message)
{
    (void)level;
    (void)file;
    (void)line;
    (void)message;
    return 0;
}

} // namespace

FileExceptionConstructorFunction FileExceptionConstructor() { return &FileExceptionConstructorStub; }
OpenTraceFileFunction OpenTraceFile() { return &OpenTraceFileStub; }
TracePrintFFunction TracePrintF() { return &TracePrintFStub; }
DllVersionFunction DllVersion() { return &DllVersionStub; }
DbgReportFunction DbgReport() { return &DbgReportStub; }

} // namespace editor::imports::bbsupport
