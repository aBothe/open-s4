/*
 * WinApi.hpp - the Windows API functions the engine calls, grouped by their DLL in sub-namespaces of engine::winapi:
 * engine::winapi::kernel32, user32, gdi32, advapi32 and oleaut32. Each name is a using-declaration of the windows.h
 * function, so a call such as engine::winapi::user32::GetDC(hwnd) is the direct Win32 call (no import-slot cast).
 */
#ifndef S4R_ENGINE_WINAPI_HPP
#define S4R_ENGINE_WINAPI_HPP

#include "msvc6.h"

namespace engine::winapi {

namespace kernel32 {
using ::CloseHandle;
using ::DeleteFileA;
using ::FlushFileBuffers;
using ::GetFileSize;
using ::GetLastError;
using ::GetModuleHandleA;
using ::GetProcAddress;
using ::GetTickCount;
using ::MulDiv;
using ::MultiByteToWideChar;
using ::ReadFile;
using ::SetFilePointer;
using ::SetLastError;
using ::WriteFile;
} /* namespace kernel32 */

namespace user32 {
using ::ClipCursor;
using ::DefWindowProcA;
using ::DispatchMessageA;
using ::GetAsyncKeyState;
using ::GetCursorPos;
using ::GetDC;
using ::GetKeyState;
using ::GetMessageA;
using ::IsIconic;
using ::LoadBitmapA;
using ::LoadCursorA;
using ::PeekMessageA;
using ::ReleaseDC;
using ::ScreenToClient;
using ::SetClassLongA;
using ::SetCursor;
using ::ShowCursor;
using ::TranslateMessage;
using ::wsprintfA;
} /* namespace user32 */

namespace gdi32 {
using ::BitBlt;
using ::CreateCompatibleDC;
using ::CreateFontA;
using ::DeleteDC;
using ::DeleteObject;
using ::ExtTextOutA;
using ::SetPixelV;
using ::GetDeviceCaps;
using ::GetPixel;
using ::GetTextExtentPoint32A;
using ::SelectObject;
using ::SetBkColor;
using ::SetBkMode;
using ::SetTextAlign;
using ::SetTextColor;
using ::TextOutA;
} /* namespace gdi32 */

namespace advapi32 {
using ::RegCloseKey;
using ::RegOpenKeyExA;
using ::RegQueryValueExA;
} /* namespace advapi32 */

namespace oleaut32 {
using ::SysAllocString;
} /* namespace oleaut32 */

} /* namespace engine::winapi */

#endif /* S4R_ENGINE_WINAPI_HPP */
