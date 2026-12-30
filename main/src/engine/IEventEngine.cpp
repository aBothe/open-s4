/*
 * engine/IEventEngine.cpp - the event engine of EventEngine.dll, ported from its listing (addresses 0x184xxxxx), and the
 * game's deleting destructor 0x583230.
 */
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "engine/CEvn_Window.hpp"
#include "engine/EventHandleList.hpp"
#include "engine/WinApi.hpp"
#include "msvc6_runtime.hpp"

namespace engine {
namespace {

/* the original sign-extends the SHORT (movsx) and tests bit 27, which is the SHORT's sign bit: true when the key is down.
 * async selects GetAsyncKeyState, otherwise GetKeyState */
bool KeyDownBy(bool async, int vk)
{
    const int32_t state = async ? static_cast<int32_t>(engine::winapi::user32::GetAsyncKeyState(vk)) : static_cast<int32_t>(engine::winapi::user32::GetKeyState(vk));
    return (state & 0x08000000) != 0;
}

/* the modifier flags of a keyboard message: alt 0x10, ctrl 8, shift 4; alt+ctrl alone (0x18) becomes alt (0x10). The shift
 * state comes from GetAsyncKeyState for the WM_KEYDOWN and WM_SYSKEYDOWN routes and from GetKeyState for the others. */
unsigned KeyModifiers(bool shiftAsync)
{
    unsigned flags = 0;
    if (KeyDownBy(false, 0x12))
        flags = 0x10;
    if (KeyDownBy(false, 0x11))
        flags |= 8;
    if (KeyDownBy(shiftAsync, 0x10))
        flags |= 4;
    if (flags == 0x18)
        flags = 0x10;
    return flags;
}

} // namespace

IEventEngine::IEventEngine()
    : handles(nullptr), recordFile(nullptr), recording(0), unused15(0), tickCounter(nullptr), locked(0), unused20(0),
      guiEventProc(nullptr)
{
    /* osParameter and window are not written by the original constructor */
    Current() = this;
}

IEventEngine::~IEventEngine()
{
    Current() = nullptr;
    if (handles != nullptr) {
        handles->~EventHandleList();
        msvc6::OperatorDelete(handles);
        handles = nullptr;
    }
}

void IEventEngine::operator delete(void *block)
{
    msvc6::OperatorDelete(block);
}

void *IEventEngine::DeletingDestructor(uint8_t flags)
{
    this->IEventEngine::~IEventEngine();
    if (flags & 1)
        msvc6::OperatorDelete(this);
    return this;
}

WNDPROC IEventEngine::GetEventFunction() const
{
    return &IEventEngine::WindowProcedure;
}

void IEventEngine::SetGuiEventProc(void *proc)
{
    guiEventProc = proc;
}

bool IEventEngine::SendAMessage(CEvn_Event &event)
{
    /* when recording, the tick counter and a window event record go to the record file */
    if (recording != 0 && event.type < 0x79 && event.type != 1 && tickCounter != nullptr) {
        CEvn_Window record(nullptr, event.type, event.wParam, event.lParam);
        DWORD written = 0;
        engine::winapi::kernel32::WriteFile(recordFile, tickCounter, 4, &written, nullptr);
        engine::winapi::kernel32::WriteFile(recordFile, &record, sizeof record, &written, nullptr);
    }
    if (guiEventProc != nullptr) {
        using GuiEventProc = bool(CC_STDCALL *)(void *);
        if (reinterpret_cast<GuiEventProc>(guiEventProc)(&event.type))
            return true;
    }
    if (handles != nullptr && handles->count != 0) {
        /* the handles are objects of different classes: the call is to vtable slot 0, stdcall, the handle first. The next
         * node is read after the call, as the original does: a handler may change the list. */
        using HandleEvent = bool(CC_STDCALL *)(void *, CEvn_Event *);
        EventHandleNode *const end = handles->sentinel;
        for (EventHandleNode *node = end->next; node != end; node = node->next) {
            void *const handle = node->handle;
            void *const *const vtable = *static_cast<void *const *const *>(handle);
            if (reinterpret_cast<HandleEvent>(vtable[0])(handle, &event))
                return true;
        }
    }
    return false;
}

bool IEventEngine::SendWindowEvent(void *hwnd, unsigned type, unsigned wParam, unsigned lParam)
{
    /* one static event, as in the original: a window message that arrives while it is being handled overwrites it. The DLL
     * runs no dynamic initialisers, so the object is constructed in place on the first use. */
    static CEvn_Window *event;
    alignas(4) static unsigned char storage[sizeof(CEvn_Window)];
    if (event == nullptr)
        event = ::new (static_cast<void *>(storage)) CEvn_Window(nullptr, 0, 0, 0);
    event->hwnd    = hwnd;
    event->lParam  = lParam;
    event->type    = type;
    event->wParam  = wParam;
    event->handled = 0;
    if (tickCounter != nullptr)
        event->extra = *tickCounter; /* without a counter the old extra stays */
    return SendAMessage(*event);
}

bool IEventEngine::RegisterHandle(void *handle)
{
    if (handle == nullptr)
        return false;
    if (handles == nullptr) {
        void *const storage = msvc6::OperatorNew(sizeof(EventHandleList));
        if (storage == nullptr)
            return false;
        handles = ::new (storage) EventHandleList;
    }
    handles->InsertFirst(handle);
    return true;
}

bool IEventEngine::UnRegisterHandle(void *handle)
{
    if (handle == nullptr || handles == nullptr || handles->count == 0 || !handles->Contains(handle))
        return false;
    handles->Erase(handle);
    return true;
}

/* 0x1840100A (stdcall, ret 0x10). Routes (from the listing; the key routes read the modifiers, the mouse routes add the alt bit
 * to wParam when alt is down):
 *   0x02 -> 4, 0x03 -> 2, 0x05 -> 3, 0x08 -> 0x6E, 0x10 -> 0x75, 0x1C -> 0x16, 0xA0 -> 6, 0x111 -> 0, 0x200 -> 5 (plain)
 *   0x100 -> 0xB and 0x104 -> 0xC (keys, shift by GetAsyncKeyState), 0x101 -> 0x14 and 0x102 -> 0xD (keys, shift by GetKeyState)
 *   0x201 -> 7, 0x202 -> 8, 0x204 -> 9, 0x205 -> 0xA (mouse), 0x20A -> 0xE (alt only)
 * Any other message: DefWindowProcA. The event goes to the current engine (0 when there is none or it is locked): handled
 * gives 0; otherwise DefWindowProcA gets the original arguments. */
LRESULT CC_STDCALL IEventEngine::WindowProcedure(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    enum class Route { Default, Plain, Key, Mouse, AltOnly };
    Route route     = Route::Default;
    unsigned type   = 0;
    bool shiftAsync = false;
    switch (message) {
    case 0x02: route = Route::Plain; type = EvnEventType::kWindowDestroyed; break;
    case 0x03: route = Route::Plain; type = EvnEventType::kWindowMoved; break;
    case 0x05: route = Route::Plain; type = EvnEventType::kWindowSized; break;
    case 0x08: route = Route::Plain; type = EvnEventType::kKillFocus; break;
    case 0x10: route = Route::Plain; type = EvnEventType::kWindowClose; break;
    case 0x1C: route = Route::Plain; type = EvnEventType::kActivateApp; break;
    case 0xA0: route = Route::Plain; type = EvnEventType::kNcMouseMove; break;
    case 0x100: route = Route::Key; type = EvnEventType::kKeyDown; shiftAsync = true; break;
    case 0x101: route = Route::Key; type = EvnEventType::kKeyUp; break;
    case 0x102: route = Route::Key; type = EvnEventType::kChar; break;
    case 0x104: route = Route::Key; type = EvnEventType::kSysKeyDown; shiftAsync = true; break;
    case 0x111: route = Route::Plain; type = EvnEventType::kMenuCommand; break;
    case 0x200: route = Route::Plain; type = EvnEventType::kMouseMove; break;
    case 0x201: route = Route::Mouse; type = EvnEventType::kLeftButtonDown; break;
    case 0x202: route = Route::Mouse; type = EvnEventType::kLeftButtonUp; break;
    case 0x204: route = Route::Mouse; type = EvnEventType::kRightButtonDown; break;
    case 0x205: route = Route::Mouse; type = EvnEventType::kRightButtonUp; break;
    case 0x20A: route = Route::AltOnly; type = EvnEventType::kMouseWheel; break;
    default: break;
    }
    if (route == Route::Default)
        return engine::winapi::user32::DefWindowProcA(hwnd, message, wParam, lParam);

    /* the original also clears bit 4 of its lParam argument slot on the mouse routes; that slot is not read afterwards (the
     * event and the fallback use the values below), so the port leaves it out */
    unsigned sendWParam = static_cast<unsigned>(wParam);
    unsigned sendLParam = static_cast<unsigned>(lParam);
    if (route == Route::Key)
        sendLParam = KeyModifiers(shiftAsync);
    if (route == Route::Mouse || route == Route::AltOnly) {
        if (KeyDownBy(false, 0x12))
            sendWParam |= 0x10;
    }

    IEventEngine *const events = Current();
    if (events == nullptr || events->locked != 0)
        return 0;
    if (events->SendWindowEvent(hwnd, type, sendWParam, sendLParam))
        return 0;
    return engine::winapi::user32::DefWindowProcA(hwnd, message, wParam, lParam);
}

/* 0x1840159E: PeekMessageA(NOREMOVE) first; no message: true; GetMessageA: 0 (WM_QUIT) gives false. */
bool IEventEngine::DispatchSystemMessages()
{
    MSG msg;
    msg.hwnd = window;
    for (;;) {
        BOOL peeked = engine::winapi::user32::PeekMessageA(&msg, nullptr, 0, 0, 0);
        if (!peeked)
            return true;
        BOOL got = engine::winapi::user32::GetMessageA(&msg, nullptr, 0, 0);
        if (!got)
            return false;
        engine::winapi::user32::TranslateMessage(&msg);
        engine::winapi::user32::DispatchMessageA(&msg);
    }
}

} // namespace engine

void *CC_THISCALL S4R_IEventEngine_DeletingDestructor(engine::IEventEngine *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
