/*
 * engine/CEvn_Window.hpp - the window message event (EventEngine.dll): a CEvn_Event with the window handle at +0x18. The
 * record the engine writes to its recording file is the first 0x1C bytes of one.
 */
#ifndef S4R_CEVN_WINDOW_HPP
#define S4R_CEVN_WINDOW_HPP

#include "engine/CEvn_Event.hpp"

namespace engine {

struct CEvn_Window : CEvn_Event {
    void *hwnd; /* +0x18 */

    /* 0x18401986 (and 0x184019D3 with a null hwnd) */
    CEvn_Window(void *hwnd_, unsigned type_, unsigned wParam_, unsigned lParam_)
        : CEvn_Event(type_, wParam_, lParam_), hwnd(hwnd_)
    {
    }
};

static_assert(sizeof(CEvn_Window) == 0x1C, "CEvn_Window size");

} // namespace engine

#endif
