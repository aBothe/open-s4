/* util/CKeyValueText.cpp - rebuilt 0x575450 (Find) and 0x575490 (ParseInt); see CKeyValueText.hpp.
 * The original's "=" is the string at 0x661CDC. Both are thiscall (this in ecx, callee pops its arguments). */
#include "util/CKeyValueText.hpp"
#include "msvc6_crt.h"

namespace util {

/* 0x575450: a null or empty key gives null (the original tests both before any strstr). A null text is not
 * checked, as in the original: strstr would fault on it. */
const char *CKeyValueText::Find(const char *key) const
{
    if (key == nullptr || *key == '\0')
        return nullptr;
    const char *found = crt_strstr(text, key);
    if (found == nullptr)
        return nullptr;
    found = crt_strstr(found, "=");
    if (found == nullptr)
        return nullptr;
    return found + 1;
}

/* 0x575490: the value is read with base 10; the end pointer of strtol is a local that the caller does not see. */
int32_t CKeyValueText::ParseInt(const char *key, int32_t fallback) const
{
    const char *value = Find(key);
    if (value == nullptr)
        return fallback;
    char *end = nullptr;
    return static_cast<int32_t>(crt_strtol(value, &end, 10));
}

} // namespace util

const char *CC_THISCALL S4R_CKeyValueText_Find(util::CKeyValueText *self, const char *key)
{
    return self->Find(key);
}

int32_t CC_THISCALL S4R_CKeyValueText_ParseInt(util::CKeyValueText *self, const char *key, int32_t fallback)
{
    return self->ParseInt(key, fallback);
}
