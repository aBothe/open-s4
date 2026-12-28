/* util/CTrace_WriteLogLine.cpp - CTrace::WriteLogLine (0x4F69F0), the log line of one trace.
 *
 * The global log stream at 0x7D2738 is an std::ostream (a guess from its use: the game's log). Each field is written with a width
 * set by a setw manipulator: the manipulator is applied to the basic_ios part of the stream (the virtual base found through the
 * vtable), and the stream operators are the MSVCP60 imports (msvc6_msvcp.h). The ios flags are changed between the fields as the
 * listing does (bits 0x0200 and 0x0400 cleared and 0x0800 set, then bits 0x0400 and 0x0800 cleared and 0x0200 set). The bits are
 * written as the listing writes them; their names are not known. */
#include "engine/ExeImage.hpp"
#include "util/CTrace.hpp"
#include "msvc6_msvcp.h"
#include "Win32Imports.h"

namespace {

/* 0x7D2738: the global log stream (a guess, see the file header) */
void *LogStream()
{
    return reinterpret_cast<void *>(static_cast<uintptr_t>(EXE_ADDRESS(0x007D2738u)));
}

/* the basic_ios part of a stream: the virtual base, at the offset stored in the vtable (+4) */
uint8_t *IosOf(void *stream)
{
    uint8_t *object = static_cast<uint8_t *>(stream);
    const int32_t virtualBaseOffset = *reinterpret_cast<const int32_t *>(*reinterpret_cast<uint8_t *const *>(object) + 4);
    return object + virtualBaseOffset;
}

/* the format flags of the stream's basic_ios (at +0xC of the ios part) */
uint32_t &FormatFlags(void *stream)
{
    return *reinterpret_cast<uint32_t *>(IosOf(stream) + 0xC);
}

/* applies a manipulator written by setw: a function (ios &, int) at +0 and its argument at +4 */
void ApplyManipulator(void *stream, const uint8_t *manipulator)
{
    const auto function = *reinterpret_cast<void(CC_CDECL *const *)(void *, int)>(manipulator);
    const int argument = *reinterpret_cast<const int *>(manipulator + 4);
    function(IosOf(stream), argument);
}

/* the manipulator's storage: an _Smanip<int> is 8 bytes */
const uint32_t kManipulatorSize = 8;

} /* namespace */

/* 0x4F69F0 (thiscall, no arguments; ret 0; eax = the log stream, the last operator's result) */
void *CTrace::WriteLogLine()
{
    void *const log = LogStream();
    uint8_t manipulator[kManipulatorSize];

    /* the time, width 8 */
    msvcp_setw(manipulator, 8);
    ApplyManipulator(log, manipulator);
    void *stream = msvcp_ostream_put_ulong(log, winapi::winmm::timeGetTime());

    /* the thread id, width 9, with the flags changed first */
    FormatFlags(stream) = (FormatFlags(stream) & ~0x0600u) | 0x0800u;
    msvcp_setw(manipulator, 9);
    ApplyManipulator(stream, manipulator);
    stream = msvcp_ostream_put_ulong(stream, msvcrt_threadid());

    /* this serial (+4), width 6, with the flags changed again */
    FormatFlags(stream) = (FormatFlags(stream) & ~0x0C00u) | 0x0200u;
    msvcp_setw(manipulator, 6);
    ApplyManipulator(stream, manipulator);
    stream = msvcp_ostream_put_uint(stream, serial);

    /* the registered count (0x7D27E8), width 6 */
    msvcp_setw(manipulator, 6);
    ApplyManipulator(stream, manipulator);
    stream = msvcp_ostream_put_int(stream, static_cast<int>(RegisteredCount()));

    /* two spaces, then the value (+8) as text, or the fallback when the value is null */
    stream = msvcp_ostream_put_text(stream, "  ");
    const char *text = reinterpret_cast<const char *>(static_cast<uintptr_t>(value));
    if (text != nullptr)
        return msvcp_ostream_put_text(log, text);
    return msvcp_ostream_put_text(log, "<unknown object type>");
}

/* the hook thunk: the log stream is returned in eax, as the listing's last call leaves it */
void *CC_THISCALL S4R_CTrace_WriteLogLine(CTrace *self)
{
    void *const result = self->WriteLogLine();
    S4R_NO_TAIL_JUMP();
    return result;
}
