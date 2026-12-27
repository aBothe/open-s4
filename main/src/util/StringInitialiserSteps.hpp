/* util/StringInitialiserSteps.hpp - the steps the original's string initialisers run on a global std::string that is filled
 * from a literal (see StaticStringInitialisers.hpp for the initialisers that use them).
 *
 * Each original first stores its flag byte (the top byte of the incoming ecx, no value) in the allocator byte, then zeroes
 * ptr, len and res, then runs one of three paths. The allocator byte is cleared here instead of the flag byte stored: the
 * byte is the empty std::allocator object of MSVC6 and nothing reads it.
 */
#ifndef S4R_UTIL_STRINGINITIALISERSTEPS_HPP
#define S4R_UTIL_STRINGINITIALISERSTEPS_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace util {

/* The allocator byte and the buffer fields of a string that is about to be filled. */
inline void ClearStringFields(msvc6::MsvcString &string)
{
    string.allocator = 0;
    string.ptr = 0;
    string.len = 0;
    string.res = 0;
}

/* assign(text) through the import: 0x4D6280 (viking, trojan) and 0x4DE410 (viking, trojan) */
inline void AssignLiteralByImport(msvc6::MsvcString &string, const char *text)
{
    ClearStringFields(string);
    string.Assign(text);
}

/* _Grow(n, true), the copy of the literal, _Eos(n): 0x4D6280 (roman, maya) and 0x4DE410 (roman, maya). The copy is skipped
 * when _Grow fails, as the original does. */
inline void AssignLiteralThroughGrow(msvc6::MsvcString &string, const char *text)
{
    const unsigned n = msvc6::StringOps<char>::Length(text);
    ClearStringFields(string);
    if (msvcp_string_grow(&string, n, true)) {
        __builtin_memcpy(string.ptr, text, n);
        msvcp_string_eos(&string, n);
    }
}

/* The assign that the original inlines (0x4DCF20, 0x4E9DC0). With the fields zeroed and a literal that is not empty, the
 * original always takes this path: _Tidy(true), _Copy(n), the copy, len = n, and the terminator at ptr[n]. */
inline void AssignLiteralInlined(msvc6::MsvcString &string, const char *text)
{
    const unsigned n = msvc6::StringOps<char>::Length(text);
    ClearStringFields(string);
    msvcp_string_tidy(&string, true);
    msvcp_string_copy_buffer(&string, n);
    __builtin_memcpy(string.ptr, text, n);
    string.len = n;
    string.ptr[n] = 0;
}

}

#endif
