/* game/ConcatStrings.cpp - ConcatStringsCopy (0x581A40); see ConcatStrings.hpp */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_string.h"
#include "msvc6_runtime.hpp"
#include "UnwindGuard.hpp"
#include "game/ConcatStrings.hpp"

/* 0x581A40. Original order: temp = operator+(left, right) (0x5B00C4, the result buffer first); out.allocator = temp's
 * allocator byte, out.ptr/len/res = 0; out.assign(temp, 0, npos); temp is released (the inline ReleaseShared).
 * The unwind action of the original releases the temporary when the assign throws. */
msvc6::MsvcString *CC_CDECL ConcatStringsCopy(msvc6::MsvcString *out, const msvc6::MsvcString *left, const msvc6::MsvcString *right)
{
    msvc6::MsvcString temp;
    msvc6::MsvcString *const sum = msvc6::MsvcString::Concatenate(&temp, left, right);
    msvc6::UnwindGuard onThrow([sum] { sum->ReleaseShared(); });
    out->allocator = sum->allocator;
    out->ptr = nullptr;
    out->len = 0;
    out->res = 0;
    out->Assign(*sum);
    onThrow.Dismiss();
    sum->ReleaseShared();
    return out;
}

/* hook thunk: 0x581A40 */
msvc6::MsvcString *CC_CDECL S4R_ConcatStrings_581A40(msvc6::MsvcString *out, const msvc6::MsvcString *left, const msvc6::MsvcString *right)
{
    msvc6::MsvcString *const result = ConcatStringsCopy(out, left, right);
    S4R_NO_TAIL_JUMP();
    return result;
}
