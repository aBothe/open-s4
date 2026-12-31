/* EditorApplicationWindowClass.cpp - RegisterEditorWindowClasses (0x406450) and InvalidateClientArea (0x406950) */
#include "application/EditorApplicationFunctions.hpp"

#include "application/EditorApplicationGlobals.hpp"
#include "mainwindow/MainWindowLargeFunctions.hpp"
#include "mainwindow/WindowProcedure.hpp"

namespace editor::application {

namespace {

constexpr UINT kWindowClassStyle = CS_HREDRAW | CS_VREDRAW;
constexpr WORD kCursorArrowResource = 0x7F00;   /* IDC_ARROW as the original passes it */
constexpr WORD kIconResource = 0x65;
constexpr WORD kMenuResource = 0x66;

/* the window procedures of the two classes: 0x406550 (MainWindowProc) and 0x4086C0 (WindowProcedure) */
WNDPROC FirstWindowProcedure()
{
    return mainwindow::MainWindowProc;
}

WNDPROC SecondWindowProcedure()
{
    return mainwindow::WindowProcedure;
}

} // namespace

/* 0x406450 (cdecl, one argument: the instance; ret; returns ax, the atom of the second class, 0 when it fails)
 * Registers two window classes. When the second fails, the first is unregistered again. Both are registered with the
 * arrow cursor; the first with an icon and a menu resource. */
uint32_t RegisterEditorWindowClasses(HINSTANCE instance)
{
    WNDCLASSEXA first{};
    first.cbSize = sizeof(WNDCLASSEXA);
    first.style = kWindowClassStyle;
    first.lpfnWndProc = FirstWindowProcedure();
    first.hInstance = instance;
    first.hIcon = LoadIconA(instance, MAKEINTRESOURCEA(kIconResource));
    first.hCursor = LoadCursorA(nullptr, MAKEINTRESOURCEA(kCursorArrowResource));
    first.lpszMenuName = MAKEINTRESOURCEA(kMenuResource);
    first.lpszClassName = FirstWindowClassName();
    if (RegisterClassExA(&first) == 0)
        return 0;

    WNDCLASSEXA second{};
    second.cbSize = sizeof(WNDCLASSEXA);
    second.style = kWindowClassStyle;
    second.lpfnWndProc = SecondWindowProcedure();
    second.hInstance = instance;
    second.hCursor = LoadCursorA(nullptr, MAKEINTRESOURCEA(kCursorArrowResource));
    second.lpszClassName = SecondWindowClassName();
    const ATOM secondAtom = RegisterClassExA(&second);
    if (secondAtom == 0)
        UnregisterClassA(FirstWindowClassName(), instance);
    return secondAtom;
}

/* 0x406950 (cdecl, one argument: the window; ret)
 * Invalidates the whole client area of the window; nothing for a null window. */
void InvalidateClientArea(HWND window)
{
    if (window == nullptr)
        return;
    RECT clientRectangle{};
    GetClientRect(window, &clientRectangle);
    InvalidateRect(window, &clientRectangle, FALSE);
}

} // namespace editor::application
