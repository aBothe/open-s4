/* Windows API functions, through the game's import slots. */
#ifndef S4R_WIN32_IMPORTS_H
#define S4R_WIN32_IMPORTS_H

#include "msvc6.h"

#define gdi32_SelectObject                       ((HGDIOBJ(CC_STDCALL*)(HDC, HGDIOBJ))IAT_PTR(0x005C10DC))
#define gdi32_BitBlt                             ((BOOL(CC_STDCALL*)(HDC, int, int, int, int, HDC, int, int, DWORD))IAT_PTR(0x005C10E0))
#define gdi32_DeleteObject                       ((BOOL(CC_STDCALL*)(HGDIOBJ))IAT_PTR(0x005C10E4))
#define gdi32_DeleteDC                           ((BOOL(CC_STDCALL*)(HDC))IAT_PTR(0x005C10E8))
#define gdi32_CreateCompatibleDC                 ((HDC(CC_STDCALL*)(HDC))IAT_PTR(0x005C10F0))
#define gdi32_LineDDA                            ((int(CC_STDCALL*)(int, int, int, int, const void*, uint32_t))IAT_PTR(0x005C10F4))
#define kernel32_GetLastError                    ((uint32_t(CC_STDCALL*)(void))IAT_PTR(0x005C12E0))
#define kernel32_SetFilePointer                  ((uint32_t(CC_STDCALL*)(void*, int32_t, int32_t*, uint32_t))IAT_PTR(0x005C12E4))
#define kernel32_ReadFile                        ((int(CC_STDCALL*)(void*, void*, uint32_t, uint32_t*, void*))IAT_PTR(0x005C12E8))
#define kernel32_GetFileSize                     ((uint32_t(CC_STDCALL*)(void*, uint32_t*))IAT_PTR(0x005C12EC))
#define kernel32_GlobalUnlock                    ((int32_t(CC_STDCALL*)(void*))IAT_PTR(0x005C12F0))
#define kernel32_GlobalLock                      ((void*(CC_STDCALL*)(void*))IAT_PTR(0x005C12F4))
#define kernel32_GlobalAlloc                     ((void*(CC_STDCALL*)(uint32_t, uint32_t))IAT_PTR(0x005C12F8))
#define kernel32_CloseHandle                     ((int(CC_STDCALL*)(void*))IAT_PTR(0x005C1310))
#define kernel32_CreateFileA                     ((void*(CC_STDCALL*)(const char*, uint32_t, uint32_t, void*, uint32_t, uint32_t, void*))IAT_PTR(0x005C1314))
#define kernel32_UnmapViewOfFile                 ((int(CC_STDCALL*)(void*))IAT_PTR(0x005C132C))
#define kernel32_MapViewOfFile                   ((void*(CC_STDCALL*)(void*, uint32_t, uint32_t, uint32_t, uint32_t))IAT_PTR(0x005C1330))
#define kernel32_CreateFileMappingA              ((void*(CC_STDCALL*)(void*, void*, uint32_t, uint32_t, uint32_t, const char*))IAT_PTR(0x005C1334))
#define kernel32_IsBadReadPtr                    ((int32_t(CC_STDCALL*)(const void*, uint32_t))IAT_PTR(0x005C135C))
#define kernel32_OutputDebugStringA              ((int(CC_STDCALL*)(const char*))IAT_PTR(0x005C138C))
#define oleaut32_SysStringLen                    ((UINT(WINAPI*)(BSTR))IAT_PTR(0x005C17E0))
#define oleaut32_SysFreeString                   ((void(WINAPI*)(BSTR))IAT_PTR(0x005C17E4))
#define shell32_ShellExecuteA                    ((HINSTANCE(WINAPI*)(HWND, const char*, const char*, const char*, const char*, int))IAT_PTR(0x005C17F4))
#define user32_GetClipboardData                  ((void*(CC_STDCALL*)(uint32_t))IAT_PTR(0x005C1870))
#define user32_OpenClipboard                     ((int32_t(CC_STDCALL*)(void*))IAT_PTR(0x005C1874))
#define user32_EmptyClipboard                    ((int32_t(CC_STDCALL*)())IAT_PTR(0x005C18E4))
#define user32_SetClipboardData                  ((void*(CC_STDCALL*)(uint32_t, void*))IAT_PTR(0x005C18E8))
#define user32_CloseClipboard                    ((int32_t(CC_STDCALL*)())IAT_PTR(0x005C18EC))
#define user32_LoadImageA                        ((HANDLE(CC_STDCALL*)(HINSTANCE, const char*, UINT, int, int, UINT))IAT_PTR(0x005C18F0))
#define user32_wsprintfA                         ((int(CC_CDECL*)(char*, const char*, ...))IAT_PTR(0x005C1900))
#define winmm_timeGetTime                        ((uint32_t(CC_STDCALL*)(void))IAT_PTR(0x005C194C))

#endif /* S4R_WIN32_IMPORTS_H */
