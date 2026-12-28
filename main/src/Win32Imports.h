/* Windows API functions, through the game's import slots: winapi::<dll>::Name is the slot S4_Main.exe calls through. */
#ifndef S4R_WIN32_IMPORTS_H
#define S4R_WIN32_IMPORTS_H

#include "msvc6.h"

namespace winapi {

/* the function pointer the loader stored in an import slot */
template <class Fn> inline Fn const &ImportSlot(uintptr_t address) { return *reinterpret_cast<Fn const *>(address); }

namespace gdi32 {
inline auto const &SelectObject = ImportSlot<HGDIOBJ(CC_STDCALL*)(HDC, HGDIOBJ)>(EXE_ADDRESS(0x005C10DC));
inline auto const &BitBlt = ImportSlot<BOOL(CC_STDCALL*)(HDC, int, int, int, int, HDC, int, int, DWORD)>(EXE_ADDRESS(0x005C10E0));
inline auto const &DeleteObject = ImportSlot<BOOL(CC_STDCALL*)(HGDIOBJ)>(EXE_ADDRESS(0x005C10E4));
inline auto const &DeleteDC = ImportSlot<BOOL(CC_STDCALL*)(HDC)>(EXE_ADDRESS(0x005C10E8));
inline auto const &CreateCompatibleDC = ImportSlot<HDC(CC_STDCALL*)(HDC)>(EXE_ADDRESS(0x005C10F0));
inline auto const &LineDDA = ImportSlot<int(CC_STDCALL*)(int, int, int, int, const void*, uint32_t)>(EXE_ADDRESS(0x005C10F4));
} /* namespace gdi32 */

namespace kernel32 {
inline auto const &GetLastError = ImportSlot<uint32_t(CC_STDCALL*)(void)>(EXE_ADDRESS(0x005C12E0));
inline auto const &SetFilePointer = ImportSlot<uint32_t(CC_STDCALL*)(void*, int32_t, int32_t*, uint32_t)>(EXE_ADDRESS(0x005C12E4));
inline auto const &ReadFile = ImportSlot<int(CC_STDCALL*)(void*, void*, uint32_t, uint32_t*, void*)>(EXE_ADDRESS(0x005C12E8));
inline auto const &WriteFile = ImportSlot<int(CC_STDCALL*)(void*, const void*, uint32_t, uint32_t*, void*)>(EXE_ADDRESS(0x005C12C8));
inline auto const &GetFileSize = ImportSlot<uint32_t(CC_STDCALL*)(void*, uint32_t*)>(EXE_ADDRESS(0x005C12EC));
inline auto const &GlobalUnlock = ImportSlot<int32_t(CC_STDCALL*)(void*)>(EXE_ADDRESS(0x005C12F0));
inline auto const &GlobalLock = ImportSlot<void*(CC_STDCALL*)(void*)>(EXE_ADDRESS(0x005C12F4));
inline auto const &GlobalAlloc = ImportSlot<void*(CC_STDCALL*)(uint32_t, uint32_t)>(EXE_ADDRESS(0x005C12F8));
inline auto const &CloseHandle = ImportSlot<int(CC_STDCALL*)(void*)>(EXE_ADDRESS(0x005C1310));
inline auto const &CreateFileA = ImportSlot<void*(CC_STDCALL*)(const char*, uint32_t, uint32_t, void*, uint32_t, uint32_t, void*)>(EXE_ADDRESS(0x005C1314));
inline auto const &UnmapViewOfFile = ImportSlot<int(CC_STDCALL*)(void*)>(EXE_ADDRESS(0x005C132C));
inline auto const &MapViewOfFile = ImportSlot<void*(CC_STDCALL*)(void*, uint32_t, uint32_t, uint32_t, uint32_t)>(EXE_ADDRESS(0x005C1330));
inline auto const &CreateFileMappingA = ImportSlot<void*(CC_STDCALL*)(void*, void*, uint32_t, uint32_t, uint32_t, const char*)>(EXE_ADDRESS(0x005C1334));
inline auto const &IsBadReadPtr = ImportSlot<int32_t(CC_STDCALL*)(const void*, uint32_t)>(EXE_ADDRESS(0x005C135C));
inline auto const &OutputDebugStringA = ImportSlot<int(CC_STDCALL*)(const char*)>(EXE_ADDRESS(0x005C138C));
inline auto const &FindFirstFileA = ImportSlot<void*(CC_STDCALL*)(const char*, void*)>(EXE_ADDRESS(0x005C1368));
inline auto const &FindNextFileA = ImportSlot<int(CC_STDCALL*)(void*, void*)>(EXE_ADDRESS(0x005C1324));
inline auto const &FindClose = ImportSlot<int(CC_STDCALL*)(void*)>(EXE_ADDRESS(0x005C1384));
inline auto const &GetEnvironmentVariableA = ImportSlot<uint32_t(CC_STDCALL*)(const char*, char*, uint32_t)>(EXE_ADDRESS(0x005C1388));
inline auto const &GetModuleFileNameA = ImportSlot<uint32_t(CC_STDCALL*)(void*, char*, uint32_t)>(EXE_ADDRESS(0x005C1328));
} /* namespace kernel32 */

namespace oleaut32 {
inline auto const &SysStringLen = ImportSlot<UINT(WINAPI*)(BSTR)>(EXE_ADDRESS(0x005C17E0));
inline auto const &SysFreeString = ImportSlot<void(WINAPI*)(BSTR)>(EXE_ADDRESS(0x005C17E4));
} /* namespace oleaut32 */

namespace shell32 {
inline auto const &ShellExecuteA = ImportSlot<HINSTANCE(WINAPI*)(HWND, const char*, const char*, const char*, const char*, int)>(EXE_ADDRESS(0x005C17F4));
} /* namespace shell32 */

namespace user32 {
inline auto const &GetClipboardData = ImportSlot<void*(CC_STDCALL*)(uint32_t)>(EXE_ADDRESS(0x005C1870));
inline auto const &OpenClipboard = ImportSlot<int32_t(CC_STDCALL*)(void*)>(EXE_ADDRESS(0x005C1874));
inline auto const &SetDlgItemTextA = ImportSlot<int32_t(CC_STDCALL*)(void*, int, const char*)>(EXE_ADDRESS(0x005C1880));
inline auto const &IsDlgButtonChecked = ImportSlot<uint32_t(CC_STDCALL*)(void*, int)>(EXE_ADDRESS(0x005C1884));
inline auto const &GetDlgItemTextA = ImportSlot<uint32_t(CC_STDCALL*)(void*, int, char*, int)>(EXE_ADDRESS(0x005C1888));
inline auto const &EndDialog = ImportSlot<int32_t(CC_STDCALL*)(void*, intptr_t)>(EXE_ADDRESS(0x005C188C));
inline auto const &EmptyClipboard = ImportSlot<int32_t(CC_STDCALL*)()>(EXE_ADDRESS(0x005C18E4));
inline auto const &SetClipboardData = ImportSlot<void*(CC_STDCALL*)(uint32_t, void*)>(EXE_ADDRESS(0x005C18E8));
inline auto const &CloseClipboard = ImportSlot<int32_t(CC_STDCALL*)()>(EXE_ADDRESS(0x005C18EC));
inline auto const &LoadImageA = ImportSlot<HANDLE(CC_STDCALL*)(HINSTANCE, const char*, UINT, int, int, UINT)>(EXE_ADDRESS(0x005C18F0));
inline auto const &wsprintfA = ImportSlot<int(CC_CDECL*)(char*, const char*, ...)>(EXE_ADDRESS(0x005C1900));
inline auto const &MessageBoxA = ImportSlot<int32_t(CC_STDCALL*)(void*, const char*, const char*, uint32_t)>(EXE_ADDRESS(0x005C1898));
} /* namespace user32 */

namespace winmm {
inline auto const &timeGetTime = ImportSlot<uint32_t(CC_STDCALL*)(void)>(EXE_ADDRESS(0x005C194C));
} /* namespace winmm */

} /* namespace winapi */

#endif /* S4R_WIN32_IMPORTS_H */
