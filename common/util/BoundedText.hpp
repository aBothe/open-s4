/* util/BoundedText.hpp - copying, appending and formatting that never write past the destination. They replace strcpy,
 * strcat, sprintf, wsprintfA and their wide forms, which util/BannedFunctions.hpp makes compile errors. The size of an
 * array destination is taken from its type; for a pointer it is passed in. A text that does not fit is cut, and the
 * destination is always terminated (nothing is written when the size is 0). Unlike strncpy, nothing after the terminator
 * is written. Formatting is msvcrt's (crt/Msvcrt.hpp). */
#pragma once

#include "crt/Msvcrt.hpp"

#include <stdarg.h>
#include <stddef.h>

namespace util {

inline char *CopyText(char *destination, const char *source, size_t size)
{
    if (destination == nullptr || size == 0)
        return destination;
    size_t i = 0;
    if (source != nullptr) {
        for (; i < size - 1 && source[i] != 0; ++i)
            destination[i] = source[i];
    }
    destination[i] = 0;
    return destination;
}

inline wchar_t *CopyText(wchar_t *destination, const wchar_t *source, size_t size)
{
    if (destination == nullptr || size == 0)
        return destination;
    size_t i = 0;
    if (source != nullptr) {
        for (; i < size - 1 && source[i] != 0; ++i)
            destination[i] = source[i];
    }
    destination[i] = 0;
    return destination;
}

inline char *AppendText(char *destination, const char *source, size_t size)
{
    size_t length = 0;
    while (length < size && destination[length] != 0)
        ++length;
    if (length < size)
        CopyText(destination + length, source, size - length);
    return destination;
}

/* returns the length written */
inline int FormatTextList(char *destination, size_t size, const char *format, va_list arguments)
{
    if (destination == nullptr || size == 0)
        return 0;
    int length = crt::Vsnprintf(destination, size, format, arguments);
    if (length < 0 || static_cast<size_t>(length) >= size) {
        length = static_cast<int>(size - 1);
        destination[length] = 0;
    }
    return length;
}

inline int FormatText(char *destination, size_t size, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    const int length = FormatTextList(destination, size, format, arguments);
    va_end(arguments);
    return length;
}

inline int FormatText(wchar_t *destination, size_t size, const wchar_t *format, ...)
{
    if (destination == nullptr || size == 0)
        return 0;
    va_list arguments;
    va_start(arguments, format);
    int length = crt::Vsnwprintf(destination, size, format, arguments);
    va_end(arguments);
    if (length < 0 || static_cast<size_t>(length) >= size) {
        length = static_cast<int>(size - 1);
        destination[length] = 0;
    }
    return length;
}

template <size_t Size> char *CopyText(char (&destination)[Size], const char *source) { return CopyText(destination, source, Size); }
template <size_t Size> wchar_t *CopyText(wchar_t (&destination)[Size], const wchar_t *source) { return CopyText(destination, source, Size); }
template <size_t Size> char *AppendText(char (&destination)[Size], const char *source) { return AppendText(destination, source, Size); }

template <size_t Size, class... Arguments> int FormatText(char (&destination)[Size], const char *format, Arguments... arguments)
{
    return FormatText(static_cast<char *>(destination), Size, format, arguments...);
}

template <size_t Size, class... Arguments> int FormatText(wchar_t (&destination)[Size], const wchar_t *format, Arguments... arguments)
{
    return FormatText(static_cast<wchar_t *>(destination), Size, format, arguments...);
}

template <size_t Size> int FormatTextList(char (&destination)[Size], const char *format, va_list arguments)
{
    return FormatTextList(destination, Size, format, arguments);
}

} /* namespace util */
