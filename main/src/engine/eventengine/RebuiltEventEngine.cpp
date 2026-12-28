/*
 * RebuiltEventEngine.cpp - the event engine of EventEngine.dll (engine::eventengine::RebuiltEventEngine): construction, the send
 * functions, OnEvent (record, GUI proc, registered handles), the message pump, the setters, RegisterHandle and the window
 * procedure. Port of the listing. The hook thunks are in EventEngineHooks.cpp.
 */
#include "engine/EvnEventType.hpp"
#include "engine/WinApi.hpp"
#include <string.h>
#include "UnwindGuard.hpp"
#include "engine/eventengine/RebuiltEventEngine.hpp"
#include "engine/eventengine/CEvn_Window.hpp"

#define EVN_VT_ENGINE 0x184030A0u /* RebuiltEventEngine vtable */

namespace engine {
namespace eventengine {

/* the window procedure (0x1840100A); GetEventFunction returns this address */
static void *const kWindowProcedure = reinterpret_cast<void *>(static_cast<uintptr_t>(0x1840100Au));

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

/* DefWindowProcA(hwnd, msg, wParam, lParam) */
int32_t DefWindowProcCall(void *hwnd, unsigned msg, unsigned wParam, unsigned lParam)
{
    return engine::winapi::user32::DefWindowProcA(static_cast<HWND>(hwnd), msg, wParam, static_cast<LPARAM>(lParam));
}

/* the dword at 0x18404200 of the C runtime's exit registration: RegisterExit tests it against -1 and passes its address on
 * (the name is a guess from that use) */
int &AtExitState() { return GAME_VAR(int, 0x18404200); }
} /* namespace */

/* 0x18401F94: 0 when RegisterExit registered fn, -1 otherwise (the original's neg/sbb/dec sequence) */
int RebuiltEventEngine::RegisterAtExit(void (*fn)())
{
    return RegisterExit(fn) != nullptr ? 0 : -1;
}

/* 0x18401F68 core: the atexit registration (IAT 0x18403044 _onexit while [0x18404200] == -1, else the CRT helper 0x1840222E) */
void *RebuiltEventEngine::RegisterExit(void (*fn)())
{
    if (AtExitState() == -1)
        return ((void *(CC_CDECL *)(void (*)()))IAT_PTR(0x18403044))(fn);
    return ((void *(CC_CDECL *)(void (*)(), void *, void *))0x1840222E)(fn, reinterpret_cast<void *>(&AtExitState()), reinterpret_cast<void *>(0x184041FCu));
}

RebuiltEventEngine::RebuiltEventEngine()
{
    InitFields();
}

/* 0x184011E4 */
void RebuiltEventEngine::InitFields()
{
    /* osParam8 (+8) and window (+0xC) are not written by the original constructor */
    vtable       = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_ENGINE));
    handles      = nullptr;
    recordFile   = nullptr;
    enabled      = 0;
    field15      = 0;
    tickCounter  = nullptr;
    locked       = 0;
    field20      = 0;
    guiEventProc = nullptr;
    Current()    = this;
}

/* 0x1840120C */
void RebuiltEventEngine::Destruct()
{
    vtable    = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_ENGINE));
    Current() = nullptr;
    if (handles) {
        while (handles->count != 0) {
            void *value = handles->sentinel->next->handle;
            handles->Erase(&value);
        }
        /* the list's deleting destructor (vtable slot 0, flags 1) */
        void *const *listVt = *static_cast<void *const *const *>(static_cast<void *>(handles));
        ((void (CC_THISCALL *)(void *, unsigned char))listVt[0])(handles, 1);
        handles = nullptr;
    }
}

/* 0x1840184C */
void RebuiltEventEngine::CopyFrom(const RebuiltEventEngine *src)
{
    Assign(src);
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_ENGINE));
}

/* 0x18401897: the same copy without the vtable; returns this */
RebuiltEventEngine *RebuiltEventEngine::Assign(const RebuiltEventEngine *src)
{
    handles      = src->handles;
    osParam8     = src->osParam8;
    window       = src->window;
    recordFile   = src->recordFile;
    enabled      = src->enabled;
    field15      = src->field15;
    tickCounter  = src->tickCounter;
    locked       = src->locked;
    field20      = src->field20;
    guiEventProc = src->guiEventProc;
    return this;
}

/* 0x1840125D */
void *RebuiltEventEngine::GetEventFunction() const
{
    return kWindowProcedure;
}

/* 0x18401265 */
bool RebuiltEventEngine::SendAMessage(CEvn_Event &ev)
{
    return OnEvent(ev);
}

/* 0x18401275 */
bool RebuiltEventEngine::SendRawLogicEvent(unsigned type, unsigned wParam, unsigned lParam, uint8_t player, unsigned logic18, uint16_t logic1c)
{
    if ((LogicGuard() & 1) == 0) {
        LogicGuard() |= 1;
        CEvn_Logic::SendStatic().ConstructDefault();
        RegisterAtExit(CEvn_Logic::DestructSendStatic);
    }
    CEvn_Logic &ev = CEvn_Logic::SendStatic();
    ev.logic18 = logic18;
    ev.logic1c = logic1c;
    ev.player  = player;
    ev.handled = 0;
    ev.lParam  = lParam;
    ev.type    = type;
    ev.wParam  = wParam;
    if (tickCounter)
        ev.extra = *tickCounter; /* the original keeps the old extra when the counter pointer is null */
    return OnEvent(ev);
}

/* 0x18401300 */
bool RebuiltEventEngine::SendRawWindowEvent(void *hwnd, unsigned type, unsigned wParam, unsigned lParam)
{
    if ((WindowGuard() & 1) == 0) {
        WindowGuard() |= 1;
        CEvn_Window::SendStatic().Construct(nullptr, 0, 0, 0);
        RegisterAtExit(CEvn_Window::DestructSendStatic);
    }
    CEvn_Window &ev = CEvn_Window::SendStatic();
    ev.hwnd    = hwnd;
    ev.lParam  = lParam;
    ev.type    = type;
    ev.wParam  = wParam;
    ev.handled = 0;
    if (tickCounter)
        ev.extra = *tickCounter;
    return OnEvent(ev);
}

/* 0x18401380 */
bool RebuiltEventEngine::SendRawEvent(unsigned type, unsigned wParam, unsigned lParam)
{
    if ((EventGuard() & 1) == 0) {
        EventGuard() |= 1;
        CEvn_Event::SendStatic().ConstructDefault();
        RegisterAtExit(CEvn_Event::DestructSendStatic);
    }
    CEvn_Event &ev = CEvn_Event::SendStatic();
    ev.lParam  = lParam;
    ev.type    = type;
    ev.wParam  = wParam;
    ev.handled = 0;
    if (tickCounter)
        ev.extra = *tickCounter;
    return OnEvent(ev);
}

/* 0x1840142C: (1) when enabled and the event is a game message (type < 0x79, not 1) and a counter exists, the counter's DWORD
 * and a CEvn_Window-shaped record of the event (0x1C bytes, hwnd null) are written to the recording file; (2) the GUI proc gets
 * &ev.type and may stop the dispatch; (3) every registered handle gets the event (vtable slot 0, stdcall with the handle first). */
bool RebuiltEventEngine::OnEvent(CEvn_Event &ev)
{
    if (enabled != 0 && ev.type < 0x79 && ev.type != 1 && tickCounter != nullptr) {
        CEvn_Window record;
        record.Construct(ev.type, ev.wParam, ev.lParam);
        /* the original passes the address of its own argument slot as lpNumberOfBytesWritten: a local here */
        DWORD written = 0;
        engine::winapi::kernel32::WriteFile(recordFile, tickCounter, 4, &written, nullptr);
        engine::winapi::kernel32::WriteFile(recordFile, &record, 0x1C, &written, nullptr);
    }
    if (guiEventProc != nullptr) {
        if (((bool (CC_STDCALL *)(void *))guiEventProc)(&ev.type))
            return true;
    }
    if (handles != nullptr && handles->count != 0) {
        EvnNode *end  = handles->sentinel;
        EvnNode *node = end->next;
        while (node != end) {
            void *handle = node->handle;
            void *const *handleVt = *static_cast<void *const *const *>(handle);
            if (((bool (CC_STDCALL *)(void *, CEvn_Event *))handleVt[0])(handle, &ev))
                return true;
            node = node->next;
        }
    }
    return false;
}

/* 0x18401559 */
bool RebuiltEventEngine::UnRegisterHandle(void *handle)
{
    if (handle == nullptr || handles == nullptr || handles->count == 0)
        return false;
    EvnNode *end = handles->sentinel;
    for (EvnNode *node = end->next; node != end; node = node->next) {
        if (node->handle == handle) {
            void *value = node->handle;
            handles->Erase(&value);
            return true;
        }
    }
    return false;
}

/* 0x184014E8 (stdcall, ret 8). The original's SEH frame (handler 0x1840227E, scope table 0x18403368) has one unwind action: when an
 * exception leaves the state-0 part (the Construct call), it frees the new list storage (FreeNode). The msvc6::UnwindGuard below does
 * the same. The list is created on the first registration; the value is inserted before the first node of the ring (the sentinel's
 * next). Returns true when the list exists after the insert. */
bool RebuiltEventEngine::RegisterHandle(void *handle)
{
    if (handle == nullptr)
        return false;
    if (handles == nullptr) {
        void *storage = ((void *(CC_CDECL *)(unsigned))IAT_PTR(0x18403038))(sizeof(EvnHandleList));
        EvnHandleList *list = nullptr;
        if (storage != nullptr) {
            msvc6::UnwindGuard onThrow([&] { EvnHandleList::FreeNode(static_cast<EvnNode *>(storage)); });
            list = reinterpret_cast<EvnHandleList *>(storage)->Construct();
            onThrow.Dismiss();
        }
        handles = list;
    }
    if (handles == nullptr)
        return false;
    EvnHandleList *list = handles;
    EvnNode *position   = list->sentinel->next;
    EvnNode *out        = nullptr;
    void *value         = handle;
    list->Insert(&out, position, &value);
    return true;
}

/* 0x1840100A (stdcall, ret 0x10). Routes (from the listing; the key routes read the modifiers, the mouse routes add the alt bit to
 * wParam when alt is down):
 *   0x02 -> 4, 0x03 -> 2, 0x05 -> 3, 0x08 -> 0x6E, 0x10 -> 0x75, 0x1C -> 0x16, 0xA0 -> 6, 0x111 -> 0, 0x200 -> 5 (plain)
 *   0x100 -> 0xB and 0x104 -> 0xC (keys, shift by GetAsyncKeyState), 0x101 -> 0x14 and 0x102 -> 0xD (keys, shift by GetKeyState)
 *   0x201 -> 7, 0x202 -> 8, 0x204 -> 9, 0x205 -> 0xA (mouse), 0x20A -> 0xE (alt only)
 * Any other message: DefWindowProcA. The event goes to the current engine (0 when there is none or it is locked): handled
 * gives 0; otherwise DefWindowProcA gets the original arguments. */
int32_t RebuiltEventEngine::WindowProcedure(void *hwnd, unsigned msg, unsigned wParam, unsigned lParam)
{
    enum class Route { Default, Plain, Key, Mouse, AltOnly };
    Route route    = Route::Default;
    unsigned type  = 0;
    bool shiftAsync = false;
    switch (msg) {
    case 0x02: route = Route::Plain; type = engine::EvnEventType::kWindowDestroyed; break;
    case 0x03: route = Route::Plain; type = engine::EvnEventType::kWindowMoved; break;
    case 0x05: route = Route::Plain; type = engine::EvnEventType::kWindowSized; break;
    case 0x08: route = Route::Plain; type = engine::EvnEventType::kKillFocus; break;
    case 0x10: route = Route::Plain; type = engine::EvnEventType::kWindowClose; break;
    case 0x1C: route = Route::Plain; type = engine::EvnEventType::kActivateApp; break;
    case 0xA0: route = Route::Plain; type = engine::EvnEventType::kNcMouseMove; break;
    case 0x100: route = Route::Key; type = engine::EvnEventType::kKeyDown; shiftAsync = true; break;
    case 0x101: route = Route::Key; type = engine::EvnEventType::kKeyUp; break;
    case 0x102: route = Route::Key; type = engine::EvnEventType::kChar; break;
    case 0x104: route = Route::Key; type = engine::EvnEventType::kSysKeyDown; shiftAsync = true; break;
    case 0x111: route = Route::Plain; type = engine::EvnEventType::kMenuCommand; break;
    case 0x200: route = Route::Plain; type = engine::EvnEventType::kMouseMove; break;
    case 0x201: route = Route::Mouse; type = engine::EvnEventType::kLeftButtonDown; break;
    case 0x202: route = Route::Mouse; type = engine::EvnEventType::kLeftButtonUp; break;
    case 0x204: route = Route::Mouse; type = engine::EvnEventType::kRightButtonDown; break;
    case 0x205: route = Route::Mouse; type = engine::EvnEventType::kRightButtonUp; break;
    case 0x20A: route = Route::AltOnly; type = engine::EvnEventType::kMouseWheel; break;
    default: break;
    }
    if (route == Route::Default)
        return DefWindowProcCall(hwnd, msg, wParam, lParam);

    /* the original also clears bit 4 of its lParam argument slot on the mouse routes; that slot is not read afterwards (the
     * event and the fallback use the values below), so the port leaves it out */
    unsigned sendWParam = wParam;
    unsigned sendLParam = lParam;
    if (route == Route::Key)
        sendLParam = KeyModifiers(shiftAsync);
    if (route == Route::Mouse || route == Route::AltOnly) {
        if (KeyDownBy(false, 0x12))
            sendWParam |= 0x10;
    }

    RebuiltEventEngine *engine = Current();
    if (engine == nullptr || engine->locked != 0)
        return 0;
    if (engine->SendRawWindowEvent(hwnd, type, sendWParam, sendLParam))
        return 0;
    return DefWindowProcCall(hwnd, msg, wParam, lParam);
}

/* 0x1840159E: the message pump. PeekMessageA(NOREMOVE) first; no message: true; GetMessageA: 0 (WM_QUIT) gives false. */
bool RebuiltEventEngine::DispatchSystemMessages()
{
    MSG msg;
    msg.hwnd = static_cast<HWND>(window);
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

/* 0x18401600 */
void RebuiltEventEngine::SetOSParam(unsigned value)
{
    osParam8 = value;
}

/* 0x1840160E */
void RebuiltEventEngine::SetGuiEventProc(void *proc)
{
    guiEventProc = proc;
}

/* 0x18401804 */
void RebuiltEventEngine::SetOSParam1(unsigned value)
{
    window = reinterpret_cast<void *>(static_cast<uintptr_t>(value));
}

/* 0x18401812 */
void RebuiltEventEngine::LockEventEngine(bool lock)
{
    locked = static_cast<uint8_t>(lock);
}

/* 0x18401820 */
void RebuiltEventEngine::SetTickPointer(unsigned *tick)
{
    tickCounter = tick;
}

/* 0x1840182E */
unsigned RebuiltEventEngine::GetCurrentTickCounter() const
{
    return tickCounter ? *tickCounter : 0;
}

/* 0x18401842 */
bool RebuiltEventEngine::IsEventEngineLocked() const
{
    return locked != 0;
}

} // namespace eventengine
} // namespace engine
