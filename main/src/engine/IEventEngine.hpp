/*
 * engine/IEventEngine.hpp - the event engine (EventEngine.dll, rebuilt; the DLL is not loaded): events go to the GUI engine's
 * procedure and then to the registered handles; the window procedure turns window messages into events. One thread only, no
 * locking, as the original.
 */
#ifndef S4R_IEVENTENGINE_HPP
#define S4R_IEVENTENGINE_HPP

#include "engine/IEngineEventHandler.hpp"
#include "msvc6.h"
#include "engine/EvnEventType.hpp"
#include "engine/CEvn_Event.hpp"
#include "engine/CEvn_Logic.hpp"

namespace engine {

class EventHandleList;

class IEventEngine final {
public:
    IEventEngine(); /* 0x184011E4: makes this the current engine */
    /* slot 0 (0x1840120C): clears the current engine and frees the handle list */
    virtual ~IEventEngine();
    static void operator delete(void *block);

    /* 0x1840142C: records the event if recording is on, then the GUI procedure gets &event.type, then every registered
     * handle gets the event; true as soon as one of them answers true */
    bool SendAMessage(CEvn_Event &event);
    /* 0x1840159E: pumps the message queue; false on WM_QUIT */
    bool DispatchSystemMessages();
    /* 0x1840125D: the window procedure for the game's window class */
    WNDPROC GetEventFunction() const;
    /* 0x1840160E: bool (__stdcall *)(&event.type) */
    void SetGuiEventProc(void *proc);
    /* 0x184014E8: adds the handle (the list is made on the first call); false for a null handle */
    bool RegisterHandle(IEngineEventHandler *handle);
    /* 0x18401559: removes the handle; true if it was there */
    bool UnRegisterHandle(IEngineEventHandler *handle);

    /* g_pEventEngine (0xA32A10 in the game, 0x184041E0 in EventEngine.dll: the same object) */
    static IEventEngine *&Current() { static IEventEngine *value{}; return value; }

    /* 0x583230 (vtable slot 0 of the game's class; thiscall, one stack argument; ret 4): the destructor, then frees the
     * object when bit 0 of flags is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);

    EventHandleList *handles;      /* +0x04: null until the first RegisterHandle */
    unsigned         osParameter;  /* +0x08: SetOSParam, not used */
    HWND             window;       /* +0x0C: the main window (MSG.hwnd of the message pump) */
    HANDLE           recordFile;   /* +0x10: where the events are recorded; nothing opens it */
    uint8_t          recording;    /* +0x14: nothing turns it on */
    uint8_t          unused15;     /* +0x15 */
    uint32_t        *tickCounter;  /* +0x18: *tickCounter is the extra word of a new event */
    uint8_t          locked;       /* +0x1C: window messages are dropped (also set while quitting) */
    uint32_t         unused20;     /* +0x20 */
    void            *guiEventProc; /* +0x24 */

private:
    /* 0x1840100A: the window procedure */
    static LRESULT CC_STDCALL WindowProcedure(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    /* 0x18401300: fills the one static window event and sends it */
    bool SendWindowEvent(void *hwnd, unsigned type, unsigned wParam, unsigned lParam);
};

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(IEventEngine, handles) == 0x04, "IEventEngine::handles");
static_assert(offsetof(IEventEngine, window) == 0x0C, "IEventEngine::window");
static_assert(offsetof(IEventEngine, recording) == 0x14, "IEventEngine::recording");
static_assert(offsetof(IEventEngine, tickCounter) == 0x18, "IEventEngine::tickCounter");
static_assert(offsetof(IEventEngine, locked) == 0x1C, "IEventEngine::locked");
static_assert(offsetof(IEventEngine, guiEventProc) == 0x24, "IEventEngine::guiEventProc");
#pragma clang diagnostic pop
static_assert(sizeof(IEventEngine) == 0x28, "IEventEngine size");

} // namespace engine

void *CC_THISCALL S4R_IEventEngine_DeletingDestructor(engine::IEventEngine *self, uint8_t flags); /* 0x583230 */

#endif
