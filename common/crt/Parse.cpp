/* crt/Parse.cpp - atoi, atof and strtoul with MSVCRT.DLL's behaviour. */
#include "crt/Msvcrt.hpp"

#include <errno.h>
#include <stdlib.h>

namespace crt {
namespace {

bool IsSpace(char c)
{
    return c == ' ' || (c >= '\t' && c <= '\r');
}

bool IsDigit(char c)
{
    return c >= '0' && c <= '9';
}

} /* namespace */

int __cdecl Atoi(const char *text)
{
    while (IsSpace(*text))
        ++text;
    const bool negative = *text == '-';
    if (*text == '-' || *text == '+')
        ++text;
    unsigned value = 0;
    for (; IsDigit(*text); ++text)
        value = value * 10u + static_cast<unsigned>(*text - '0');
    return static_cast<int>(negative ? 0u - value : value);
}

double __cdecl Atof(const char *text)
{
    const char *start = text;
    while (IsSpace(*start))
        ++start;
    const char *p = start;
    if (*p == '-' || *p == '+')
        ++p;
    size_t digits = 0;
    for (; IsDigit(*p); ++p)
        ++digits;
    if (*p == '.')
        for (++p; IsDigit(*p); ++p)
            ++digits;
    if (digits == 0)
        return 0.0;
    if ((*p == 'x' || *p == 'X') && p[-1] == '0' && digits == 1) /* "0x..": only the zero is read */
        return *start == '-' ? -0.0 : 0.0;
    if ((*p != 'd' && *p != 'D') || !(IsDigit(p[1]) || ((p[1] == '-' || p[1] == '+') && IsDigit(p[2]))))
        return strtod(start, nullptr);
    /* a Fortran exponent: the number again, with 'e' */
    const size_t mantissa = static_cast<size_t>(p - start);
    size_t       length = mantissa + 2;
    while (IsDigit(start[length]))
        ++length;
    char  small[128];
    char *copy = length < sizeof small ? small : static_cast<char *>(malloc(length + 1));
    if (copy == nullptr)
        return 0.0;
    __builtin_memcpy(copy, start, length);
    copy[mantissa] = 'e';
    copy[length] = '\0';
    const double value = strtod(copy, nullptr);
    if (copy != small)
        free(copy);
    return value;
}

unsigned long __cdecl StringToUnsignedLong(const char *text, char **end, int base)
{
    const int before = errno;
    errno = 0;
    unsigned long value = strtoul(text, end, base);
    if (errno == ERANGE) {
        const char *p = text;
        while (IsSpace(*p))
            ++p;
        if (*p == '-') /* msvcrt negates its ULONG_MAX */
            value = 1;
    } else if (errno == 0) {
        errno = before;
    }
    return value;
}

} /* namespace crt */
