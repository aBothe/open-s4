/*
 * VoiceChat.cpp - the voice chat functions of SoundEngine.dll that are ported (namespace engine::soundengine).
 */
#include <stddef.h>
#include <stdint.h>
#include "s4.h"
#include "UnwindGuard.hpp"
#include "SoundEngineImports.hpp"
#include "VoiceChat.hpp"
#include "VoiceEvent.hpp"
#include "VoiceEventHandle.hpp"
#include "VoiceRecorder.hpp"

namespace engine::soundengine {
namespace {

/* the import slot of SoundEngine.dll: the loader writes the target's address (or the data's address) into it */
#define SE_IAT(addr) (*reinterpret_cast<void *const *>(addr))

} // namespace

/* 0x19003EA9 (thiscall, no argument, plain ret). Listing (summary; the call sites are in the comments below):
 *   the queue flag byte [queue+0x62] (0x19003A43) decides whether to continue: when it is zero and pendingOffset is zero, return.
 *   written = QueueWrite(buffer + pendingOffset, packetSize - pendingOffset)   (0x190038BE, thiscall, ret 8)
 *   pendingOffset += written; if pendingOffset != packetSize, return.
 *   pendingOffset = 0.
 *   if routeToReceive != 0: ReceiveBlock(buffer, slotCount - 1) (0x19003FF1, thiscall, ret 8); return.
 *   otherwise: build a VoiceEvent (0x20 bytes on the stack) and call SendAMessage (IAT 0x19005010, stdcall member: this first).
 *
 * Frame: an SEH frame (FuncInfo 0x190055A0, handler 0x19004B6D) with one unwind action (0x19004B64): it calls the event's
 * destructor through IAT 0x19005014 on the event. The state is 0 from just before SendAMessage to the end, and the normal path
 * never destructs the event (no state change after the call). So the port dismisses the guard after SendAMessage: on a throw
 * out of SendAMessage the event's destructor runs, as in the original.
 *
 * Unported helpers, called by their addresses: 0x19003FF1, 0x190038BE. The queue byte at +0x62 (0x19003A43) is read inline.
 */
void VoiceChat::SendPending()
{
    const bool queueFlag = recorder.inputActive != 0; /* 0x19003A43: mov al, [ecx+0x62] (ecx = recorder at +0x18) */
    if (!queueFlag && pendingOffset == 0)
        return;

    /* 0x190038BE (WriteToCodec): the number of bytes written */
    const int32_t written = recorder.WriteToCodec(buffer + pendingOffset, packetSize - pendingOffset);
    pendingOffset += written;
    if (pendingOffset != packetSize)
        return;
    pendingOffset = 0;

    if (routeToReceive != 0) {
        /* 0x19003FF1 (thiscall, two stack arguments: buffer, then the slot index = slotCount - 1; ret 8) */
        reinterpret_cast<bool(CC_THISCALL *)(VoiceChat *, uint8_t *, int32_t)>(0x19003FF1)(this, buffer, slotCount - 1);
        return;
    }

    /* the listing first loads [0x19005008] (a dead store, overwritten below) and then reads the rest of the fields: */
    void *const eventEngine = *reinterpret_cast<void *const *>(0x19007288);
    uint32_t sender = 0;
    if (eventEngine) {
        const uintptr_t inner = *reinterpret_cast<const uintptr_t *>(static_cast<const uint8_t *>(eventEngine) + 0x18);
        if (inner)
            sender = *reinterpret_cast<const uint32_t *>(inner);
    }

    VoiceEvent event{};
    event.vtable = SE_IAT(0x1900500C);
    event.type = 0x25;
    event.zero08 = 0;
    event.zero0C = 0;
    event.sender = sender;
    event.handled = 0;
    event.buffer = buffer;
    event.size = static_cast<uint16_t>(packetSize);
    event.player = 0;

    /* unwind action 0x19004B64: lea ecx, [ebp-0x2C]; jmp [0x19005014] (the event's destructor, thiscall, no argument) */
    msvc6::UnwindGuard onThrow([&] { reinterpret_cast<void(CC_THISCALL *)(VoiceEvent *)>(SE_IAT(0x19005014))(&event); });

    /* SendAMessage: a stdcall member, so this is the first stack argument; the event is the second */
    reinterpret_cast<bool(CC_STDCALL *)(void *, VoiceEvent *)>(SE_IAT(0x19005010))(eventEngine, &event);
    onThrow.Dismiss();
}

/* 0x19003EA9 as a hook target: the thiscall entry (see SoundEngineHooks.cpp). */
CC_THISCALL void S4R_VoiceChat_SendPending(VoiceChat *self) { self->SendPending(); }

namespace {

/* the originals that stay in the DLL, called at their addresses (all thiscall) */
constexpr uintptr_t kRecorderInputStateAddress = 0x19003990; /* recorder, one argument (state); ret 4 */
constexpr uintptr_t kMixerSetAddress = 0x19004228;           /* VoiceChat, one argument (value); ret 4 */
constexpr uintptr_t kMixerReadAddress = 0x1900408E;          /* VoiceChat, one argument (int32 out); ret 4; returns bool */
constexpr uintptr_t kClientReceiveAddress = 0x1900323D;      /* CVCClient, one argument (buffer); ret 4 */
constexpr uintptr_t kClientSetVolumeAddress = 0x190034D1;    /* CVCClient, one argument (volume); ret 4 */
constexpr uintptr_t kClientPumpAddress = 0x19003300;         /* CVCClient, no argument; ret 0 */
using RecorderInputStateFunction = void(CC_THISCALL *)(VoiceRecorder *, int32_t);
using MixerSetFunction = void(CC_THISCALL *)(VoiceChat *, int32_t);
using MixerReadFunction = bool(CC_THISCALL *)(VoiceChat *, int32_t *);
using ClientReceiveFunction = void(CC_THISCALL *)(void *, uint8_t *);
using ClientSetVolumeFunction = void(CC_THISCALL *)(void *, int32_t);
using ClientPumpFunction = void(CC_THISCALL *)(void *);

} // namespace

/* 0x19003C55 (thiscall, three arguments; ret 0xC; returns this): the constructor. Stores the slot count (argument + 1), the
 * event engine, registers the event handle with this object, and makes the slot array of zeroed pointers. */
VoiceChat *VoiceChat::Construct(int32_t slotCountMinusOne, int32_t newFirstIndex, void *eventEngine)
{
    recorder.Construct();
    initArg1 = 0;
    name = nullptr;
    slotCount = slotCountMinusOne + 1;
    started = 1;
    routeToReceive = 0;
    VoiceEventHandle::EventEngine() = eventEngine;
    VoiceEventHandle::Instance().Register(this);
    firstIndex = newFirstIndex;
    slots = reinterpret_cast<void **>(AllocateBlock(static_cast<size_t>(slotCount) << 2));
    for (int32_t index = 0; index < slotCount; ++index)
        slots[index] = nullptr;
    pendingOffset = 0;
    buffer = nullptr;
    maxSlots = 100;
    commandStatus = 0;
    spare = 0;
    return this;
}

/* 0x19003CFE (thiscall, no argument, ret 0): the destructor body. Stops the capture if it runs, unregisters the event handle,
 * sets the mixer when commandStatus is not negative, deletes every slot (scalar deleting destructor with flag 1), then frees the
 * name, the buffer and runs the recorder's destructor body. */
void VoiceChat::Destruct()
{
    if (recorder.inputActive != 0)
        SetCaptureState(false);
    VoiceEventHandle::Instance().Unregister();
    if (commandStatus >= 0)
        reinterpret_cast<MixerSetFunction>(kMixerSetAddress)(this, commandStatus);
    if (slots != nullptr)
    {
        for (int32_t index = 0; index < slotCount; ++index)
        {
            if (slots[index] != nullptr)
            {
                /* the scalar deleting destructor of the slot's class is virtual slot 0, called with flag 1 */
                void *slotObject = slots[index];
                void **slotVTable = *reinterpret_cast<void ***>(slotObject);
                reinterpret_cast<void(CC_THISCALL *)(void *, uint8_t)>(slotVTable[0])(slotObject, 1);
                slots[index] = nullptr;
            }
        }
        FreeBlock(slots);
        slots = nullptr;
    }
    if (name != nullptr)
    {
        FreeBlock(name);
        name = nullptr;
    }
    if (buffer != nullptr)
    {
        FreeBlock(buffer);
        buffer = nullptr;
    }
    recorder.Destruct();
}

/* 0x190043DC (thiscall, one argument, ret 4; returns bool): event type 0x6A sets the capture (SetCaptureState, the argument is
 * whether the event's field at +8 is nonzero); type 0xFA4 hands the packet to ReceiveBlock. Other types are not handled. */
bool VoiceChat::OnEvent(VoiceEvent *event)
{
    if (event->type == 0x6A)
    {
        SetCaptureState(event->zero08 != 0);
        return true;
    }
    if (event->type == 0xFA4)
    {
        ReceiveBlock(event->buffer, event->player);
        return true;
    }
    return false;
}

/* 0x19003FF1 (thiscall, two arguments: buffer, player; ret 8; returns bool): the slot of the player (player - firstIndex) gets the
 * buffer when the object is started and the index is in range. */
bool VoiceChat::ReceiveBlock(uint8_t *receivedBuffer, int32_t player)
{
    if (started == 0)
        return false;
    const int32_t index = player - firstIndex;
    if (index < 0 || index >= slotCount)
        return false;
    reinterpret_cast<ClientReceiveFunction>(kClientReceiveAddress)(slots[index], receivedBuffer);
    return true;
}

/* 0x19004028 (thiscall, one argument, ret 4): the started flag is set only when the recorder does not keep its input open
 * (its byte at +0x61); the recorder's input state is then set through 0x19003990. */
void VoiceChat::SetCaptureState(bool wanted)
{
    if (recorder.keepInputOpen == 0)
        started = wanted ? 1 : 0;
    reinterpret_cast<RecorderInputStateFunction>(kRecorderInputStateAddress)(&recorder, wanted ? 1 : 0);
}

/* 0x190043C0 (thiscall, one argument, ret 4): the route flag at +0x88. */
void VoiceChat::SetRouteToReceive(bool route)
{
    routeToReceive = route ? 1 : 0;
}

/* 0x19004415 (thiscall, one argument, ret 4): the volume of each slot is maxSlots * percent / 100, clamped to 0..127. */
void VoiceChat::SetVolumePercent(int32_t percent)
{
    int32_t volume = (maxSlots * percent) / 100;
    if (volume > 0x7F)
        volume = 0x7F;
    else if (volume < 0)
        volume = 0;
    for (int32_t index = 0; index < slotCount; ++index)
    {
        if (slots[index] != nullptr)
            reinterpret_cast<ClientSetVolumeFunction>(kClientSetVolumeAddress)(slots[index], volume);
    }
}

/* 0x19004460 (thiscall, one argument, ret 4): the mixer setting of the recorder at spare * percent / 100 (0x19004228). */
void VoiceChat::SetMixerPercent(int32_t percent)
{
    reinterpret_cast<MixerSetFunction>(kMixerSetAddress)(this, (spare * percent) / 100);
}

/* 0x1900447C (thiscall, no argument, ret 0; returns int32): the mixer reading (0x1900408E) as a percent of spare; 0 when the
 * reading fails. */
int32_t VoiceChat::GetMixerPercent()
{
    int32_t reading = 0;
    if (reinterpret_cast<MixerReadFunction>(kMixerReadAddress)(this, &reading))
        return (reading * 100) / spare;
    return 0;
}

/* 0x1900404E (thiscall, no argument, ret 0): sends the pending packet, then pumps each slot (0x19003300). */
void VoiceChat::Pump()
{
    SendPending();
    for (int32_t index = 0; index < slotCount; ++index)
    {
        if (slots[index] != nullptr)
            reinterpret_cast<ClientPumpFunction>(kClientPumpAddress)(slots[index]);
    }
}

/* 0x19004086 (thiscall, no argument, ret 0): the recorder's level wait (0x19003BDF). */
void VoiceChat::WaitForRecorderLevel()
{
    recorder.WaitForLevelSamples();
}

/* The hook entry points (the original calling conventions and ret sizes). */
CC_THISCALL VoiceChat *S4R_VoiceChat_Construct(VoiceChat *self, int32_t slotCountMinusOne, int32_t firstIndex, void *eventEngine)
{
    return self->Construct(slotCountMinusOne, firstIndex, eventEngine);
}
CC_THISCALL void S4R_VoiceChat_Destruct(VoiceChat *self) { self->Destruct(); }
CC_THISCALL bool S4R_VoiceChat_OnEvent(VoiceChat *self, VoiceEvent *event) { return self->OnEvent(event); }
CC_THISCALL bool S4R_VoiceChat_ReceiveBlock(VoiceChat *self, uint8_t *buffer, int32_t player)
{
    return self->ReceiveBlock(buffer, player);
}
CC_THISCALL void S4R_VoiceChat_SetCaptureState(VoiceChat *self, bool wanted) { self->SetCaptureState(wanted); }
CC_THISCALL void S4R_VoiceChat_SetRouteToReceive(VoiceChat *self, bool route) { self->SetRouteToReceive(route); }
CC_THISCALL void S4R_VoiceChat_SetVolumePercent(VoiceChat *self, int32_t percent) { self->SetVolumePercent(percent); }
CC_THISCALL void S4R_VoiceChat_SetMixerPercent(VoiceChat *self, int32_t percent) { self->SetMixerPercent(percent); }
CC_THISCALL int32_t S4R_VoiceChat_GetMixerPercent(VoiceChat *self) { return self->GetMixerPercent(); }
CC_THISCALL void S4R_VoiceChat_Pump(VoiceChat *self) { self->Pump(); }
CC_THISCALL void S4R_VoiceChat_WaitForRecorderLevel(VoiceChat *self) { self->WaitForRecorderLevel(); }

} // namespace engine::soundengine
