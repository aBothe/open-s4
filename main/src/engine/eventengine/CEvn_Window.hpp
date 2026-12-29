/*
 * CEvn_Window.hpp - engine::eventengine::CEvn_Window (EventEngine.dll): a CEvn_Event with the window handle at +0x18.
 * Vtable 0x184030B8 (the constructors set 0x184030A8 first and then this one). The record OnEvent writes to the recording file
 * is the first 0x1C bytes of this object.
 */
#ifndef S4R_EVENTENGINE_CEVN_WINDOW_HPP
#define S4R_EVENTENGINE_CEVN_WINDOW_HPP

#include <stddef.h>
#include "engine/eventengine/CEvn_Event.hpp"

namespace engine {
namespace eventengine {

class CEvn_Window : public CEvn_Event {
public:
    void *hwnd; /* +0x18 */

    /* 0x18401986 (thiscall, ret 0x10): hwnd, type, wParam, lParam */
    void Construct(void *hwnd_, unsigned type_, unsigned wParam_, unsigned lParam_);
    /* 0x184019D3 (thiscall, ret 0xC): type, wParam, lParam; hwnd is null */
    void Construct(unsigned type_, unsigned wParam_, unsigned lParam_);
    /* 0x18401A38 (thiscall, plain ret): sets the vtable to CEvn_Event's */
    void Destruct();
    /* the atexit callback of the static CEvn_Window (0x18401376) */
    static void DestructSendStatic();

    /* the static CEvn_Window used by SendRawWindowEvent (0x184041C0) */
    static CEvn_Window &SendStatic();
};

static_assert(offsetof(CEvn_Window, hwnd) == 0x18, "CEvn_Window::hwnd");

} // namespace eventengine
} // namespace engine

#endif
