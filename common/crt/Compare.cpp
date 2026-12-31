/* crt/Compare.cpp - the string comparisons whose UCRT counterparts return another magnitude than MSVCRT.DLL's */
#include "crt/Msvcrt.hpp"

#include <string.h>

namespace crt {
namespace {

int Sign(int value)
{
    return value < 0 ? -1 : value > 0 ? 1 : 0;
}

} /* namespace */

int __cdecl CompareNoCase(const char *first, const char *second)
{
    return Sign(_stricmp(first, second));
}

int __cdecl CompareNoCaseCount(const char *first, const char *second, size_t count)
{
    return Sign(_strnicmp(first, second, count));
}

} /* namespace crt */
