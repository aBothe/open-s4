/*
 * BBSupportTraceFile_TimeStamp.cpp - body of engine::bbsupport::BBSupportTraceFile::WriteTimeStamp (BB_Support.dll, 0x18003555).
 * See BBSupportTraceFile.hpp. The format and the argument order are the original's (month, day, year, hour, minute, second).
 */
#include "engine/WinApi.hpp"
#include "msvc6.h"
#include "engine/bbsupport/BBSupportTraceFile.hpp"

namespace engine {
namespace bbsupport {

namespace {

/* 0x18007A68: the time stamp format "[ %02i/%02i/%04i %02i:%02i:%02i ]" */
inline const char *TimeStampFormat() { return reinterpret_cast<const char *>(0x18007A68u); }

} /* namespace */

/* 0x18003555 (stdcall, one argument, ret 4): the last error is kept; the local time is written through the object's vtable slot 6 (PrintF,
   cdecl: the object is its first argument); the last error is restored */
void BBSupportTraceFile::WriteTimeStamp(CBBSupportLogFile *traceFile)
{
    unsigned savedError = engine::winapi::kernel32::GetLastError();
    SYSTEMTIME now;
    ::GetLocalTime(&now);
    reinterpret_cast<void(CC_CDECL *)(CBBSupportLogFile *, const char *, ...)>(VFUNC(traceFile, 6))(
        traceFile, TimeStampFormat(), static_cast<int>(now.wMonth), static_cast<int>(now.wDay), static_cast<int>(now.wYear),
        static_cast<int>(now.wHour), static_cast<int>(now.wMinute), static_cast<int>(now.wSecond));
    engine::winapi::kernel32::SetLastError(savedError);
}

/* the hook thunk: keeps the stdcall convention and the ret 4 of its original entry */
void CC_STDCALL S4R_BBSupportTraceFile_WriteTimeStamp(CBBSupportLogFile *traceFile)
{
    BBSupportTraceFile::WriteTimeStamp(traceFile);
}

} /* namespace bbsupport */
} /* namespace engine */
