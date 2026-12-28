/*
 * BBSupportStackDump.cpp - bodies of the stack dump of BB_Support.dll (engine::bbsupport::BBSupportStackDump).
 * See BBSupportStackDump.hpp for the addresses.
 */
#include "msvc6.h"
#include "engine/bbsupport/BBStackWalk.hpp"
#include "engine/bbsupport/BBSupportImports.hpp"
#include "engine/bbsupport/BBSupportStackDump.hpp"
#include "engine/bbsupport/BBSupportStackTraceGate.hpp"
#include "engine/bbsupport/BBSupportSymbolHandler.hpp"
#include "engine/bbsupport/RebuiltBBSupport.hpp"

namespace engine {
namespace bbsupport {

namespace {

/* 0x180072BC: the nesting counter of the dump (it starts at -1, so the first entry increments it to 0) */
inline LONG &NestingCounter() { return GAME_VAR(LONG, 0x180072BCu); }

/* the walk object of the worker thread: the BBStackWalk followed by the rest of the original's 0x1248-byte frame reserve */
struct StackDumpWalk {
    BBStackWalk walk;
    unsigned char reserve[0x1248 - sizeof(BBStackWalk)];
};
static_assert(sizeof(StackDumpWalk) == 0x1248, "StackDumpWalk size");

/* the frames printed by one dump at most */
const int kMaximumFrameCount = 0x18;

} /* namespace */

/* 0x1800296C (cdecl, plain ret): see the header. The original's counter is the first step; the worker thread is created from the
   duplicate of the current thread handle and waited for. */
bool BBSupportStackDump::DumpCurrentThreadStack()
{
    bool dumped = false;
    if (::InterlockedIncrement(&NestingCounter()) == 0) {
        if (BBSupportStackTraceGate::IsEnabled()) {
            const HANDLE process = ::GetCurrentProcess();
            HANDLE threadDuplicate = nullptr;
            const BOOL duplicated = ::DuplicateHandle(process, ::GetCurrentThread(), process, &threadDuplicate, 0, FALSE,
                                                      DUPLICATE_SAME_ACCESS);
            if (duplicated != 0) {
                DWORD workerThreadId = 0;
                const HANDLE worker = ::CreateThread(nullptr, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(&ThreadStackDumpProcedure),
                                                     threadDuplicate, 0, &workerThreadId);
                if (worker != nullptr) {
                    ::WaitForSingleObject(worker, INFINITE);
                    DWORD exitCode = 0;
                    const BOOL gotExitCode = ::GetExitCodeThread(worker, &exitCode);
                    if (gotExitCode != 0 && exitCode != 0) {
                        dumped = true;
                    }
                    ::CloseHandle(worker);
                }
                ::CloseHandle(threadDuplicate);
            }
        }
    }
    ::InterlockedDecrement(&NestingCounter());
    return dumped;
}

/* 0x18002A1B (stdcall, ret 4): see the header. The worker suspends the thread, reads its context (CONTEXT_CONTROL | CONTEXT_i386,
   flags 0x10001), walks at most 0x18 frames and resumes the thread on every path. */
DWORD CC_STDCALL BBSupportStackDump::ThreadStackDumpProcedure(void *threadHandle)
{
    DWORD printedFrameCount = 0;
    BBStackWalk::Context context;
    BB_memset(&context, 0, sizeof context);
    *reinterpret_cast<uint32_t *>(&context.head[0]) = 0x10001u;

    ::SuspendThread(threadHandle);
    if (::GetThreadContext(threadHandle, reinterpret_cast<LPCONTEXT>(&context)) == 0) {
        RebuiltBBSupport::TracePrint(1, "Failed to get context for stack dump.");
    } else {
        StackDumpWalk stackWalk;
        stackWalk.walk.Construct(BBSupportSymbolHandler::ProcessHandle(), threadHandle, &context);
        char *line = stackWalk.walk.Next();
        if (line == nullptr) {
            RebuiltBBSupport::TracePrint(1, "Stack dump not available.");
        } else {
            RebuiltBBSupport::TracePrint(1, "Stack dump:");
            printedFrameCount = 1;
            int frameCount = 0;
            do {
                RebuiltBBSupport::TracePrintF(1, "  %s", line);
                frameCount++;
                line = stackWalk.walk.Next();
            } while (frameCount < kMaximumFrameCount && line != nullptr);
            if (line != nullptr) {
                RebuiltBBSupport::TracePrint(1, "  <...>");
            }
        }
    }
    ::ResumeThread(threadHandle);
    return printedFrameCount;
}

/* ---- hook thunk ---- */

/* the hook thunk of the worker thread procedure: stdcall, one argument, ret 4 */
DWORD CC_STDCALL S4R_BBSupportStackDump_ThreadStackDumpProcedure(void *threadHandle)
{
    return BBSupportStackDump::ThreadStackDumpProcedure(threadHandle);
}

bool CC_CDECL S4R_BBSupportStackDump_DumpCurrentThreadStack()
{
    bool result = BBSupportStackDump::DumpCurrentThreadStack();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace bbsupport */
} /* namespace engine */
