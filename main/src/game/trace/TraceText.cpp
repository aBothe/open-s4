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
    alignas(4) static uint8_t storage[16]{}; return reinterpret_cast<TraceText &>(storage); /* 0x7B8E90 */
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

/* 0x5815E0 (cdecl, one argument; ret 0): the whole string of source, as this.assign(source, 0, npos). The original is inlined
 * (no MSVCP60 call for the copy). Original order: a source that is the string itself (TraceText::Current()) only makes the
 * buffer unique (_Split, twice; the count to erase is size - size = 0, so nothing else runs). Otherwise, when the whole source
 * is taken and its buffer is shareable (the count byte before it is below 0xFE), the buffer is shared: the old buffer is released
 * (ReleaseShared), ptr, size and reserve are copied and the count byte is incremented. Any other case grows this to the count
 * (_Grow with trim), copies the characters from the source's buffer (read after the grow) and terminates (_Eos). */
void TraceText::AssignFrom(const msvc6::MsvcString &source)
{
    if (&source == &value) {
        msvcp_string_split(&value);
        return;
    }
    const unsigned npos = msvc6::StringOps<char>::Npos();
    const unsigned count = source.len < npos ? source.len : npos;
    if (count != 0 && count == source.len && source.ptr != nullptr) {
        uint8_t &sharedCount = reinterpret_cast<uint8_t *>(source.ptr)[-1];
        if (sharedCount < 0xFE) {
            value.ReleaseShared();
            value.ptr = source.ptr;
            value.len = source.len;
            value.res = source.res;
            ++sharedCount;
            return;
        }
    }
    if (msvcp_string_grow(&value, count, true)) {
        __builtin_memcpy(value.ptr, source.CStr(), count);
        msvcp_string_eos(&value, count);
    }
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
