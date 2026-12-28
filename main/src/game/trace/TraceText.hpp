// game/trace/TraceText.hpp - the global std::string at 0x7B8E90. Its role is a guess from its users: the trace line of the
// debug output (0x581380 writes "%s (%i)" into it through 0x581450) and the frame statistics (0x581760 builds its text in it).
// The rebuild covers 0x581450 and 0x5815E0; 0x581760 (FrameStatisticsLine::Update) reads it through Current().value.
#ifndef S4R_GAME_TRACE_TRACETEXT_HPP
#define S4R_GAME_TRACE_TRACETEXT_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace game {
namespace trace {

/* the global std::string at 0x7B8E90 (16 bytes, the MSVC6 layout of msvc6::MsvcString) */
struct TraceText {
    msvc6::MsvcString value; /* +0x00 */

    /* 0x7B8E90 */
    static TraceText &Current();

    /* 0x581450 (thiscall, one argument: the text; ret 4; returns this): assigns the C string; a null text assigns the empty
     * literal at 0x6829C4 (length 0) */
    msvc6::MsvcString *Assign(const char *text);

    /* 0x5815E0 (cdecl, one argument: the source string; ret 0): value.assign(source, 0, npos). The original's eax is not
     * read by any caller that was found, so the rebuilt body returns nothing. A source that is value itself only splits the
     * buffer. */
    void AssignFrom(const msvc6::MsvcString &source);
};

static_assert(sizeof(TraceText) == 0x10, "TraceText is the 16-byte std::string at 0x7B8E90");

/* hook thunk: 0x581450 (thiscall, one argument; ret 4; returns self) */
msvc6::MsvcString *CC_THISCALL S4R_TraceText_Assign_581450(TraceText *self, const char *text);

/* hook thunk: 0x5815E0 (cdecl, one argument; ret 0) */
void CC_CDECL S4R_TraceText_AssignFrom_5815E0(const msvc6::MsvcString *source);

} // namespace trace
} // namespace game

#endif
