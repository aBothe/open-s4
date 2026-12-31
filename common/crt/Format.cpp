/* crt/Format.cpp - the printf family with MSVCRT.DLL's behaviour.
 *
 * Everything but the floating-point conversions goes to the UCRT's common formatters, which take msvcrt's behaviour as
 * option bits (corecrt_stdio_config.h names them _CRT_INTERNAL_PRINTF_*). %e, %f and %g are written here: msvcrt
 * rounds a value to 17 significant digits first and rounds that decimal text half up to the precision asked for, so it
 * writes "14.853999999999999" and "0.1" for %.1f of 0.05 where the UCRT, which rounds the exact binary value, differs.
 * The text saves hold such numbers (io::stream::TextWriter, %.18g). Wide formats have no floating-point callers. */
#include "crt/Msvcrt.hpp"

#include "crt/DecimalDigits.hpp"

#include <stdint.h>
#include <stdio.h>

namespace crt {
namespace {

constexpr unsigned long long kTruncationWithoutTerminator = 0x01; /* LEGACY_VSPRINTF_NULL_TERMINATION */
constexpr unsigned long long kStandardSnprintf = 0x02;            /* STANDARD_SNPRINTF_BEHAVIOR */
constexpr unsigned long long kWideStringInWideFormat = 0x04;      /* LEGACY_WIDE_SPECIFIERS */
constexpr unsigned long long kMsvcrtCompatibility = 0x08;         /* LEGACY_MSVCRT_COMPATIBILITY */
constexpr unsigned long long kThreeExponentDigits = 0x10;         /* LEGACY_THREE_DIGIT_EXPONENTS */

constexpr unsigned long long kMsvcrt = kMsvcrtCompatibility | kThreeExponentDigits;
constexpr size_t             kNoLimit = static_cast<size_t>(-1);

constexpr int kSignificantDigits = DecimalDigits::kCount;
constexpr int kMaximumPrecision = 500;
constexpr int kBodyCapacity = 1024;

/* the text written so far; `length` counts what did not fit too */
struct Sink {
    char  *out;
    size_t count;
    size_t length;

    void Put(char c)
    {
        if (length < count)
            out[length] = c;
        ++length;
    }

    void Repeat(char c, int times)
    {
        while (times-- > 0)
            Put(c);
    }
};

int UcrtFormat(char *out, size_t count, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    const int length = __stdio_common_vsprintf(kMsvcrt | kStandardSnprintf, out, count, format, nullptr, arguments);
    va_end(arguments);
    return length;
}

/* msvcrt's _fptostr: the first `count` digits, rounded half up by the digit after them */
struct Rounded {
    char digits[kSignificantDigits + 2];
    int  length;
    int  point;

    Rounded(const DecimalDigits &decimal, int count) : length(0), point(decimal.point)
    {
        const int kept = count < 0 ? 0 : count > kSignificantDigits ? kSignificantDigits : count;
        digits[0] = '0'; /* room for the carry */
        for (int i = 0; i < kept; ++i)
            digits[1 + i] = decimal.digits[i];
        length = 1 + kept;
        if (count >= 0 && count < kSignificantDigits && decimal.digits[count] >= '5') {
            int i = length - 1;
            while (digits[i] == '9')
                digits[i--] = '0';
            ++digits[i];
        }
        if (digits[0] == '0') {
            for (int i = 1; i < length; ++i)
                digits[i - 1] = digits[i];
            --length;
        } else {
            ++point;
        }
    }

    char At(int i) const { return i >= 0 && i < length ? digits[i] : '0'; }
};

struct Body {
    char text[kBodyCapacity];
    int  length = 0;

    void Put(char c)
    {
        if (length < kBodyCapacity)
            text[length++] = c;
    }
};

void WriteFixed(Body &body, const Rounded &number, int precision, bool alternate)
{
    if (number.point <= 0)
        body.Put('0');
    for (int i = 0; i < number.point; ++i)
        body.Put(number.At(i));
    if (precision > 0 || alternate)
        body.Put('.');
    for (int i = 0; i < precision; ++i)
        body.Put(number.At(number.point + i));
}

void WriteExponential(Body &body, const Rounded &number, bool zero, int precision, bool alternate, char letter)
{
    body.Put(number.At(0));
    if (precision > 0 || alternate)
        body.Put('.');
    for (int i = 1; i <= precision; ++i)
        body.Put(number.At(i));
    int exponent = zero ? 0 : number.point - 1;
    body.Put(letter);
    body.Put(exponent < 0 ? '-' : '+');
    if (exponent < 0)
        exponent = -exponent;
    body.Put(static_cast<char>('0' + exponent / 100 % 10));
    body.Put(static_cast<char>('0' + exponent / 10 % 10));
    body.Put(static_cast<char>('0' + exponent % 10));
}

struct Specification {
    bool left = false, plus = false, space = false, alternate = false, zero = false;
    int  width = 0;
    int  precision = -1;
};

void PutFloat(Sink &sink, const Specification &specification, char conversion, double value)
{
    const DecimalDigits decimal(value);
    const bool    isZero = decimal.digits[0] == '0';
    int           precision = specification.precision < 0 ? 6 : specification.precision;
    if (precision > kMaximumPrecision)
        precision = kMaximumPrecision;
    const char letter = conversion == 'E' || conversion == 'G' ? 'E' : 'e';
    Body       body;
    if (conversion == 'f') {
        WriteFixed(body, Rounded(decimal, decimal.point + precision), precision, specification.alternate);
    } else if (conversion == 'e' || conversion == 'E') {
        WriteExponential(body, Rounded(decimal, precision + 1), isZero, precision, specification.alternate, letter);
    } else { /* %g */
        if (precision == 0)
            precision = 1;
        const Rounded number(decimal, precision);
        const int     exponent = isZero ? 0 : number.point - 1;
        const bool    exponential = exponent < -4 || exponent >= precision;
        if (exponential)
            WriteExponential(body, number, isZero, precision - 1, specification.alternate, letter);
        else
            WriteFixed(body, number, precision - number.point, specification.alternate);
        if (!specification.alternate) { /* drop the zeros at the end of the fraction, and a bare point */
            int end = 0;
            while (end < body.length && body.text[end] != letter)
                ++end;
            int point = 0;
            while (point < end && body.text[point] != '.')
                ++point;
            if (point < end) {
                int last = end;
                while (body.text[last - 1] == '0')
                    --last;
                if (body.text[last - 1] == '.')
                    --last;
                for (int i = end; i < body.length; ++i)
                    body.text[last + i - end] = body.text[i];
                body.length -= end - last;
            }
        }
    }
    const char sign = decimal.negative ? '-' : specification.plus ? '+' : specification.space ? ' ' : '\0';
    const int  padding = specification.width - body.length - (sign != '\0' ? 1 : 0);
    if (!specification.left && !specification.zero)
        sink.Repeat(' ', padding);
    if (sign != '\0')
        sink.Put(sign);
    if (!specification.left && specification.zero)
        sink.Repeat('0', padding);
    for (int i = 0; i < body.length; ++i)
        sink.Put(body.text[i]);
    if (specification.left)
        sink.Repeat(' ', padding);
}

bool IsFloatConversion(char c)
{
    return c == 'e' || c == 'E' || c == 'f' || c == 'g' || c == 'G';
}

bool HasFloatConversion(const char *format)
{
    for (const char *p = format; *p != '\0'; ++p) {
        if (*p != '%')
            continue;
        ++p;
        while (*p != '\0' && __builtin_strchr("-+ #0123456789.*hlLwI", *p) != nullptr)
            ++p;
        if (IsFloatConversion(*p))
            return true;
        if (*p == '\0')
            break;
    }
    return false;
}

/* a format with floating-point conversions, conversion by conversion; returns the full length */
size_t FormatWithFloats(char *out, size_t count, const char *format, va_list arguments)
{
    Sink        sink{out, count, 0};
    const char *p = format;
    while (*p != '\0') {
        if (*p != '%') {
            sink.Put(*p++);
            continue;
        }
        ++p;
        if (*p == '%') {
            sink.Put('%');
            ++p;
            continue;
        }
        Specification specification;
        for (;; ++p) {
            if (*p == '-')
                specification.left = true;
            else if (*p == '+')
                specification.plus = true;
            else if (*p == ' ')
                specification.space = true;
            else if (*p == '#')
                specification.alternate = true;
            else if (*p == '0')
                specification.zero = true;
            else
                break;
        }
        if (*p == '*') {
            specification.width = va_arg(arguments, int);
            if (specification.width < 0) {
                specification.left = true;
                specification.width = -specification.width;
            }
            ++p;
        } else {
            while (*p >= '0' && *p <= '9')
                specification.width = specification.width * 10 + (*p++ - '0');
        }
        if (*p == '.') {
            ++p;
            specification.precision = 0;
            if (*p == '*') {
                specification.precision = va_arg(arguments, int);
                ++p;
            } else {
                while (*p >= '0' && *p <= '9')
                    specification.precision = specification.precision * 10 + (*p++ - '0');
            }
        }
        const char *modifier = p;
        bool        wideInteger = false;
        while (*p == 'h' || *p == 'l' || *p == 'L' || *p == 'w' || *p == 'I') {
            if ((p[0] == 'l' && p[1] == 'l') || (p[0] == 'I' && p[1] == '6' && p[2] == '4'))
                wideInteger = true;
            if (p[0] == 'I' && ((p[1] == '6' && p[2] == '4') || (p[1] == '3' && p[2] == '2')))
                p += 3;
            else
                ++p;
        }
        const char conversion = *p;
        if (conversion == '\0')
            break;
        ++p;
        if (IsFloatConversion(conversion)) {
            PutFloat(sink, specification, conversion, va_arg(arguments, double));
            continue;
        }
        /* one conversion for the UCRT, the '*' values written out */
        char one[64];
        int  length = UcrtFormat(one, sizeof one, "%%%s%s%s%s%s", specification.left ? "-" : "", specification.plus ? "+" : "",
                                 specification.space ? " " : "", specification.alternate ? "#" : "",
                                 specification.zero ? "0" : "");
        if (specification.width > 0)
            length += UcrtFormat(one + length, sizeof one - length, "%d", specification.width);
        if (specification.precision >= 0)
            length += UcrtFormat(one + length, sizeof one - length, ".%d", specification.precision);
        for (const char *q = modifier; q != p && length < static_cast<int>(sizeof one) - 1; ++q)
            one[length++] = *q;
        one[length] = '\0';
        const bool text = conversion == 's' || conversion == 'S';
        if (text && specification.width == 0 && specification.precision < 0 && modifier == p - 1 && conversion == 's') {
            const char *string = va_arg(arguments, const char *);
            for (const char *q = string != nullptr ? string : "(null)"; *q != '\0'; ++q)
                sink.Put(*q);
            continue;
        }
        char piece[1024];
        int  written;
        if (text || conversion == 'p' || conversion == 'n')
            written = UcrtFormat(piece, sizeof piece, one, va_arg(arguments, const void *));
        else if (wideInteger)
            written = UcrtFormat(piece, sizeof piece, one, va_arg(arguments, long long));
        else
            written = UcrtFormat(piece, sizeof piece, one, va_arg(arguments, int));
        for (int i = 0; i < written && i < static_cast<int>(sizeof piece) - 1; ++i)
            sink.Put(piece[i]);
    }
    return sink.length;
}

} /* namespace */

int __cdecl Vsnprintf(char *out, size_t count, const char *format, va_list arguments)
{
    if (!HasFloatConversion(format)) {
        const int length = __stdio_common_vsprintf(kMsvcrt | kTruncationWithoutTerminator, out, count, format, nullptr, arguments);
        return length < 0 ? -1 : length;
    }
    const size_t length = FormatWithFloats(out, count, format, arguments);
    if (length < count)
        out[length] = '\0';
    return length > count ? -1 : static_cast<int>(length);
}

int __cdecl Snprintf(char *out, size_t count, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    const int length = Vsnprintf(out, count, format, arguments);
    va_end(arguments);
    return length;
}

int __cdecl Vsprintf(char *out, const char *format, va_list arguments)
{
    return Vsnprintf(out, kNoLimit, format, arguments);
}

int __cdecl Sprintf(char *out, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    const int length = Vsprintf(out, format, arguments);
    va_end(arguments);
    return length;
}

int __cdecl Swprintf(wchar_t *out, const wchar_t *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    const int length = __stdio_common_vswprintf(kMsvcrt | kWideStringInWideFormat | kTruncationWithoutTerminator, out,
                                                kNoLimit, format, nullptr, arguments);
    va_end(arguments);
    return length < 0 ? -1 : length;
}

} /* namespace crt */
