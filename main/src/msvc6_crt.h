/* MSVCRT.DLL functions, called through the game's import slots so the game's CRT state is used, and the game's atexit / purecall thunks. */
#ifndef S4R_MSVC6_CRT_H
#define S4R_MSVC6_CRT_H

#include "msvc6.h"
#include "MsvcTm.hpp"
#include "msvc6_runtime.hpp"
#include <stdarg.h>
#include <windows.h>

#define crt_itoa                                 ((char*(CC_CDECL*)(int, char*, int))IAT_PTR(0x005C160Cu))
#define crt_stricmp                              ((int(CC_CDECL*)(const char*, const char*))IAT_PTR(0x005C161Cu))
#define crt_strcmpi                              ((int(CC_CDECL*)(const char*, const char*))IAT_PTR(0x005C15D4u))
#define crt_wcscpy                               ((wchar_t*(CC_CDECL*)(wchar_t*, const wchar_t*))IAT_PTR(0x005C1698u))
#define crt_strstr                               ((char*(CC_CDECL*)(const char*, const char*))IAT_PTR(0x005C169Cu))
#define crt_strtol                               ((long(CC_CDECL*)(const char*, char**, int))IAT_PTR(0x005C16ECu))
#define crt_printf                               ((int(CC_CDECL*)(const char*, ...))IAT_PTR(0x005C16A8u))
#define crt_bsearch                              ((void*(CC_CDECL*)(const void*, const void*, size_t, size_t, int(CC_CDECL*)(const void*, const void*)))IAT_PTR(0x005C16ACu))
#define crt_qsort                                ((void(CC_CDECL*)(void*, size_t, size_t, int(CC_CDECL*)(const void*, const void*)))IAT_PTR(0x005C16B0u))
#define crt_vsprintf                             ((int(CC_CDECL*)(char*, const char*, va_list))IAT_PTR(0x005C16B4u))
#define crt_fseek                                ((int(CC_CDECL*)(io::MsvcFile*, long, int))IAT_PTR(0x005C16B8u))
#define crt_ftell                                ((long(CC_CDECL*)(io::MsvcFile*))IAT_PTR(0x005C16BCu))
#define crt_fwrite                               ((size_t(CC_CDECL*)(const void*, size_t, size_t, io::MsvcFile*))IAT_PTR(0x005C16C0u))
#define crt_fread                                ((size_t(CC_CDECL*)(void*, size_t, size_t, io::MsvcFile*))IAT_PTR(0x005C16C4u))
#define crt_fclose                               ((int(CC_CDECL*)(io::MsvcFile*))IAT_PTR(0x005C16C8u))
#define crt_fopen                                ((io::MsvcFile*(CC_CDECL*)(const char*, const char*))IAT_PTR(0x005C16A0u))
#define crt_iob                                  ((io::MsvcFile*)IAT_PTR(0x005C16A4u)) /* the data import _iob: the slot holds its address (stdin is crt_iob + 0) */
#define crt_malloc                               ((void*(CC_CDECL*)(size_t))IAT_PTR(0x005C16CCu))
#define crt_free                                 ((void(CC_CDECL*)(void*))IAT_PTR(0x005C16D0u))
#define crt_gmtime                               ((msvc6::MsvcTm*(CC_CDECL*)(const int32_t*))IAT_PTR(0x005C16D4u))
#define crt_getcwd                               ((char*(CC_CDECL*)(char*, int))IAT_PTR(0x005C16D8u))
#define crt_chdir                                ((int(CC_CDECL*)(const char*))IAT_PTR(0x005C16DCu))
#define crt_srand                                ((void(CC_CDECL*)(unsigned))IAT_PTR(0x005C16E0u))
#define crt_mbscmp                               ((int(CC_CDECL*)(const char*, const char*))IAT_PTR(0x005C16E4u))
#define crt_strrchr                              ((char*(CC_CDECL*)(const char*, int))IAT_PTR(0x005C16F4u))
#define crt_strchr                               ((char*(CC_CDECL*)(const char*, int))IAT_PTR(0x005C16F8u))
#define crt_wcsncpy                              ((wchar_t*(CC_CDECL*)(wchar_t*, const wchar_t*, size_t))IAT_PTR(0x005C16F0u))
#define crt_mbsninc                              ((unsigned char*(CC_CDECL*)(const char*, size_t))IAT_PTR(0x005C16FCu))
#define crt_mbsncmp                              ((int(CC_CDECL*)(const char*, const char*, size_t))IAT_PTR(0x005C1700u))
#define crt_mbsdec                               ((char*(CC_CDECL*)(const char*, const char*))IAT_PTR(0x005C1704u))
#define crt_mbsinc                               ((char*(CC_CDECL*)(const char*))IAT_PTR(0x005C1708u))
#define crt_memmove                              ((void*(CC_CDECL*)(void*, const void*, size_t))IAT_PTR(0x005C1718u))
#define crt_findnext                             ((int(CC_CDECL*)(intptr_t, msvc6::MsvcFindData*))IAT_PTR(0x005C171Cu))
#define crt_mbsupr                               ((unsigned char*(CC_CDECL*)(unsigned char*))IAT_PTR(0x005C1720u))
#define crt_findfirst                            ((intptr_t(CC_CDECL*)(const char*, msvc6::MsvcFindData*))IAT_PTR(0x005C1724u))
#define crt_wcstombs                             ((size_t(CC_CDECL*)(char*, const wchar_t*, size_t))IAT_PTR(0x005C1728u))
#define crt_mbstowcs                             ((size_t(CC_CDECL*)(wchar_t*, const char*, size_t))IAT_PTR(0x005C1730u))
#define crt_mbsstr                               ((unsigned char*(CC_CDECL*)(const unsigned char*, const unsigned char*))IAT_PTR(0x005C1734u))
#define crt_strupr                               ((char*(CC_CDECL*)(char*))IAT_PTR(0x005C1738u))
#define crt_findclose                            ((int(CC_CDECL*)(intptr_t))IAT_PTR(0x005C172Cu))
#define crt_atof                                 ((double(CC_CDECL*)(const char*))IAT_PTR(0x005C173Cu))
#define crt_isprint                              ((int(CC_CDECL*)(int))IAT_PTR(0x005C1740u))
#define crt_strncpy                              ((char*(CC_CDECL*)(char*, const char*, size_t))IAT_PTR(0x005C1744u))
#define crt_splitpath                            ((void(CC_CDECL*)(const char*, char*, char*, char*, char*))IAT_PTR(0x005C1748u))
#define crt_time                                 ((int32_t(CC_CDECL*)(int32_t*))IAT_PTR(0x005C1750u))
#define crt_localtime                            ((msvc6::MsvcTm*(CC_CDECL*)(const int32_t*))IAT_PTR(0x005C1754u))
#define crt_controlfp                            ((unsigned(CC_CDECL*)(unsigned, unsigned))IAT_PTR(0x005C1758u))
#define crt_exit                                 ((void(CC_CDECL*)(int))IAT_PTR(0x005C1768u))
#define crt_snprintf                             ((int(CC_CDECL*)(char*, size_t, const char*, ...))IAT_PTR(0x005C1770u))
#define crt_vsnprintf                            ((int(CC_CDECL*)(char*, size_t, const char*, va_list))IAT_PTR(0x005C1774u))
#define crt_wcscmp                               ((int(CC_CDECL*)(const wchar_t*, const wchar_t*))IAT_PTR(0x005C1778u))
#define crt_swprintf                             ((int(CC_CDECL*)(wchar_t*, const wchar_t*, ...))IAT_PTR(0x005C177Cu))
#define crt_sprintf                              ((int(CC_CDECL*)(char*, const char*, ...))IAT_PTR(0x005C1780u))
#define crt_rand                                 ((int(CC_CDECL*)(void))IAT_PTR(0x005C1784u))
#define crt_fpclass                              ((int(CC_CDECL*)(double))IAT_PTR(0x005C178Cu))
#define crt_wcslen                               ((size_t(CC_CDECL*)(const wchar_t*))IAT_PTR(0x005C1794u))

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
#define game_purecall                            ((int (CC_CDECL *)(void))s4r_slot_crt_purecall)

#endif /* S4R_MSVC6_CRT_H */
