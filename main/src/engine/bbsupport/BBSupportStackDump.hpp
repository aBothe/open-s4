/*
 * BBSupportStackDump.hpp - engine::bbsupport::BBSupportStackDump: the stack dump of BB_Support.dll (image base 0x18000000). The
 * dump of the calling thread suspends a duplicate of that thread from a worker thread, walks its stack and prints the frames at
 * trace level 1. The class is a guess from the function that does the dump.
 */
#ifndef S4R_ENGINE_BBSUPPORT_BBSUPPORTSTACKDUMP_HPP
#define S4R_ENGINE_BBSUPPORT_BBSUPPORTSTACKDUMP_HPP

#include "msvc6.h"

namespace engine {
namespace bbsupport {

class BBSupportStackDump {
public:
    /* 0x1800296C (cdecl, no arguments, plain ret): dumps the stack of the calling thread; the counter at 0x180072BC makes a nested
       call return false, as does a stack trace that is not enabled, a failed duplicate of the thread handle or a worker thread
       without a result; true when the worker thread dumped at least one frame */
    static bool DumpCurrentThreadStack();
    /* 0x18002A1B (stdcall, one argument: the thread handle; ret 4), the worker thread procedure: suspends the thread, walks its
       context and resumes it; returns 1 when a frame was printed, else 0 */
    static DWORD CC_STDCALL ThreadStackDumpProcedure(void *threadHandle);
};

/* the hook thunk: keeps the calling convention of the original entry (cdecl, plain ret) */
bool CC_CDECL S4R_BBSupportStackDump_DumpCurrentThreadStack();
/* the hook thunk of the worker thread procedure (0x18002A1B): stdcall, one argument, ret 4 */
DWORD CC_STDCALL S4R_BBSupportStackDump_ThreadStackDumpProcedure(void *threadHandle);

} /* namespace bbsupport */
} /* namespace engine */

#endif
