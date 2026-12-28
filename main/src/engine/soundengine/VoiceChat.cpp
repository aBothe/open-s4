/*
 * VoiceChat.cpp - the voice chat functions of SoundEngine.dll that are ported (namespace engine::soundengine).
 */
#include <stddef.h>
#include <stdint.h>
#include "s4.h"
#include "UnwindGuard.hpp"
#include "VoiceChat.hpp"
#include "VoiceEvent.hpp"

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
    const bool queueFlag = queue[0x62] != 0; /* 0x19003A43: mov al, [ecx+0x62] (ecx = queue at +0x18) */
    if (!queueFlag && pendingOffset == 0)
        return;

    /* 0x190038BE (thiscall, queue as this; arguments buffer+offset, size-offset): returns the number of bytes written */
    const int32_t written = static_cast<int32_t>(reinterpret_cast<uint32_t(CC_THISCALL *)(void *, uint8_t *, int32_t)>(0x190038BE)(
        queue, buffer + pendingOffset, packetSize - pendingOffset));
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

} // namespace engine::soundengine
