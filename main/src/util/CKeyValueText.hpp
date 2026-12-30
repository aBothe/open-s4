/* util/CKeyValueText.hpp - a text pointer searched for "key=value" pairs (GUESS of the class: the only caller,
 * 0x576678, an unidentified function, passes a stack object whose first dword is the text, with the key
 * "LocalPlayerSlot=" and default -1; the class is named after its job). Original functions: 0x575450 (Find) and 0x575490 (ParseInt). The object has one field, the text at +0.
 * Boundary: the CRT strstr and strtol (msvc6_crt.h). */
#ifndef S4R_UTIL_CKEYVALUETEXT_HPP
#define S4R_UTIL_CKEYVALUETEXT_HPP

#include <stddef.h>
#include "msvc6.h"

namespace util {

class CKeyValueText {
public:
    /* 0x575450, thiscall, one stack argument (ret 4). strstr(text, key), then the first '=' after that position;
     * returns the character after the '=', or null when the key is null or empty, is not found, or has no '='. */
    const char *Find(const char *key) const;

    /* 0x575490, thiscall, two stack arguments (ret 8). strtol(Find(key), &end, 10) when Find finds a value,
     * otherwise the fallback. */
    int32_t ParseInt(const char *key, int32_t fallback) const;

    const char *text; /* +0x00: the text that is searched (the first dword of the object) */
};
static_assert(offsetof(CKeyValueText, text) == 0, "CKeyValueText::text is at +0x00");

} // namespace util

/* Hook thunks of the two functions above (the hook table in GameStart.cpp). */
const char *CC_THISCALL S4R_CKeyValueText_Find(util::CKeyValueText *self, const char *key);
int32_t CC_THISCALL S4R_CKeyValueText_ParseInt(util::CKeyValueText *self, const char *key, int32_t fallback);

#endif
