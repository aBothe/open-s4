/* Windows API functions, through the DLL's own import slots: winapi::<dll>::Name is the slot itself, so a call is the indirect
 * call the game makes. */
#ifndef S4R_WIN32_IMPORTS_H
#define S4R_WIN32_IMPORTS_H

#include "msvc6.h"

namespace winapi {

/* name: the import slot the loader fills, under the symbol of the import library (__imp__name@bytes of the arguments). The
   type is the one the callers use */
#define S4R_WIN32_IMPORT(name, symbol, ...)                     \
    using name##Function = __VA_ARGS__;                         \
    extern "C" name##Function const s4r_win_##name __asm__(symbol); \
    inline name##Function const &name = s4r_win_##name

namespace gdi32 {
S4R_WIN32_IMPORT(SelectObject, "__imp__SelectObject@8", HGDIOBJ(CC_STDCALL*)(HDC, HGDIOBJ));
S4R_WIN32_IMPORT(BitBlt, "__imp__BitBlt@36", BOOL(CC_STDCALL*)(HDC, int, int, int, int, HDC, int, int, DWORD));
S4R_WIN32_IMPORT(DeleteObject, "__imp__DeleteObject@4", BOOL(CC_STDCALL*)(HGDIOBJ));
S4R_WIN32_IMPORT(DeleteDC, "__imp__DeleteDC@4", BOOL(CC_STDCALL*)(HDC));
S4R_WIN32_IMPORT(CreateCompatibleDC, "__imp__CreateCompatibleDC@4", HDC(CC_STDCALL*)(HDC));
S4R_WIN32_IMPORT(LineDDA, "__imp__s4r_gdi_LineDDA", int(CC_STDCALL*)(int, int, int, int, const void*, uint32_t));
} /* namespace gdi32 */

namespace kernel32 {
S4R_WIN32_IMPORT(GetLastError, "__imp__GetLastError@0", uint32_t(CC_STDCALL*)(void));
S4R_WIN32_IMPORT(SetFilePointer, "__imp__SetFilePointer@16", uint32_t(CC_STDCALL*)(void*, int32_t, int32_t*, uint32_t));
S4R_WIN32_IMPORT(ReadFile, "__imp__ReadFile@20", int(CC_STDCALL*)(void*, void*, uint32_t, uint32_t*, void*));
S4R_WIN32_IMPORT(WriteFile, "__imp__WriteFile@20", int(CC_STDCALL*)(void*, const void*, uint32_t, uint32_t*, void*));
S4R_WIN32_IMPORT(GetFileSize, "__imp__GetFileSize@8", uint32_t(CC_STDCALL*)(void*, uint32_t*));
S4R_WIN32_IMPORT(GlobalUnlock, "__imp__GlobalUnlock@4", int32_t(CC_STDCALL*)(void*));
S4R_WIN32_IMPORT(GlobalLock, "__imp__GlobalLock@4", void*(CC_STDCALL*)(void*));
S4R_WIN32_IMPORT(GlobalAlloc, "__imp__GlobalAlloc@8", void*(CC_STDCALL*)(uint32_t, uint32_t));
S4R_WIN32_IMPORT(CloseHandle, "__imp__CloseHandle@4", int(CC_STDCALL*)(void*));
S4R_WIN32_IMPORT(CreateFileA, "__imp__CreateFileA@28", void*(CC_STDCALL*)(const char*, uint32_t, uint32_t, void*, uint32_t, uint32_t, void*));
S4R_WIN32_IMPORT(UnmapViewOfFile, "__imp__UnmapViewOfFile@4", int(CC_STDCALL*)(void*));
S4R_WIN32_IMPORT(MapViewOfFile, "__imp__MapViewOfFile@20", void*(CC_STDCALL*)(void*, uint32_t, uint32_t, uint32_t, uint32_t));
S4R_WIN32_IMPORT(CreateFileMappingA, "__imp__CreateFileMappingA@24", void*(CC_STDCALL*)(void*, void*, uint32_t, uint32_t, uint32_t, const char*));
S4R_WIN32_IMPORT(IsBadReadPtr, "__imp__IsBadReadPtr@8", int32_t(CC_STDCALL*)(const void*, uint32_t));
S4R_WIN32_IMPORT(OutputDebugStringA, "__imp__OutputDebugStringA@4", int(CC_STDCALL*)(const char*));
S4R_WIN32_IMPORT(FindFirstFileA, "__imp__FindFirstFileA@8", void*(CC_STDCALL*)(const char*, void*));
S4R_WIN32_IMPORT(FindNextFileA, "__imp__FindNextFileA@8", int(CC_STDCALL*)(void*, void*));
S4R_WIN32_IMPORT(FindClose, "__imp__FindClose@4", int(CC_STDCALL*)(void*));
S4R_WIN32_IMPORT(GetEnvironmentVariableA, "__imp__GetEnvironmentVariableA@12", uint32_t(CC_STDCALL*)(const char*, char*, uint32_t));
S4R_WIN32_IMPORT(GetModuleFileNameA, "__imp__GetModuleFileNameA@12", uint32_t(CC_STDCALL*)(void*, char*, uint32_t));
S4R_WIN32_IMPORT(GetCurrentDirectoryA, "__imp__GetCurrentDirectoryA@8", uint32_t(CC_STDCALL*)(uint32_t, char*));
S4R_WIN32_IMPORT(Sleep, "__imp__Sleep@4", void(CC_STDCALL*)(uint32_t));
} /* namespace kernel32 */

namespace oleaut32 {
S4R_WIN32_IMPORT(SysStringLen, "__imp__SysStringLen@4", UINT(WINAPI*)(BSTR));
S4R_WIN32_IMPORT(SysFreeString, "__imp__SysFreeString@4", void(WINAPI*)(BSTR));
} /* namespace oleaut32 */

namespace shell32 {
S4R_WIN32_IMPORT(ShellExecuteA, "__imp__ShellExecuteA@24", HINSTANCE(WINAPI*)(HWND, const char*, const char*, const char*, const char*, int));
} /* namespace shell32 */

namespace user32 {
S4R_WIN32_IMPORT(GetClipboardData, "__imp__GetClipboardData@4", void*(CC_STDCALL*)(uint32_t));
S4R_WIN32_IMPORT(OpenClipboard, "__imp__OpenClipboard@4", int32_t(CC_STDCALL*)(void*));
S4R_WIN32_IMPORT(SetDlgItemTextA, "__imp__SetDlgItemTextA@12", int32_t(CC_STDCALL*)(void*, int, const char*));
S4R_WIN32_IMPORT(IsDlgButtonChecked, "__imp__IsDlgButtonChecked@8", uint32_t(CC_STDCALL*)(void*, int));
S4R_WIN32_IMPORT(GetDlgItemTextA, "__imp__GetDlgItemTextA@16", uint32_t(CC_STDCALL*)(void*, int, char*, int));
S4R_WIN32_IMPORT(EndDialog, "__imp__EndDialog@8", int32_t(CC_STDCALL*)(void*, intptr_t));
S4R_WIN32_IMPORT(EmptyClipboard, "__imp__EmptyClipboard@0", int32_t(CC_STDCALL*)());
S4R_WIN32_IMPORT(SetClipboardData, "__imp__SetClipboardData@8", void*(CC_STDCALL*)(uint32_t, void*));
S4R_WIN32_IMPORT(CloseClipboard, "__imp__CloseClipboard@0", int32_t(CC_STDCALL*)());
S4R_WIN32_IMPORT(LoadImageA, "__imp__LoadImageA@24", HANDLE(CC_STDCALL*)(HINSTANCE, const char*, UINT, int, int, UINT));
S4R_WIN32_IMPORT(wsprintfA, "__imp__wsprintfA", int(CC_CDECL*)(char*, const char*, ...));
S4R_WIN32_IMPORT(MessageBoxA, "__imp__MessageBoxA@16", int32_t(CC_STDCALL*)(void*, const char*, const char*, uint32_t));
S4R_WIN32_IMPORT(ClientToScreen, "__imp__ClientToScreen@8", int32_t(CC_STDCALL*)(void*, int32_t*));
S4R_WIN32_IMPORT(PostQuitMessage, "__imp__PostQuitMessage@4", void(CC_STDCALL*)(int));
S4R_WIN32_IMPORT(GetAsyncKeyState, "__imp__GetAsyncKeyState@4", int16_t(CC_STDCALL*)(int));
} /* namespace user32 */

namespace winmm {
S4R_WIN32_IMPORT(timeGetTime, "__imp__timeGetTime@0", uint32_t(CC_STDCALL*)(void));
} /* namespace winmm */

} /* namespace winapi */

#endif /* S4R_WIN32_IMPORTS_H */
