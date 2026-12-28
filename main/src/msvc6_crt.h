/* MSVCRT.DLL functions, called through the game's import slots so the game's CRT state is used, and the game's atexit / purecall thunks. */
#ifndef S4R_MSVC6_CRT_H
#define S4R_MSVC6_CRT_H

#include "msvc6.h"
#include "MsvcTm.hpp"
#include "msvc6_runtime.hpp"
#include <stdarg.h>
#include <windows.h>

#define crt_itoa                                 ((char*(CC_CDECL*)(int, char*, int))IAT_PTR(EXE_ADDRESS(0x005C160C)))
#define crt_stricmp                              ((int(CC_CDECL*)(const char*, const char*))IAT_PTR(EXE_ADDRESS(0x005C161C)))
#define crt_strcmpi                              ((int(CC_CDECL*)(const char*, const char*))IAT_PTR(EXE_ADDRESS(0x005C15D4)))
#define crt_wcscpy                               ((wchar_t*(CC_CDECL*)(wchar_t*, const wchar_t*))IAT_PTR(EXE_ADDRESS(0x005C1698)))
#define crt_strstr                               ((char*(CC_CDECL*)(const char*, const char*))IAT_PTR(EXE_ADDRESS(0x005C169C)))
#define crt_strtol                               ((long(CC_CDECL*)(const char*, char**, int))IAT_PTR(EXE_ADDRESS(0x005C16EC)))
#define crt_printf                               ((int(CC_CDECL*)(const char*, ...))IAT_PTR(EXE_ADDRESS(0x005C16A8)))
#define crt_bsearch                              ((void*(CC_CDECL*)(const void*, const void*, size_t, size_t, int(CC_CDECL*)(const void*, const void*)))IAT_PTR(EXE_ADDRESS(0x005C16AC)))
#define crt_qsort                                ((void(CC_CDECL*)(void*, size_t, size_t, int(CC_CDECL*)(const void*, const void*)))IAT_PTR(EXE_ADDRESS(0x005C16B0)))
#define crt_vsprintf                             ((int(CC_CDECL*)(char*, const char*, va_list))IAT_PTR(EXE_ADDRESS(0x005C16B4)))
#define crt_fseek                                ((int(CC_CDECL*)(io::MsvcFile*, long, int))IAT_PTR(EXE_ADDRESS(0x005C16B8)))
#define crt_ftell                                ((long(CC_CDECL*)(io::MsvcFile*))IAT_PTR(EXE_ADDRESS(0x005C16BC)))
#define crt_fwrite                               ((size_t(CC_CDECL*)(const void*, size_t, size_t, io::MsvcFile*))IAT_PTR(EXE_ADDRESS(0x005C16C0)))
#define crt_fread                                ((size_t(CC_CDECL*)(void*, size_t, size_t, io::MsvcFile*))IAT_PTR(EXE_ADDRESS(0x005C16C4)))
#define crt_fclose                               ((int(CC_CDECL*)(io::MsvcFile*))IAT_PTR(EXE_ADDRESS(0x005C16C8)))
#define crt_fopen                                ((io::MsvcFile*(CC_CDECL*)(const char*, const char*))IAT_PTR(EXE_ADDRESS(0x005C16A0)))
#define crt_iob                                  ((io::MsvcFile*)IAT_PTR(EXE_ADDRESS(0x005C16A4))) /* the data import _iob: the slot holds its address (stdin is crt_iob + 0) */
#define crt_malloc                               ((void*(CC_CDECL*)(size_t))IAT_PTR(EXE_ADDRESS(0x005C16CC)))
#define crt_free                                 ((void(CC_CDECL*)(void*))IAT_PTR(EXE_ADDRESS(0x005C16D0)))
#define crt_gmtime                               ((msvc6::MsvcTm*(CC_CDECL*)(const int32_t*))IAT_PTR(EXE_ADDRESS(0x005C16D4)))
#define crt_getcwd                               ((char*(CC_CDECL*)(char*, int))IAT_PTR(EXE_ADDRESS(0x005C16D8)))
#define crt_chdir                                ((int(CC_CDECL*)(const char*))IAT_PTR(EXE_ADDRESS(0x005C16DC)))
#define crt_srand                                ((void(CC_CDECL*)(unsigned))IAT_PTR(EXE_ADDRESS(0x005C16E0)))
#define crt_mbscmp                               ((int(CC_CDECL*)(const char*, const char*))IAT_PTR(EXE_ADDRESS(0x005C16E4)))
#define crt_strrchr                              ((char*(CC_CDECL*)(const char*, int))IAT_PTR(EXE_ADDRESS(0x005C16F4)))
#define crt_strchr                               ((char*(CC_CDECL*)(const char*, int))IAT_PTR(EXE_ADDRESS(0x005C16F8)))
#define crt_wcsncpy                              ((wchar_t*(CC_CDECL*)(wchar_t*, const wchar_t*, size_t))IAT_PTR(EXE_ADDRESS(0x005C16F0)))
#define crt_mbsninc                              ((unsigned char*(CC_CDECL*)(const char*, size_t))IAT_PTR(EXE_ADDRESS(0x005C16FC)))
#define crt_mbsncmp                              ((int(CC_CDECL*)(const char*, const char*, size_t))IAT_PTR(EXE_ADDRESS(0x005C1700)))
#define crt_mbsdec                               ((char*(CC_CDECL*)(const char*, const char*))IAT_PTR(EXE_ADDRESS(0x005C1704)))
#define crt_mbsinc                               ((char*(CC_CDECL*)(const char*))IAT_PTR(EXE_ADDRESS(0x005C1708)))
#define crt_memmove                              ((void*(CC_CDECL*)(void*, const void*, size_t))IAT_PTR(EXE_ADDRESS(0x005C1718)))
#define crt_findnext                             ((int(CC_CDECL*)(intptr_t, msvc6::MsvcFindData*))IAT_PTR(EXE_ADDRESS(0x005C171C)))
#define crt_mbsupr                               ((unsigned char*(CC_CDECL*)(unsigned char*))IAT_PTR(EXE_ADDRESS(0x005C1720)))
#define crt_findfirst                            ((intptr_t(CC_CDECL*)(const char*, msvc6::MsvcFindData*))IAT_PTR(EXE_ADDRESS(0x005C1724)))
#define crt_wcstombs                             ((size_t(CC_CDECL*)(char*, const wchar_t*, size_t))IAT_PTR(EXE_ADDRESS(0x005C1728)))
#define crt_mbstowcs                             ((size_t(CC_CDECL*)(wchar_t*, const char*, size_t))IAT_PTR(EXE_ADDRESS(0x005C1730)))
#define crt_mbsstr                               ((unsigned char*(CC_CDECL*)(const unsigned char*, const unsigned char*))IAT_PTR(EXE_ADDRESS(0x005C1734)))
#define crt_strupr                               ((char*(CC_CDECL*)(char*))IAT_PTR(EXE_ADDRESS(0x005C1738)))
#define crt_findclose                            ((int(CC_CDECL*)(intptr_t))IAT_PTR(EXE_ADDRESS(0x005C172C)))
#define crt_atof                                 ((double(CC_CDECL*)(const char*))IAT_PTR(EXE_ADDRESS(0x005C173C)))
#define crt_isprint                              ((int(CC_CDECL*)(int))IAT_PTR(EXE_ADDRESS(0x005C1740)))
#define crt_strncpy                              ((char*(CC_CDECL*)(char*, const char*, size_t))IAT_PTR(EXE_ADDRESS(0x005C1744)))
#define crt_splitpath                            ((void(CC_CDECL*)(const char*, char*, char*, char*, char*))IAT_PTR(EXE_ADDRESS(0x005C1748)))
#define crt_time                                 ((int32_t(CC_CDECL*)(int32_t*))IAT_PTR(EXE_ADDRESS(0x005C1750)))
#define crt_localtime                            ((msvc6::MsvcTm*(CC_CDECL*)(const int32_t*))IAT_PTR(EXE_ADDRESS(0x005C1754)))
#define crt_controlfp                            ((unsigned(CC_CDECL*)(unsigned, unsigned))IAT_PTR(EXE_ADDRESS(0x005C1758)))
#define crt_exit                                 ((void(CC_CDECL*)(int))IAT_PTR(EXE_ADDRESS(0x005C1768)))
#define crt_snprintf                             ((int(CC_CDECL*)(char*, size_t, const char*, ...))IAT_PTR(EXE_ADDRESS(0x005C1770)))
#define crt_vsnprintf                            ((int(CC_CDECL*)(char*, size_t, const char*, va_list))IAT_PTR(EXE_ADDRESS(0x005C1774)))
#define crt_wcscmp                               ((int(CC_CDECL*)(const wchar_t*, const wchar_t*))IAT_PTR(EXE_ADDRESS(0x005C1778)))
#define crt_swprintf                             ((int(CC_CDECL*)(wchar_t*, const wchar_t*, ...))IAT_PTR(EXE_ADDRESS(0x005C177C)))
#define crt_sprintf                              ((int(CC_CDECL*)(char*, const char*, ...))IAT_PTR(EXE_ADDRESS(0x005C1780)))
#define crt_rand                                 ((int(CC_CDECL*)(void))IAT_PTR(EXE_ADDRESS(0x005C1784)))
#define crt_fpclass                              ((int(CC_CDECL*)(double))IAT_PTR(EXE_ADDRESS(0x005C178C)))
#define crt_wcslen                               ((size_t(CC_CDECL*)(const wchar_t*))IAT_PTR(EXE_ADDRESS(0x005C1794)))

/* functions of the same MSVCRT.DLL that the game does not import (the other DLLs do): looked up in the loaded module, so the
 * _mbs functions see the game's code page */
inline FARPROC crt_proc(const char *name) { return GetProcAddress(GetModuleHandleA("msvcrt.dll"), name); }
inline size_t crt_mbstrlen(const char *text)
{
    static size_t(CC_CDECL *proc)(const char *);
    if (proc == nullptr) /* no initialized local static: the DLL has no thread-safe static support */
        proc = reinterpret_cast<size_t(CC_CDECL *)(const char *)>(crt_proc("_mbstrlen"));
    return proc(text);
}
inline char *crt_mbsncpy(char *to, const char *from, size_t count)
{
    static char *(CC_CDECL *proc)(char *, const char *, size_t);
    if (proc == nullptr) /* no initialized local static: the DLL has no thread-safe static support */
        proc = reinterpret_cast<char *(CC_CDECL *)(char *, const char *, size_t)>(crt_proc("_mbsncpy"));
    return proc(to, from, count);
}
inline char *crt_mbsnset(char *text, int value, size_t count)
{
    static char *(CC_CDECL *proc)(char *, int, size_t);
    if (proc == nullptr)
        proc = reinterpret_cast<char *(CC_CDECL *)(char *, int, size_t)>(crt_proc("_mbsnset"));
    return proc(text, value, count);
}
inline char *crt_mbscpy(char *to, const char *from)
{
    static char *(CC_CDECL *proc)(char *, const char *);
    if (proc == nullptr) /* no initialized local static: the DLL has no thread-safe static support */
        proc = reinterpret_cast<char *(CC_CDECL *)(char *, const char *)>(crt_proc("_mbscpy"));
    return proc(to, from);
}

/* operator new / operator delete / atexit of the game (thunks into MSVCRT); runtime.cpp routes C++ new/delete here */
#define game_atexit                              msvc6::AtExit
#define game_purecall                            ((int (CC_CDECL *)(void))EXE_ADDRESS(0x005B037A))

#endif /* S4R_MSVC6_CRT_H */
