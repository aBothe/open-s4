/*
 * RebuiltEventEngine.cpp - the event engine of EventEngine.dll (engine::eventengine::RebuiltEventEngine): construction, the send
 * functions, OnEvent (record, GUI proc, registered handles), the message pump and the setters. Port of the listing. The
 * hook thunks are in EventEngineHooks.cpp.
 *
 * NOT PORTED here:
 *  - RegisterHandle (0x184014E8): installs an SEH frame (fs:[0], the handler at 0x1840227E through 0x18401FC0).
 *  - The window procedure 0x1840100A: GetEventFunction returns its address; the body is not ported.
 */
#include <string.h>
#include "engine/eventengine/RebuiltEventEngine.hpp"
#include "engine/eventengine/CEvn_Window.hpp"

#define EVN_VT_ENGINE 0x184030A0u /* RebuiltEventEngine vtable */

namespace engine {
namespace eventengine {

/* the window procedure (0x1840100A); its body is not ported, the address is what GetEventFunction returns */
static void *const kWindowProcedure = reinterpret_cast<void *>(static_cast<uintptr_t>(0x1840100Au));

/* 0x18401F94: 0 when RegisterExit registered fn, -1 otherwise (the original's neg/sbb/dec sequence) */
int RebuiltEventEngine::RegisterAtExit(void (*fn)())
{
    return RegisterExit(fn) != nullptr ? 0 : -1;
}

/* 0x18401F68 core: the atexit registration (IAT 0x18403044 _onexit while [0x18404200] == -1, else the CRT helper 0x1840222E) */
void *RebuiltEventEngine::RegisterExit(void (*fn)())
{
    if (GAME_VAR(int, 0x18404200) == -1)
        return ((void *(CC_CDECL *)(void (*)()))IAT_PTR(0x18403044))(fn);
    return ((void *(CC_CDECL *)(void (*)(), void *, void *))0x1840222E)(fn, reinterpret_cast<void *>(0x18404200u), reinterpret_cast<void *>(0x184041FCu));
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
        ((BOOL (WINAPI *)(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED))IAT_PTR(0x18403004))(recordFile, tickCounter, 4, &written, nullptr);
        ((BOOL (WINAPI *)(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED))IAT_PTR(0x18403004))(recordFile, &record, 0x1C, &written, nullptr);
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

/* 0x1840159E: the message pump. PeekMessageA(NOREMOVE) first; no message: true; GetMessageA: 0 (WM_QUIT) gives false. */
bool RebuiltEventEngine::DispatchSystemMessages()
{
    MSG msg;
    msg.hwnd = static_cast<HWND>(window);
    for (;;) {
        BOOL peeked = ((BOOL (WINAPI *)(LPMSG, HWND, UINT, UINT, UINT))IAT_PTR(0x18403068))(&msg, nullptr, 0, 0, 0);
        if (!peeked)
            return true;
        BOOL got = ((BOOL (WINAPI *)(LPMSG, HWND, UINT, UINT))IAT_PTR(0x18403064))(&msg, nullptr, 0, 0);
        if (!got)
            return false;
        ((BOOL (WINAPI *)(const MSG *))IAT_PTR(0x18403060))(&msg);
        ((LRESULT (WINAPI *)(const MSG *))IAT_PTR(0x1840305C))(&msg);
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
