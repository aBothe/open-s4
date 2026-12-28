/*
 * BBSupportTraceFile.hpp - engine::bbsupport::BBSupportTraceFile: the trace file of BB_Support.dll (image base 0x18000000), a
 * CBBSupportLogFile whose vtable is 0x18005314 (a guess from its use: the object at 0x18007B80 with the critical section at +0x128
 * and the level table at +0x140 is the trace object the gate 0x18007D88 points at). Slot 0 is the scalar deleting destructor
 * 0x180034C6, slot 5 Write, slot 7 EnsureNewLine, slot 8 Flush, slot 11 0x180035E9 (CloseTraceFile), slot 13 0x18003555 (writes
 * the time stamp). The class is a guess; only CloseTraceFile is rebuilt so far.
 */
#ifndef S4R_ENGINE_BBSUPPORT_BBSUPPORTTRACEFILE_HPP
#define S4R_ENGINE_BBSUPPORT_BBSUPPORTTRACEFILE_HPP

#include "msvc6.h"
#include "engine/bbsupport/CBBSupportLogFile.hpp"

namespace engine {
namespace bbsupport {

class BBSupportTraceFile {
public:
    /* 0x180035E9 (stdcall, one argument: the trace file; ret 4): when the handle (+0x10) is set, EnsureNewLine (slot 7, cdecl),
       the time stamp (slot 13), Write " Closing trace file...\r\n" (slot 5) and Flush (slot 8) through the object's own vtable;
       then Close. The slots are called as the original does (the object's vtable decides which bodies run) */
    static void CloseTraceFile(CBBSupportLogFile *traceFile);
    /* 0x180035A9 (stdcall, one argument: the trace file; ret 4): when the handle is 0, Open it; when that opened it, the object's
       vtable slots 7 (EnsureNewLine, cdecl), 13, 5 (" Trace file opened.\r\n") and 7 and 8 (Flush) are called as the original does */
    static void OpenTraceFile(CBBSupportLogFile *traceFile);
    /* 0x18003555 (stdcall, one argument: the trace file; ret 4): GetLastError; GetLocalTime; the object's vtable slot 6 (PrintF, cdecl) with
       "[ %02i/%02i/%04i %02i:%02i:%02i ]" and month, day, year, hour, minute, second; SetLastError */
    static void WriteTimeStamp(CBBSupportLogFile *traceFile);
};

/* the hook thunks: keep the stdcall convention and the ret 4 of their original entries */
void CC_STDCALL S4R_BBSupportTraceFile_CloseTraceFile(CBBSupportLogFile *traceFile);
void CC_STDCALL S4R_BBSupportTraceFile_OpenTraceFile(CBBSupportLogFile *traceFile);
void CC_STDCALL S4R_BBSupportTraceFile_WriteTimeStamp(CBBSupportLogFile *traceFile);

} /* namespace bbsupport */
} /* namespace engine */

#endif
