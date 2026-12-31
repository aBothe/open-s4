/* BBSupportImports.cpp - generated from the import table of S4Editor.exe: each accessor resolves its export by name (ImportResolution.hpp). */
#include "imports/BBSupportImports.hpp"

#include "imports/ImportResolution.hpp"

namespace editor::imports::bbsupport {

namespace {
constexpr const char kModuleName[] = "BB_Support.dll";
} // namespace

FileExceptionConstructorFunction FileExceptionConstructor()
{
    static uintptr_t address = 0;
    return ResolvedFunction<FileExceptionConstructorFunction>(address, kModuleName, "??0CBBFileException@@QAE@HPBD@Z");
}

OpenTraceFileFunction OpenTraceFile()
{
    static uintptr_t address = 0;
    return ResolvedFunction<OpenTraceFileFunction>(address, kModuleName, "?BBSupportOpenTraceFile@@YGXHPBD@Z");
}

TracePrintFFunction TracePrintF()
{
    static uintptr_t address = 0;
    return ResolvedFunction<TracePrintFFunction>(address, kModuleName, "?BBSupportTracePrintF@@YAXIPBDZZ");
}

DllVersionFunction DllVersion()
{
    static uintptr_t address = 0;
    return ResolvedFunction<DllVersionFunction>(address, kModuleName, "?BBSupportDllVersion@@YGIXZ");
}

DbgReportFunction DbgReport()
{
    static uintptr_t address = 0;
    return ResolvedFunction<DbgReportFunction>(address, kModuleName, "?BBSupportDbgReport@@YGHHPBDI0@Z");
}

} // namespace editor::imports::bbsupport
