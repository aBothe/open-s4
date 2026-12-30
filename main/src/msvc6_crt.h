/* MSVCRT.DLL functions, called through the game's import slots so the game's CRT state is used, and the game's atexit / purecall thunks. */
#ifndef S4R_MSVC6_CRT_H
#define S4R_MSVC6_CRT_H

#include "msvc6.h"
#include "MsvcTm.hpp"
#include "msvc6_runtime.hpp"
#include <stdarg.h>
#include <windows.h>

#define crt_itoa                                 ((char*(CC_CDECL*)(int, char*, int))s4r_slot_crt_itoa)
#define crt_stricmp                              ((int(CC_CDECL*)(const char*, const char*))s4r_slot_crt_stricmp)
#define crt_strcmpi                              ((int(CC_CDECL*)(const char*, const char*))s4r_slot_crt_strcmpi)
#define crt_wcscpy                               ((wchar_t*(CC_CDECL*)(wchar_t*, const wchar_t*))s4r_slot_crt_wcscpy)
#define crt_strstr                               ((char*(CC_CDECL*)(const char*, const char*))s4r_slot_crt_strstr)
#define crt_strtol                               ((long(CC_CDECL*)(const char*, char**, int))s4r_slot_crt_strtol)
#define crt_strtoul                              ((unsigned long(CC_CDECL*)(const char*, char**, int))s4r_slot_crt_strtoul)
#define crt_errno                                ((int*(CC_CDECL*)(void))s4r_slot_crt_errno)
#define crt_printf                               ((int(CC_CDECL*)(const char*, ...))s4r_slot_crt_printf)
#define crt_bsearch                              ((void*(CC_CDECL*)(const void*, const void*, size_t, size_t, int(CC_CDECL*)(const void*, const void*)))s4r_slot_crt_bsearch)
#define crt_qsort                                ((void(CC_CDECL*)(void*, size_t, size_t, int(CC_CDECL*)(const void*, const void*)))s4r_slot_crt_qsort)
#define crt_vsprintf                             ((int(CC_CDECL*)(char*, const char*, va_list))s4r_slot_crt_vsprintf)
#define crt_fseek                                ((int(CC_CDECL*)(io::MsvcFile*, long, int))s4r_slot_crt_fseek)
#define crt_ftell                                ((long(CC_CDECL*)(io::MsvcFile*))s4r_slot_crt_ftell)
#define crt_fwrite                               ((size_t(CC_CDECL*)(const void*, size_t, size_t, io::MsvcFile*))s4r_slot_crt_fwrite)
#define crt_fread                                ((size_t(CC_CDECL*)(void*, size_t, size_t, io::MsvcFile*))s4r_slot_crt_fread)
#define crt_fclose                               ((int(CC_CDECL*)(io::MsvcFile*))s4r_slot_crt_fclose)
#define crt_fopen                                ((io::MsvcFile*(CC_CDECL*)(const char*, const char*))s4r_slot_crt_fopen)
#define crt_iob                                  ((io::MsvcFile*)s4r_slot_crt_iob) /* the data import _iob: the slot holds its address (stdin is crt_iob + 0) */
#define crt_malloc                               ((void*(CC_CDECL*)(size_t))s4r_slot_crt_malloc)
#define crt_free                                 ((void(CC_CDECL*)(void*))s4r_slot_crt_free)
#define crt_gmtime                               ((msvc6::MsvcTm*(CC_CDECL*)(const int32_t*))s4r_slot_crt_gmtime)
#define crt_getcwd                               ((char*(CC_CDECL*)(char*, int))s4r_slot_crt_getcwd)
#define crt_chdir                                ((int(CC_CDECL*)(const char*))s4r_slot_crt_chdir)
#define crt_srand                                ((void(CC_CDECL*)(unsigned))s4r_slot_crt_srand)
#define crt_mbscmp                               ((int(CC_CDECL*)(const char*, const char*))s4r_slot_crt_mbscmp)
#define crt_strrchr                              ((char*(CC_CDECL*)(const char*, int))s4r_slot_crt_strrchr)
#define crt_strchr                               ((char*(CC_CDECL*)(const char*, int))s4r_slot_crt_strchr)
#define crt_wcsncpy                              ((wchar_t*(CC_CDECL*)(wchar_t*, const wchar_t*, size_t))s4r_slot_crt_wcsncpy)
#define crt_mbsninc                              ((unsigned char*(CC_CDECL*)(const char*, size_t))s4r_slot_crt_mbsninc)
#define crt_mbsncmp                              ((int(CC_CDECL*)(const char*, const char*, size_t))s4r_slot_crt_mbsncmp)
#define crt_mbsdec                               ((char*(CC_CDECL*)(const char*, const char*))s4r_slot_crt_mbsdec)
#define crt_mbsinc                               ((char*(CC_CDECL*)(const char*))s4r_slot_crt_mbsinc)
#define crt_memmove                              ((void*(CC_CDECL*)(void*, const void*, size_t))s4r_slot_crt_memmove)
#define crt_findnext                             ((int(CC_CDECL*)(intptr_t, msvc6::MsvcFindData*))s4r_slot_crt_findnext)
#define crt_mbsupr                               ((unsigned char*(CC_CDECL*)(unsigned char*))s4r_slot_crt_mbsupr)
#define crt_findfirst                            ((intptr_t(CC_CDECL*)(const char*, msvc6::MsvcFindData*))s4r_slot_crt_findfirst)
#define crt_wcstombs                             ((size_t(CC_CDECL*)(char*, const wchar_t*, size_t))s4r_slot_crt_wcstombs)
#define crt_mbstowcs                             ((size_t(CC_CDECL*)(wchar_t*, const char*, size_t))s4r_slot_crt_mbstowcs)
#define crt_mbsstr                               ((unsigned char*(CC_CDECL*)(const unsigned char*, const unsigned char*))s4r_slot_crt_mbsstr)
#define crt_strupr                               ((char*(CC_CDECL*)(char*))s4r_slot_crt_strupr)
#define crt_findclose                            ((int(CC_CDECL*)(intptr_t))s4r_slot_crt_findclose)
#define crt_atof                                 ((double(CC_CDECL*)(const char*))s4r_slot_crt_atof)
#define crt_isprint                              ((int(CC_CDECL*)(int))s4r_slot_crt_isprint)
#define crt_strncpy                              ((char*(CC_CDECL*)(char*, const char*, size_t))s4r_slot_crt_strncpy)
#define crt_splitpath                            ((void(CC_CDECL*)(const char*, char*, char*, char*, char*))s4r_slot_crt_splitpath)
#define crt_time                                 ((int32_t(CC_CDECL*)(int32_t*))s4r_slot_crt_time)
#define crt_localtime                            ((msvc6::MsvcTm*(CC_CDECL*)(const int32_t*))s4r_slot_crt_localtime)
#define crt_controlfp                            ((unsigned(CC_CDECL*)(unsigned, unsigned))s4r_slot_crt_controlfp)
#define crt_exit                                 ((void(CC_CDECL*)(int))s4r_slot_crt_exit)
#define crt_snprintf                             ((int(CC_CDECL*)(char*, size_t, const char*, ...))s4r_slot_crt_snprintf)
#define crt_vsnprintf                            ((int(CC_CDECL*)(char*, size_t, const char*, va_list))s4r_slot_crt_vsnprintf)
#define crt_wcscmp                               ((int(CC_CDECL*)(const wchar_t*, const wchar_t*))s4r_slot_crt_wcscmp)
#define crt_swprintf                             ((int(CC_CDECL*)(wchar_t*, const wchar_t*, ...))s4r_slot_crt_swprintf)
#define crt_sprintf                              ((int(CC_CDECL*)(char*, const char*, ...))s4r_slot_crt_sprintf)
#define crt_rand                                 ((int(CC_CDECL*)(void))s4r_slot_crt_rand)
#define crt_fpclass                              ((int(CC_CDECL*)(double))s4r_slot_crt_fpclass)
#define crt_wcslen                               ((size_t(CC_CDECL*)(const wchar_t*))s4r_slot_crt_wcslen)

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
