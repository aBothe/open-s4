/* util/BannedFunctions.hpp - included before every C++ source by the build (-include). It makes the C string functions
 * that write without a bound compile errors: use util/BoundedText.hpp. The system headers that declare them come first,
 * because a poisoned name may not appear after the pragma, not even in a declaration. */
#pragma once

#ifdef __cplusplus

#include <mbstring.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>
#include <windowsx.h>

#pragma GCC poison strcpy strcat wcscpy wcscat stpcpy _mbscpy _mbscat
#pragma GCC poison __builtin_strcpy __builtin_strcat __builtin_stpcpy __builtin_sprintf __builtin_vsprintf
#pragma GCC poison lstrcpyA lstrcpyW lstrcatA lstrcatW
#pragma GCC poison sprintf vsprintf swprintf vswprintf wsprintfA wsprintfW wvsprintfA wvsprintfW

#endif
