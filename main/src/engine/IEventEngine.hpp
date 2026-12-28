/* engine/IEventEngine.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_IEVENTENGINE_HPP
#define S4R_IEVENTENGINE_HPP

#include "msvc6.h"
#include "engine/EvnEventType.hpp"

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
    bool    SendAMessage(CEvn_Event &ev) { return ((bool (CC_STDCALL *)(IEventEngine *, CEvn_Event *))IAT_PTR(EXE_ADDRESS(0x005C10A4)))(this, &ev); }
    bool    DispatchSystemMessages() { return ((bool (CC_STDCALL *)(IEventEngine *))IAT_PTR(EXE_ADDRESS(0x005C10C8)))(this); }
    WNDPROC GetEventFunction() { return ((WNDPROC (CC_STDCALL *)(IEventEngine *))IAT_PTR(EXE_ADDRESS(0x005C10B4)))(this); }
    void    SetGuiEventProc(void *proc) { ((void (CC_STDCALL *)(IEventEngine *, void *))IAT_PTR(EXE_ADDRESS(0x005C10BC)))(this, proc); }
    bool    RegisterHandle(void *handle) { return ((bool (CC_STDCALL *)(IEventEngine *, void *))IAT_PTR(EXE_ADDRESS(0x005C10C0)))(this, handle); }
    bool    UnRegisterHandle(void *handle) { return ((bool (CC_STDCALL *)(IEventEngine *, void *))IAT_PTR(EXE_ADDRESS(0x005C10C4)))(this, handle); }
    /* SendAMessage for an event struct that is not a CEvn_Event (the game's RemoveEvent41FBA0 and the like); the answer is dropped */
    void    SendRawEvent(void *ev) { ((bool (CC_STDCALL *)(IEventEngine *, void *))IAT_PTR(EXE_ADDRESS(0x005C10A4)))(this, ev); }
    /* SendAMessage returning the whole eax, as the caller of CWorkshopBuildingRole returns it */
    uint32_t SendAMessageEax(CEvn_Event &ev) { return ((uint32_t (CC_STDCALL *)(IEventEngine *, CEvn_Event *))IAT_PTR(EXE_ADDRESS(0x005C10A4)))(this, &ev); }
    /* data members used by the game */
    HWND   &Window() { return *(HWND *)((char *)this + 0x0C); }
    void  **&CurrentHandle() { return *(void ***)((char *)this + 0x18); }
    char   &InputBlocked() { return *((char *)this + 0x1C); } /* also the quit flag at shutdown */
    /* g_pEventEngine (0xA32A10): the pointer variable of the event engine object (reference: the game assigns it) */
    static IEventEngine *&Current() { return GAME_VAR(IEventEngine *, EXE_ADDRESS(0x00A32A10)); }

    /* 0x583230 (vtable slot 0 of 0x604958; thiscall, one stack argument; ret 4): calls the base destructor of EventEngine.dll
     * (IAT 0x5C108C, ecx = this), then frees the object when bit 0 of flags is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);
};
}

void *CC_THISCALL S4R_IEventEngine_DeletingDestructor(engine::IEventEngine *self, uint8_t flags); /* 0x583230 */
/* the inline constructor as the game expands it: the target handle is the event engine's current one */
inline engine::CEvn_Event::CEvn_Event(unsigned type_, unsigned wParam_, unsigned lParam_)
    : vtable(IAT_PTR(EXE_ADDRESS(0x005C10A8))), type(type_), wParam(wParam_), lParam(lParam_), extra(0), handled(0)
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
        vtable = IAT_PTR(EXE_ADDRESS(0x005C10AC));
    }
    static void FromImport(CEvn_Logic *ev, unsigned type_, unsigned wParam_, uint8_t player_);
    /* 0x4E73E0 (thiscall, no argument; ret 0): the element constructor of the CRingBuffer<CEvn_Logic> entries. It calls the
     * imported default constructor (IAT 0x5C1094), then stores the game's own CEvn_Logic vtable 0x5DC46C (slot 2 is
     * VectorDeletingDestructor), as the original does. */
    static void ConstructDefault(CEvn_Logic *self);
    /* 0x57C0B0 (cdecl, two stack arguments: dst, src; plain ret; returns dst): copies the event src into dst (+4 to +0x17, +0x18,
     * +0x1C, the player byte +0x1E and the byte +0x1F; the unnamed byte +0x1D is not copied), then dst gets the vtable 0x603F70.
     * A null dst returns at once; a null src faults, as the original does. */
    static void *CopyTo(void *dst, const void *src);
    /* 0x402FE0 (vtable slot 2 of 0x5DC46C; thiscall, one stack argument; ret 4): the scalar deleting destructor when flags bit 2
     * is clear (element destructor through IAT 0x5C109C, then free when bit 0 is set; returns this). With bit 2 (array) the element
     * count is the cookie at this-4; the CRT iterator 0x5B0286 destroys the elements, the block at this-4 is freed when bit 0 is
     * set, and the result is this-4. */
    void *VectorDeletingDestructor(uint8_t flags);
};
}

void *CC_THISCALL S4R_CEvn_Logic_VectorDeletingDestructor(engine::CEvn_Logic *self, uint8_t flags); /* 0x402FE0 */
void *CC_CDECL S4R_CEvn_Logic_CopyTo(void *dst, const void *src); /* 0x57C0B0 (cdecl, ret 0; returns dst) */
void CC_THISCALL S4R_CEvn_Logic_ConstructDefault(engine::CEvn_Logic *self); /* 0x4E73E0 (thiscall, no argument; ret 0) */
/* ??0CEvn_Event@@QAE@IIIE@Z (EventEngine.dll): CEvn_Event(type, wParam, lParam, flag) */
#define CEvn_Event_ctor ((engine::CEvn_Event * (CC_THISCALL *)(engine::CEvn_Event *, unsigned, unsigned, unsigned, uint8_t))IAT_PTR(EXE_ADDRESS(0x005C10B0)))
inline void engine::CEvn_Logic::FromImport(CEvn_Logic *ev, unsigned type_, unsigned wParam_, uint8_t player_)
{
    CEvn_Event_ctor(ev, type_, wParam_, 0, 0);
    ev->vtable  = IAT_PTR(EXE_ADDRESS(0x005C10AC));
    ev->player  = player_;
    ev->logic18 = 0;
    ev->logic1c = 0;
}
inline void engine::CEvn_Logic::ConstructDefault(CEvn_Logic *self)
{
    ((void (CC_THISCALL *)(void *))IAT_PTR(EXE_ADDRESS(0x005C1094)))(self);
    self->vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(EXE_ADDRESS(0x005DC46Cu)));
}
inline void *engine::CEvn_Logic::CopyTo(void *dst, const void *src)
{
    if (dst == nullptr)
        return dst;
    uint8_t       *d = static_cast<uint8_t *>(dst);
    const uint8_t *s = static_cast<const uint8_t *>(src);
    __builtin_memcpy(d + 0x04, s + 0x04, 0x14); /* type, wParam, lParam, extra, handled and the three bytes after it */
    __builtin_memcpy(d + 0x18, s + 0x18, 4);    /* logic18 */
    __builtin_memcpy(d + 0x1C, s + 0x1C, 2);    /* logic1c */
    d[0x1E] = s[0x1E];                          /* player */
    d[0x1F] = s[0x1F];
    *reinterpret_cast<const void **>(d) = reinterpret_cast<const void *>(static_cast<uintptr_t>(EXE_ADDRESS(0x00603F70u)));
    return dst;
}
#define GetEvnInterfaceVersion        ((int (CC_STDCALL *)(void))IAT_PTR(EXE_ADDRESS(0x005C1098)))
#define IEventEngine_ctor             ((void *(CC_THISCALL *)(void *))IAT_PTR(EXE_ADDRESS(0x005C10B8)))
#define CEvn_Event_vftable            IAT_PTR(EXE_ADDRESS(0x005C10A8))
#define CEvn_Logic_vftable            IAT_PTR(EXE_ADDRESS(0x005C10AC))
/* ??0CEvn_Event@@QAE@ABV0@@Z (EventEngine.dll): the copy constructor, thiscall, one stack argument (the source) */
#define CEvn_Event_copy_ctor          ((void(CC_THISCALL *)(void *, const void *))IAT_PTR(EXE_ADDRESS(0x005C1090)))
#define EVENTENGINE_INTERFACE_VERSION 5

/* S4_Main's vtable of IEventEngine (RTTI name ".?AVIEventEngine@@") */
#define VTBL_IEventEngine     ((void *)EXE_ADDRESS(0x00604958))

#endif
