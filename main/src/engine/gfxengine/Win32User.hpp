/*
 * Win32User.hpp - the user32.dll functions that GfxEngine.dll imports, called by their Win32 names.
 *
 * GfxEngine.dll calls user32 through its own import table, at fixed addresses in its image (0x18C31080 to 0x18C310A8).
 * Each function below calls one of those import slots with the Win32 signature, so the rebuilt code does not repeat
 * the function-pointer casts. The slot-to-name pairs come from a listing of GfxEngine.dll's imports:
 *   0x18C31080 ShowCursor          0x18C31084 IsIconic           0x18C31088 ClipCursor
 *   0x18C3108C ScreenToClient      0x18C31090 GetCursorPos       0x18C31094 LoadBitmapA
 *   0x18C31098 GetDC               0x18C3109C ReleaseDC          0x18C310A0 LoadCursorA
 *   0x18C310A4 SetClassLongA       0x18C310A8 SetCursor
 * The calls are made from the rebuilt code only: the functions are in namespace engine::gfxengine::user32 so they do
 * not clash with the windows.h declarations, and the slots are used because the DLL is loaded with its own imports.
 */
#ifndef S4R_ENGINE_GFXENGINE_WIN32USER_HPP
#define S4R_ENGINE_GFXENGINE_WIN32USER_HPP

#include "msvc6.h"

namespace engine::gfxengine::user32 {

inline int ShowCursor(BOOL show)
{
    return ((int(CC_STDCALL *)(BOOL))IAT_PTR(0x18C31080))(show);
}

inline BOOL IsIconic(HWND wnd)
{
    return ((BOOL(CC_STDCALL *)(HWND))IAT_PTR(0x18C31084))(wnd);
}

inline BOOL ClipCursor(const RECT *rect)
{
    return ((BOOL(CC_STDCALL *)(const RECT *))IAT_PTR(0x18C31088))(rect);
}

inline BOOL ScreenToClient(HWND wnd, POINT *point)
{
    return ((BOOL(CC_STDCALL *)(HWND, POINT *))IAT_PTR(0x18C3108C))(wnd, point);
}

inline BOOL GetCursorPos(POINT *point)
{
    return ((BOOL(CC_STDCALL *)(POINT *))IAT_PTR(0x18C31090))(point);
}

inline HBITMAP LoadBitmapA(HINSTANCE instance, LPCSTR name)
{
    return ((HBITMAP(CC_STDCALL *)(HINSTANCE, LPCSTR))IAT_PTR(0x18C31094))(instance, name);
}

inline HDC GetDC(HWND wnd)
{
    return ((HDC(CC_STDCALL *)(HWND))IAT_PTR(0x18C31098))(wnd);
}

inline int ReleaseDC(HWND wnd, HDC dc)
{
    return ((int(CC_STDCALL *)(HWND, HDC))IAT_PTR(0x18C3109C))(wnd, dc);
}

inline HCURSOR LoadCursorA(HINSTANCE instance, LPCSTR name)
{
    return ((HCURSOR(CC_STDCALL *)(HINSTANCE, LPCSTR))IAT_PTR(0x18C310A0))(instance, name);
}

inline DWORD SetClassLongA(HWND wnd, int index, LONG value)
{
    return ((DWORD(CC_STDCALL *)(HWND, int, LONG))IAT_PTR(0x18C310A4))(wnd, index, value);
}

inline HCURSOR SetCursor(HCURSOR cursor)
{
    return ((HCURSOR(CC_STDCALL *)(HCURSOR))IAT_PTR(0x18C310A8))(cursor);
}

} /* namespace engine::gfxengine::user32 */

#endif /* S4R_ENGINE_GFXENGINE_WIN32USER_HPP */
