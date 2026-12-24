/*
 * RebuiltEventEngine.hpp - engine::eventengine::RebuiltEventEngine (EventEngine.dll, image base 0x18400000). Vtable 0x184030A0.
 * Member names follow engine::IEventEngine (engine/IEventEngine.hpp) where the meaning is the same. Differences from the listing:
 * +0x18 is a pointer to a DWORD (the tick counter: SetTickPointer stores it, GetCurrentTickCounter returns *(+0x18), OnEvent writes
 * the DWORD at it to the recording file), not a handle record. +0x0C is the window handle used by DispatchSystemMessages (MSG.hwnd).
 * +0x10 is the recording file HANDLE.
 */
#ifndef S4R_EVENTENGINE_REBUILTEVENTENGINE_HPP
#define S4R_EVENTENGINE_REBUILTEVENTENGINE_HPP

#include "msvc6.h"
#include "engine/eventengine/EvnHandleList.hpp"
#include "engine/eventengine/CEvn_Event.hpp"
#include "engine/eventengine/CEvn_Logic.hpp"

namespace engine {
namespace eventengine {

class RebuiltEventEngine {
public:
    void           *vtable;      /* +0x00: 0x184030A0 */
    EvnHandleList  *handles;     /* +0x04: the registered handles, null until the first RegisterHandle */
    unsigned        osParam8;    /* +0x08: SetOSParam */
    void           *window;      /* +0x0C: SetOSParam1 / MSG.hwnd of DispatchSystemMessages */
    void           *recordFile;  /* +0x10: HANDLE OnEvent writes the events to */
    uint8_t         enabled;     /* +0x14: recording on; cleared by the constructor */
    uint8_t         field15;     /* +0x15: cleared by the constructor, not used by the exports */
    unsigned       *tickCounter; /* +0x18: SetTickPointer; *tickCounter is the value of the event's extra word */
    uint8_t         locked;      /* +0x1C: LockEventEngine / IsEventEngineLocked */
    unsigned        field20;     /* +0x20: cleared by the constructor, not used by the exports */
    void           *guiEventProc; /* +0x24: SetGuiEventProc: bool (__stdcall *)(SEventStruct *), called with &event.type */

    /* 0x184011E4 (thiscall, plain ret): constructor, makes this the current engine */
    RebuiltEventEngine();
    /* the body of the constructor (the hook calls it on the object in place) */
    void InitFields();
    /* 0x1840120C (thiscall, plain ret): destructor, clears the current engine, erases and frees the handle list */
    void Destruct();
    /* 0x1840184C (thiscall, ret 4): copy constructor, vtable 0x184030A0 */
    void CopyFrom(const RebuiltEventEngine *src);
    /* 0x18401897 (thiscall, ret 4): operator= (no vtable change); returns this */
    RebuiltEventEngine *Assign(const RebuiltEventEngine *src);

    /* 0x1840125D (stdcall, ret 4): returns the address of the window procedure, 0x1840100A (WindowProcedure) */
    void *GetEventFunction() const;
    /* 0x184014E8 (stdcall, ret 8): adds handle to the handle list (created on the first call); false for a null handle */
    bool  RegisterHandle(void *handle);
    /* 0x1840100A (stdcall, ret 0x10): the window procedure. Translates the message to an event type and sends it to the current
     * engine (SendRawWindowEvent); DefWindowProcA when the event is not handled or the message is not translated. Static: no this. */
    static int32_t WindowProcedure(void *hwnd, unsigned msg, unsigned wParam, unsigned lParam);
    /* 0x18401265 (stdcall, ret 8): OnEvent(ev) */
    bool  SendAMessage(CEvn_Event &ev);
    /* 0x18401275 (stdcall, ret 0x1C): fills the static CEvn_Logic (guard 0x184041DD) and calls OnEvent */
    bool  SendRawLogicEvent(unsigned type, unsigned wParam, unsigned lParam, uint8_t player, unsigned logic18, uint16_t logic1c);
    /* 0x18401300 (stdcall, ret 0x14): fills the static CEvn_Window (guard 0x184041B8) and calls OnEvent */
    bool  SendRawWindowEvent(void *hwnd, unsigned type, unsigned wParam, unsigned lParam);
    /* 0x18401380 (stdcall, ret 0x10): fills the static CEvn_Event (guard 0x184041DC) and calls OnEvent */
    bool  SendRawEvent(unsigned type, unsigned wParam, unsigned lParam);
    /* 0x1840142C (stdcall, ret 8): records the event if enabled, then the GUI proc, then the registered handles */
    bool  OnEvent(CEvn_Event &ev);
    /* 0x18401559 (stdcall, ret 8): removes the handle from the list; true if it was there */
    bool  UnRegisterHandle(void *handle);
    /* 0x1840159E (stdcall, ret 4): pumps the message queue of this->window; false on WM_QUIT */
    bool  DispatchSystemMessages();
    /* 0x18401600 (stdcall, ret 8) */
    void  SetOSParam(unsigned value);
    /* 0x1840160E (stdcall, ret 8) */
    void  SetGuiEventProc(void *proc);
    /* 0x18401804 (stdcall, ret 8) */
    void  SetOSParam1(unsigned value);
    /* 0x18401812 (stdcall, ret 8) */
    void  LockEventEngine(bool lock);
    /* 0x18401820 (stdcall, ret 8) */
    void  SetTickPointer(unsigned *tick);
    /* 0x1840182E (stdcall, ret 4): *tickCounter, or 0 without a pointer */
    unsigned GetCurrentTickCounter() const;
    /* 0x18401842 (stdcall, ret 4) */
    bool  IsEventEngineLocked() const;

    /* 0x18401F94 (cdecl, one argument): registers fn as an atexit-style destructor; 0 on success, -1 otherwise */
    static int   RegisterAtExit(void (*fn)());
    /* 0x18401F68 (cdecl, one argument): the registration core behind RegisterAtExit */
    static void *RegisterExit(void (*fn)());

    /* g_pEventEngine (0x184041E0): the current engine, set by the constructor, cleared by the destructor */
    static RebuiltEventEngine *&Current() { return GAME_VAR(RebuiltEventEngine *, 0x184041E0); }
    /* the guard bytes of the three static events (bit 0 = constructed) */
    static uint8_t &LogicGuard()  { return GAME_VAR(uint8_t, 0x184041DD); }
    static uint8_t &WindowGuard() { return GAME_VAR(uint8_t, 0x184041B8); }
    static uint8_t &EventGuard()  { return GAME_VAR(uint8_t, 0x184041DC); }
};

static_assert(offsetof(RebuiltEventEngine, handles) == 0x04, "RebuiltEventEngine::handles");
static_assert(offsetof(RebuiltEventEngine, osParam8) == 0x08, "RebuiltEventEngine::osParam8");
static_assert(offsetof(RebuiltEventEngine, window) == 0x0C, "RebuiltEventEngine::window");
static_assert(offsetof(RebuiltEventEngine, recordFile) == 0x10, "RebuiltEventEngine::recordFile");
static_assert(offsetof(RebuiltEventEngine, enabled) == 0x14, "RebuiltEventEngine::enabled");
static_assert(offsetof(RebuiltEventEngine, tickCounter) == 0x18, "RebuiltEventEngine::tickCounter");
static_assert(offsetof(RebuiltEventEngine, locked) == 0x1C, "RebuiltEventEngine::locked");
static_assert(offsetof(RebuiltEventEngine, guiEventProc) == 0x24, "RebuiltEventEngine::guiEventProc");

} // namespace eventengine
} // namespace engine

#endif
