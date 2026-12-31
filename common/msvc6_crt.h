/* The C runtime functions under the names of the game's imports from MSVCRT.DLL, with the signatures the callers use: the
 * UCRT's, or crt/Msvcrt.hpp where MSVCRT.DLL behaved differently. Also the game's atexit and purecall. */
#ifndef S4R_MSVC6_CRT_H
#define S4R_MSVC6_CRT_H

#include "msvc6.h"
#include "MsvcTm.hpp"
#include "msvc6_runtime.hpp"
#include <direct.h>
#include <errno.h>
#include <float.h>
#include <io.h>
#include <mbstring.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <wchar.h>
#include <windows.h>

#define crt_itoa                                 (reinterpret_cast<char*(CC_CDECL*)(int, char*, int)>(&_itoa))
#define crt_stricmp                              (reinterpret_cast<int(CC_CDECL*)(const char*, const char*)>(&crt::CompareNoCase))
#define crt_strcmpi                              (reinterpret_cast<int(CC_CDECL*)(const char*, const char*)>(&crt::CompareNoCase))
#define crt_wcscpy                               (reinterpret_cast<wchar_t*(CC_CDECL*)(wchar_t*, const wchar_t*)>(&wcscpy))
#define crt_strstr                               (reinterpret_cast<char*(CC_CDECL*)(const char*, const char*)>(&strstr))
#define crt_strtol                               (reinterpret_cast<long(CC_CDECL*)(const char*, char**, int)>(&strtol))
#define crt_strtoul                              (reinterpret_cast<unsigned long(CC_CDECL*)(const char*, char**, int)>(&crt::StringToUnsignedLong))
#define crt_errno                                (reinterpret_cast<int*(CC_CDECL*)(void)>(&_errno))
#define crt_printf                               (reinterpret_cast<int(CC_CDECL*)(const char*, ...)>(&printf))
#define crt_bsearch                              (reinterpret_cast<void*(CC_CDECL*)(const void*, const void*, size_t, size_t, int(CC_CDECL*)(const void*, const void*))>(&crt::BinarySearch))
#define crt_qsort                                (reinterpret_cast<void(CC_CDECL*)(void*, size_t, size_t, int(CC_CDECL*)(const void*, const void*))>(&crt::QuickSort))
#define crt_vsprintf                             (reinterpret_cast<int(CC_CDECL*)(char*, const char*, va_list)>(&crt::Vsprintf))
#define crt_fseek                                (reinterpret_cast<int(CC_CDECL*)(io::MsvcFile*, long, int)>(&fseek))
#define crt_ftell                                (reinterpret_cast<long(CC_CDECL*)(io::MsvcFile*)>(&ftell))
#define crt_fwrite                               (reinterpret_cast<size_t(CC_CDECL*)(const void*, size_t, size_t, io::MsvcFile*)>(&fwrite))
#define crt_fread                                (reinterpret_cast<size_t(CC_CDECL*)(void*, size_t, size_t, io::MsvcFile*)>(&fread))
#define crt_fclose                               (reinterpret_cast<int(CC_CDECL*)(io::MsvcFile*)>(&fclose))
#define crt_fopen                                (reinterpret_cast<io::MsvcFile*(CC_CDECL*)(const char*, const char*)>(&crt::OpenFile))
#define crt_iob                                  (__acrt_iob_func(0)) /* stdin */
#define crt_malloc                               (reinterpret_cast<void*(CC_CDECL*)(size_t)>(&malloc))
#define crt_free                                 (reinterpret_cast<void(CC_CDECL*)(void*)>(&free))
#define crt_gmtime                               (reinterpret_cast<msvc6::MsvcTm*(CC_CDECL*)(const int32_t*)>(&_gmtime32))
#define crt_getcwd                               (reinterpret_cast<char*(CC_CDECL*)(char*, int)>(&_getcwd))
#define crt_chdir                                (reinterpret_cast<int(CC_CDECL*)(const char*)>(&_chdir))
#define crt_srand                                (reinterpret_cast<void(CC_CDECL*)(unsigned)>(&srand))
#define crt_mbscmp                               (reinterpret_cast<int(CC_CDECL*)(const char*, const char*)>(&_mbscmp))
#define crt_strrchr                              (reinterpret_cast<char*(CC_CDECL*)(const char*, int)>(&strrchr))
#define crt_strchr                               (reinterpret_cast<char*(CC_CDECL*)(const char*, int)>(&strchr))
#define crt_wcsncpy                              (reinterpret_cast<wchar_t*(CC_CDECL*)(wchar_t*, const wchar_t*, size_t)>(&wcsncpy))
#define crt_mbsninc                              (reinterpret_cast<unsigned char*(CC_CDECL*)(const char*, size_t)>(&_mbsninc))
#define crt_mbsncmp                              (reinterpret_cast<int(CC_CDECL*)(const char*, const char*, size_t)>(&_mbsncmp))
#define crt_mbsdec                               (reinterpret_cast<char*(CC_CDECL*)(const char*, const char*)>(&_mbsdec))
#define crt_mbsinc                               (reinterpret_cast<char*(CC_CDECL*)(const char*)>(&_mbsinc))
#define crt_memmove                              (reinterpret_cast<void*(CC_CDECL*)(void*, const void*, size_t)>(&memmove))
#define crt_findnext                             (reinterpret_cast<int(CC_CDECL*)(intptr_t, msvc6::MsvcFindData*)>(&_findnext32))
#define crt_mbsupr                               (reinterpret_cast<unsigned char*(CC_CDECL*)(unsigned char*)>(&_mbsupr))
#define crt_findfirst                            (reinterpret_cast<intptr_t(CC_CDECL*)(const char*, msvc6::MsvcFindData*)>(&_findfirst32))
#define crt_wcstombs                             (reinterpret_cast<size_t(CC_CDECL*)(char*, const wchar_t*, size_t)>(&wcstombs))
#define crt_mbstowcs                             (reinterpret_cast<size_t(CC_CDECL*)(wchar_t*, const char*, size_t)>(&mbstowcs))
#define crt_strupr                               (reinterpret_cast<char*(CC_CDECL*)(char*)>(&_strupr))
#define crt_findclose                            (reinterpret_cast<int(CC_CDECL*)(intptr_t)>(&_findclose))
#define crt_atof                                 (reinterpret_cast<double(CC_CDECL*)(const char*)>(&crt::Atof))
#define crt_isprint                              (reinterpret_cast<int(CC_CDECL*)(int)>(&isprint))
#define crt_strncpy                              (reinterpret_cast<char*(CC_CDECL*)(char*, const char*, size_t)>(&strncpy))
#define crt_splitpath                            (reinterpret_cast<void(CC_CDECL*)(const char*, char*, char*, char*, char*)>(&_splitpath))
#define crt_time                                 (reinterpret_cast<int32_t(CC_CDECL*)(int32_t*)>(&_time32))
#define crt_localtime                            (reinterpret_cast<msvc6::MsvcTm*(CC_CDECL*)(const int32_t*)>(&_localtime32))
#define crt_controlfp                            (reinterpret_cast<unsigned(CC_CDECL*)(unsigned, unsigned)>(&_controlfp))
#define crt_exit                                 (reinterpret_cast<void(CC_CDECL*)(int)>(&crt::Exit))
#define crt_snprintf                             (reinterpret_cast<int(CC_CDECL*)(char*, size_t, const char*, ...)>(&crt::Snprintf))
#define crt_vsnprintf                            (reinterpret_cast<int(CC_CDECL*)(char*, size_t, const char*, va_list)>(&crt::Vsnprintf))
#define crt_wcscmp                               (reinterpret_cast<int(CC_CDECL*)(const wchar_t*, const wchar_t*)>(&wcscmp))
#define crt_swprintf                             (reinterpret_cast<int(CC_CDECL*)(wchar_t*, const wchar_t*, ...)>(&crt::Swprintf))
#define crt_sprintf                              (reinterpret_cast<int(CC_CDECL*)(char*, const char*, ...)>(&crt::Sprintf))
#define crt_rand                                 (reinterpret_cast<int(CC_CDECL*)(void)>(&rand))
#define crt_fpclass                              (reinterpret_cast<int(CC_CDECL*)(double)>(&_fpclass))
#define crt_wcslen                               (reinterpret_cast<size_t(CC_CDECL*)(const wchar_t*)>(&wcslen))

/* the _mbs functions the game's DLLs used besides the exe's imports; the UCRT has no _mbscpy, which is strcpy */
inline size_t crt_mbstrlen(const char *text) { return _mbstrlen(text); }
inline char *crt_mbsncpy(char *to, const char *from, size_t count)
{
    return reinterpret_cast<char *>(_mbsncpy(reinterpret_cast<unsigned char *>(to), reinterpret_cast<const unsigned char *>(from), count));
}
inline char *crt_mbsnset(char *text, int value, size_t count)
{
    return reinterpret_cast<char *>(_mbsnset(reinterpret_cast<unsigned char *>(text), static_cast<unsigned>(value), count));
}
inline unsigned char *crt_mbsstr(const unsigned char *text, const unsigned char *part) { return const_cast<unsigned char *>(_mbsstr(text, part)); }
inline char *crt_mbscpy(char *to, const char *from) { return strcpy(to, from); }

/* operator new / operator delete / atexit of the game ; runtime.cpp routes C++ new/delete there */
#define game_atexit                              msvc6::AtExit
extern "C" int CC_CDECL _purecall(void); /* runtime.cpp */
#define game_purecall                            _purecall

#endif /* S4R_MSVC6_CRT_H */
