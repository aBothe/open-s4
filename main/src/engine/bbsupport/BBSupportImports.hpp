/*
 * BBSupportImports.hpp - the imports of BB_Support.dll (image base 0x18000000), called through the DLL's own IAT slots, as the
 * original does. The slot addresses are the ones of the import table (see the port report); the signatures follow the Win32 and
 * MSVCRT declarations.
 */
#ifndef S4R_ENGINE_BBSUPPORT_BBSUPPORTIMPORTS_HPP
#define S4R_ENGINE_BBSUPPORT_BBSUPPORTIMPORTS_HPP

#include "msvc6.h"

/* KERNEL32.dll */
#define BB_GetLastError ((unsigned(CC_STDCALL *)(void))IAT_PTR(0x18005014))
#define BB_CloseHandle ((int(CC_STDCALL *)(void *))IAT_PTR(0x18005028))
#define BB_DeleteFileA ((int(CC_STDCALL *)(const char *))IAT_PTR(0x18005024))
#define BB_FlushFileBuffers ((int(CC_STDCALL *)(void *))IAT_PTR(0x18005018))
#define BB_SetLastError ((void(CC_STDCALL *)(unsigned))IAT_PTR(0x18005060))
#define BB_RegCloseKey ((long(CC_STDCALL *)(void *))IAT_PTR(0x18005000))
#define BB_RegQueryValueExA ((long(CC_STDCALL *)(void *, const char *, unsigned *, unsigned *, void *, unsigned *))IAT_PTR(0x18005004))
#define BB_RegOpenKeyExA ((long(CC_STDCALL *)(void *, const char *, unsigned, unsigned, void **))IAT_PTR(0x18005008))
#define BB_GetProcAddress ((void *(CC_STDCALL *)(void *, const char *))IAT_PTR(0x18005040))
#define BB_GetModuleHandleA ((void *(CC_STDCALL *)(const char *))IAT_PTR(0x18005044))
/* MSVCRT.dll */
#define BB_malloc ((void *(CC_CDECL *)(size_t))IAT_PTR(0x180050D4))
#define BB_free ((void(CC_CDECL *)(void *))IAT_PTR(0x18005120))
#define BB_memset ((void *(CC_CDECL *)(void *, int, size_t))IAT_PTR(0x18005108))
#define BB_strlen ((size_t(CC_CDECL *)(const char *))IAT_PTR(0x1800511C))
#define BB_vsnprintf ((int(CC_CDECL *)(char *, size_t, const char *, va_list))IAT_PTR(0x1800510C))
#define BB_CxxThrowException ((void(CC_CDECL *)(void *, void *))IAT_PTR(0x18005110))
/* USER32.dll */
#define BB_wsprintfA ((int(CC_CDECL *)(char *, const char *, ...))IAT_PTR(0x18005130))

#endif
