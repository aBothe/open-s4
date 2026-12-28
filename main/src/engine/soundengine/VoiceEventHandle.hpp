/*
 * VoiceEventHandle.hpp - the event handle of the voice chat (RTTI CVC_EventHandle, vtable 0x190051E4). One global object at
 * 0x19007280 (Instance()); it is registered with the event engine (IEventEngine::RegisterHandle, the engine pointer kept at
 * 0x19007288) and forwards the events it receives to the voice chat that owns it (the owner at +4, set by Register).
 * Names are guesses from the listing (0x19003C0D, 0x19003C1D, 0x19003C34, 0x19003C42); the layout is checked below.
 */
#ifndef S4R_SOUNDENGINE_VOICEEVENTHANDLE_HPP
#define S4R_SOUNDENGINE_VOICEEVENTHANDLE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::soundengine {

class VoiceChat;

class VoiceEventHandle {
public:
    /* 0x19007280: the handle object of the voice chat (a global, not allocated). */
    static VoiceEventHandle &Instance() { return *reinterpret_cast<VoiceEventHandle *>(0x19007280); }

    /* 0x19007288: the event engine that the handle is registered with (IEventEngine, passed as the first argument of the
     * engine's stdcall members). Set by the voice chat constructor. */
    static void *&EventEngine() { return *reinterpret_cast<void **>(0x19007288); }

    /* 0x19003C1D (thiscall, one argument: the owner; ret 4; returns the engine's result): stores the owner at +4 and registers
     * this object with the event engine (IAT 0x1900501C). */
    bool Register(VoiceChat *owner);

    /* 0x19003C34 (thiscall, no argument; ret 0; returns the engine's result): unregisters this object (IAT 0x19005018). */
    bool Unregister();

    /* 0x19003C42 (stdcall, the event as the argument; ret 8, this is the first stack argument): the vtable slot that receives an
     * event. Forwards it to the owner (VoiceChat::OnEvent, 0x190043DC) and returns its result. */
    static bool Handle(VoiceEventHandle *self, void *event);

    /* the fields, by offset */
    void *vtable;        /* +0x00: 0x190051E4, stored by the static initializer at 0x19003C0D */
    VoiceChat *owner;    /* +0x04: the voice chat that receives the events (Register) */
};

static_assert(offsetof(VoiceEventHandle, vtable) == 0x00, "vtable");
static_assert(offsetof(VoiceEventHandle, owner) == 0x04, "owner");

/* hook entry points (the thunks in VoiceEventHandle.cpp, original calling conventions and ret sizes) */
CC_THISCALL bool S4R_VoiceEventHandle_Register(VoiceEventHandle *self, VoiceChat *owner);
CC_THISCALL bool S4R_VoiceEventHandle_Unregister(VoiceEventHandle *self);
CC_STDCALL bool S4R_VoiceEventHandle_Handle(VoiceEventHandle *self, void *event);

} // namespace engine::soundengine

#endif
