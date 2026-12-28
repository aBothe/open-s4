/*
 * VoiceEventHandle.cpp - the voice chat's event handle (see VoiceEventHandle.hpp), ported from the listing. The S4R_ thunks at
 * the bottom are the hook entry points (SoundEngineHooks.cpp).
 */
#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "SoundEngineImports.hpp"
#include "VoiceChat.hpp"
#include "VoiceEvent.hpp"
#include "VoiceEventHandle.hpp"

namespace engine::soundengine {
namespace {

/* IEventEngine::RegisterHandle and UnRegisterHandle (stdcall members of EventEngine.dll: the engine is the first argument) */
using EventEngineHandleCall = bool(CC_STDCALL *)(void *engine, void *handle);

constexpr uintptr_t kRegisterHandleSlot = 0x1900501C;
constexpr uintptr_t kUnRegisterHandleSlot = 0x19005018;

} // namespace

/* 0x19003C1D (thiscall, one argument; ret 4): the listing pushes the handle (ecx), then the engine, and calls RegisterHandle. */
bool VoiceEventHandle::Register(VoiceChat *newOwner)
{
    owner = newOwner;
    return ImportAt<EventEngineHandleCall>(kRegisterHandleSlot)(EventEngine(), this);
}

/* 0x19003C34 (thiscall, no argument; ret 0): UnRegisterHandle(engine, this). */
bool VoiceEventHandle::Unregister()
{
    return ImportAt<EventEngineHandleCall>(kUnRegisterHandleSlot)(EventEngine(), this);
}

/* 0x19003C42 (stdcall, the event as the argument; ret 8): the owner gets the event (190043DC). The listing ends with the call's
 * eax, so the result is the owner's bool (its al; the upper bits of eax are not reproduced). */
bool VoiceEventHandle::Handle(VoiceEventHandle *self, void *event)
{
    return self->owner->OnEvent(static_cast<VoiceEvent *>(event));
}

} // namespace engine::soundengine

namespace engine::soundengine {

/* The hook entry points (the original calling conventions and ret sizes). */
CC_THISCALL bool S4R_VoiceEventHandle_Register(VoiceEventHandle *self, VoiceChat *owner) { return self->Register(owner); }
CC_THISCALL bool S4R_VoiceEventHandle_Unregister(VoiceEventHandle *self) { return self->Unregister(); }
CC_STDCALL bool S4R_VoiceEventHandle_Handle(VoiceEventHandle *self, void *event) { return VoiceEventHandle::Handle(self, event); }

} // namespace engine::soundengine
