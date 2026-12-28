/*
 * BBSupportImports.hpp - the MSVCRT slots of BB_Support.dll (image base 0x18000000), called through the DLL's own IAT slots, as
 * the original does. The Win32 functions of BB_Support.dll (KERNEL32, ADVAPI32, USER32) are called directly with their windows.h
 * declarations.
 */
#ifndef S4R_ENGINE_BBSUPPORT_BBSUPPORTIMPORTS_HPP
#define S4R_ENGINE_BBSUPPORT_BBSUPPORTIMPORTS_HPP

#include "msvc6.h"

/* MSVCRT.dll (the CRT is not a Windows API: its slots stay) */
#define BB_malloc ((void *(CC_CDECL *)(size_t))IAT_PTR(0x180050D4))
#define BB_free ((void(CC_CDECL *)(void *))IAT_PTR(0x18005120))
#define BB_memset ((void *(CC_CDECL *)(void *, int, size_t))IAT_PTR(0x18005108))
#define BB_strlen ((size_t(CC_CDECL *)(const char *))IAT_PTR(0x1800511C))
#define BB_memcpy ((void *(CC_CDECL *)(void *, const void *, size_t))IAT_PTR(0x18005124))
#define BB_snprintf ((int(CC_CDECL *)(char *, size_t, const char *, ...))IAT_PTR(0x18005104))
#define BB_raise ((int(CC_CDECL *)(int))IAT_PTR(0x18005100))
#define BB_exit ((void(CC_CDECL *)(int))IAT_PTR(0x180050FC))
#define BB_strstr ((char *(CC_CDECL *)(const char *, const char *))IAT_PTR(0x18005114))
#define BB_vsnprintf ((int(CC_CDECL *)(char *, size_t, const char *, va_list))IAT_PTR(0x1800510C))
#define BB_CxxThrowException ((void(CC_CDECL *)(void *, void *))IAT_PTR(0x18005110))
#define BB_set_new_mode ((int(CC_CDECL *)(int))IAT_PTR(0x18005118))
#define BB_set_new_handler ((void *(CC_CDECL *)(void *))IAT_PTR(0x180050D0))
#define BB_set_se_translator ((void *(CC_CDECL *)(void *))IAT_PTR(0x180050F4))

/* code of BB_Support.dll that the original calls by address (not through an IAT slot) */
/* 0x18003C5A: the operator delete stub (jmp to the IAT slot of ??3@YAXPAX@Z), cdecl, one argument */
#define BB_operator_delete ((void(CC_CDECL *)(void *))0x18003C5Au)
/* 0x18003C60: the vector destructor iterator of the MSVC runtime (stdcall, ret 16): (array, element size, count, element destructor) */
#define BB_vector_destructor_iterator ((void(CC_STDCALL *)(void *, unsigned, unsigned, void(CC_THISCALL *)(void *)))0x18003C60u)

#endif
