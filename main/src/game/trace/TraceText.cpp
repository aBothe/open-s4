// game/trace/TraceText.cpp - TraceText::Assign (0x581450) and TraceText::AssignFrom (0x5815E0); see TraceText.hpp
#include "s4.h"
#include "msvc6.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "game/trace/TraceText.hpp"

namespace game {
namespace trace {

/* 0x7B8E90 */
TraceText &TraceText::Current()
{
    return *reinterpret_cast<TraceText *>(0x007B8E90u);
}

/* 0x581450 (thiscall, one argument: the text; ret 4; returns this). Original order, for a non-null text: a temporary string
 * built from the text (_Grow(n, true), copy, _Eos(n)); this.assign(temporary, 0, npos); the temporary is released (the inline
 * release of ~basic_string). The unwind action releases the temporary when the assign throws. The allocator byte of the
 * temporary is read from the caller's stack in the original (the low byte of the text pointer); it has no value. */
msvc6::MsvcString *TraceText::Assign(const char *text)
{
    msvc6::MsvcString *const line = &value;
    if (text == nullptr) {
        /* the empty literal 0x6829C4 has length 0: a shared buffer (count byte 1..0xFE) is detached, anything else is freed */
        if (line->ptr != nullptr) {
            uint8_t &count = reinterpret_cast<uint8_t *>(line->ptr)[-1];
            if (count != 0 && count != 0xFF) {
                --count;
                msvc6::StringOps<char>::Tidy(line, false);
                return line;
            }
        }
        msvc6::StringOps<char>::Tidy(line, true);
        return line;
    }

    msvc6::MsvcString source;
    source.allocator = 0;
    source.ptr = nullptr;
    source.len = 0;
    source.res = 0;
    const unsigned count = msvc6::StringOps<char>::Length(text);
    msvc6::UnwindGuard onThrow([&source] { source.ReleaseShared(); });
    if (msvcp_string_grow(&source, count, true)) {
        __builtin_memcpy(source.ptr, text, count);
        msvcp_string_eos(&source, count);
    }
    line->Assign(source);
    onThrow.Dismiss();
    source.ReleaseShared();
    return line;
}

/* 0x5815E0 (cdecl, one argument; ret 0): the whole string of source, as this.assign(source, 0, npos). The MSVCP60 import
 * handles a source that is the string itself. */
void TraceText::AssignFrom(const msvc6::MsvcString &source)
{
    value.Assign(source);
}

/* hook thunk: 0x581450 */
msvc6::MsvcString *CC_THISCALL S4R_TraceText_Assign_581450(TraceText *self, const char *text)
{
    msvc6::MsvcString *const result = self->Assign(text);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook thunk: 0x5815E0 */
void CC_CDECL S4R_TraceText_AssignFrom_5815E0(const msvc6::MsvcString *source)
{
    TraceText::Current().AssignFrom(*source);
    S4R_NO_TAIL_JUMP();
}

} // namespace trace
} // namespace game
