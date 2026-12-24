/*
 * CEvn_Window.cpp - the window event of EventEngine.dll (engine::eventengine::CEvn_Window). Two constructors (0x18401986 with
 * the hwnd, 0x184019D3 without it) and the destructor of the static instance (0x18401A38). The hook thunks are in
 * EventEngineHooks.cpp.
 */
#include "engine/eventengine/CEvn_Window.hpp"
#include "engine/eventengine/RebuiltEventEngine.hpp"

#define EVN_VT_EVENT  0x184030A8u /* CEvn_Event vtable */
#define EVN_VT_WINDOW 0x184030B8u /* CEvn_Window vtable */

namespace engine {
namespace eventengine {

CEvn_Window &CEvn_Window::SendStatic()
{
    return GAME_VAR(CEvn_Window, 0x184041C0);
}

/* 0x18401376 (the atexit stub of the static): mov ecx, 0x184041C0; jmp ~CEvn_Window */
void CEvn_Window::DestructSendStatic()
{
    SendStatic().Destruct();
}

/* 0x18401986 */
void CEvn_Window::Construct(void *hwnd_, unsigned type_, unsigned wParam_, unsigned lParam_)
{
    handled = 0;
    vtable  = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_EVENT));
    type    = type_;
    wParam  = wParam_;
    lParam  = lParam_;
    extra   = CurrentExtra();
    vtable  = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_WINDOW));
    hwnd    = hwnd_;
}

/* 0x184019D3: the hwnd is null */
void CEvn_Window::Construct(unsigned type_, unsigned wParam_, unsigned lParam_)
{
    type    = type_;
    vtable  = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_EVENT));
    wParam  = wParam_;
    lParam  = lParam_;
    handled = 0;
    extra   = CurrentExtra();
    hwnd    = nullptr;
    vtable  = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_WINDOW));
}

/* 0x18401A38 */
void CEvn_Window::Destruct()
{
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_EVENT));
}

} // namespace eventengine
} // namespace engine
