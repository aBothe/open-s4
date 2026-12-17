/* engine/IEventEngine.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_IEVENTENGINE_HPP
#define S4R_IEVENTENGINE_HPP

#include "msvc6.h"

/* CEvn_Event of EventEngine.dll; its constructor is inline, so VC6 expanded it at every use */
namespace engine {
struct CEvn_Event {
    const void *vtable;  /* CEvn_Event::`vftable' (EventEngine.dll) */
    unsigned    type;    /* message / menu command */
    unsigned    wParam;
    unsigned    lParam;
    unsigned    extra;   /* first word of the event engine's current target handle */
    uint8_t     handled;

    CEvn_Event(unsigned type, unsigned wParam, unsigned lParam);
};
}
namespace engine {
class IEventEngine;
}


namespace engine {
class IEventEngine {
public:
    bool    SendAMessage(CEvn_Event &ev) { return ((bool (CC_STDCALL *)(IEventEngine *, CEvn_Event *))IAT_PTR(0x005C10A4))(this, &ev); }
    bool    DispatchSystemMessages() { return ((bool (CC_STDCALL *)(IEventEngine *))IAT_PTR(0x005C10C8))(this); }
    WNDPROC GetEventFunction() { return ((WNDPROC (CC_STDCALL *)(IEventEngine *))IAT_PTR(0x005C10B4))(this); }
    void    SetGuiEventProc(void *proc) { ((void (CC_STDCALL *)(IEventEngine *, void *))IAT_PTR(0x005C10BC))(this, proc); }
    bool    RegisterHandle(void *handle) { return ((bool (CC_STDCALL *)(IEventEngine *, void *))IAT_PTR(0x005C10C0))(this, handle); }
    /* data members used by the game */
    HWND   &Window() { return *(HWND *)((char *)this + 0x0C); }
    void  **&CurrentHandle() { return *(void ***)((char *)this + 0x18); }
    char   &InputBlocked() { return *((char *)this + 0x1C); } /* also the quit flag at shutdown */
    /* g_pEventEngine (0xA32A10): the pointer variable of the event engine object (reference: the game assigns it) */
    static IEventEngine *&Current() { return GAME_VAR(IEventEngine *, 0x00A32A10); }

    /* 0x583230 (vtable slot 0 of 0x604958; thiscall, one stack argument; ret 4): calls the base destructor of EventEngine.dll
     * (IAT 0x5C108C, ecx = this), then frees the object when bit 0 of flags is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);
};
}

void *CC_THISCALL S4R_IEventEngine_DeletingDestructor(engine::IEventEngine *self, uint8_t flags); /* 0x583230 */
/* the inline constructor as the game expands it: the target handle is the event engine's current one */
inline engine::CEvn_Event::CEvn_Event(unsigned type_, unsigned wParam_, unsigned lParam_)
    : vtable(IAT_PTR(0x005C10A8)), type(type_), wParam(wParam_), lParam(lParam_), extra(0), handled(0)
{
    engine::IEventEngine *events = engine::IEventEngine::Current();
    void        **target = events ? events->CurrentHandle() : NULL;
    extra = target ? (unsigned)(uintptr_t)*target : 0;
}
/* CEvn_Logic (vtable import 0x5C10AC): a CEvn_Event with three more fields, used for game commands.
 * The game builds it either inline (FromInline) or with the imported constructor of CEvn_Event
 * (FromImport), then switches the vtable; the destructor is inline and trivial. */
namespace engine {
struct CEvn_Logic : CEvn_Event {
    unsigned logic18; /* +0x18 */
    uint16_t logic1c; /* +0x1c */
    uint8_t  player;  /* +0x1e: sender, the local player number for commands sent to the session */

    explicit CEvn_Logic(unsigned type_, unsigned wParam_ = 0, uint8_t player_ = 0)
        : CEvn_Event(type_, wParam_, 0), logic18(0), logic1c(0), player(player_)
    {
        vtable = IAT_PTR(0x005C10AC);
    }
    static void FromImport(CEvn_Logic *ev, unsigned type_, unsigned wParam_, uint8_t player_);
    /* 0x402FE0 (vtable slot 2 of 0x5DC46C; thiscall, one stack argument; ret 4): the scalar deleting destructor when flags bit 2
     * is clear (element destructor through IAT 0x5C109C, then free when bit 0 is set; returns this). With bit 2 (array) the element
     * count is the cookie at this-4; the CRT iterator 0x5B0286 destroys the elements, the block at this-4 is freed when bit 0 is
     * set, and the result is this-4. */
    void *VectorDeletingDestructor(uint8_t flags);
};
}

void *CC_THISCALL S4R_CEvn_Logic_VectorDeletingDestructor(engine::CEvn_Logic *self, uint8_t flags); /* 0x402FE0 */
/* ??0CEvn_Event@@QAE@IIIE@Z (EventEngine.dll): CEvn_Event(type, wParam, lParam, flag) */
#define CEvn_Event_ctor ((engine::CEvn_Event * (CC_THISCALL *)(engine::CEvn_Event *, unsigned, unsigned, unsigned, uint8_t))IAT_PTR(0x005C10B0))
inline void engine::CEvn_Logic::FromImport(CEvn_Logic *ev, unsigned type_, unsigned wParam_, uint8_t player_)
{
    CEvn_Event_ctor(ev, type_, wParam_, 0, 0);
    ev->vtable  = IAT_PTR(0x005C10AC);
    ev->player  = player_;
    ev->logic18 = 0;
    ev->logic1c = 0;
}
#define GetEvnInterfaceVersion        ((int (CC_STDCALL *)(void))IAT_PTR(0x005C1098))
#define IEventEngine_ctor             ((void *(CC_THISCALL *)(void *))IAT_PTR(0x005C10B8))
#define CEvn_Event_vftable            IAT_PTR(0x005C10A8)
#define EVENTENGINE_INTERFACE_VERSION 5

/* S4_Main's vtable of IEventEngine (RTTI name ".?AVIEventEngine@@") */
#define VTBL_IEventEngine     ((void *)0x00604958)

#endif
