/*
 * VoiceChat.hpp - the voice chat object of SoundEngine.dll (namespace engine::soundengine), 0xA8 bytes.
 *
 * The DLL keeps it in the global at 0x19007268 (VoiceChat::Current()). VCStart (0x190013A0, not ported) allocates it with
 * operator new(0xA8) and constructs it with 0x19003C55 (not ported); 0x19003DC3 (not ported) fills in the name and the buffers.
 * The layout comes from the listings of 0x19003C55, 0x19003DC3, 0x19003EA9, 0x19003FF1 and 0x190038BE. The names are guesses
 * from their uses; the offsets are checked by the static_asserts below.
 */
#ifndef S4R_SOUNDENGINE_VOICECHAT_HPP
#define S4R_SOUNDENGINE_VOICECHAT_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine::soundengine {

class VoiceChat {
public:
    /* 0x19007268: the voice chat object, or null when voice chat is not started. */
    static VoiceChat *&Current() { return *reinterpret_cast<VoiceChat **>(0x19007268); }

    /* 0x19003EA9 (thiscall, no argument): see VoiceChat.cpp. */
    void SendPending();

    /* the fields, by offset */
    uint32_t initArg0;        /* +0x00: first argument of 0x19003DC3 (the driver value of VCStart) */
    uint32_t initArg1;        /* +0x04: second argument of 0x19003DC3 (the value read from the engine by VCStart) */
    int32_t slotCount;        /* +0x08: the constructor's argument + 1 (entries of slots, and the count used for the receive index) */
    void **slots;             /* +0x0C: slotCount pointers, each to an object with a vtable (0x19003EA9 / 0x19003FF1 use them) */
    char *name;               /* +0x10: copy of the string 0x1900704C (0x19003DC3) */
    uint8_t started;          /* +0x14: 1 once the constructor has run */
    uint8_t gap15[3];         /* +0x15..+0x17: not known */
    uint8_t queue[0x6C];      /* +0x18..+0x83: sub-object (constructor 0x190034E1). Read by 0x190038BE: count +0x20, capacity
                               * +0x24, context +0x68 and a function pointer +0x74 (called stdcall with context, buffer, size);
                               * 0x19003A43 reads the byte at +0x7A. Not ported. */
    int32_t packetSize;       /* +0x84: size of one packet, set by 0x19003DC3 */
    uint8_t routeToReceive;   /* +0x88: nonzero: a complete packet goes to ReceiveBlock, zero: to the event engine */
    uint8_t *buffer;          /* +0x8C: the packet buffer, packetSize bytes (allocated by 0x19003DC3) */
    int32_t pendingOffset;    /* +0x90: bytes of the packet already written (0 when the packet is empty) */
    uint8_t gap94[4];         /* +0x94..+0x97: not known */
    int32_t firstIndex;       /* +0x98: index base of the receive slots (constructor's second argument) */
    int32_t maxSlots;         /* +0x9C: 100 (set by the constructor) */
    int32_t commandStatus;    /* +0xA0: set to -1 by 0x19003DC3 when 0x1900408E returns false */
    int32_t spare;            /* +0xA4: 0 (set by the constructor) */
};

static_assert(sizeof(VoiceChat) == 0xA8, "VoiceChat is 0xA8 bytes");
static_assert(offsetof(VoiceChat, initArg0) == 0x00, "initArg0");
static_assert(offsetof(VoiceChat, initArg1) == 0x04, "initArg1");
static_assert(offsetof(VoiceChat, slotCount) == 0x08, "slotCount");
static_assert(offsetof(VoiceChat, slots) == 0x0C, "slots");
static_assert(offsetof(VoiceChat, name) == 0x10, "name");
static_assert(offsetof(VoiceChat, started) == 0x14, "started");
static_assert(offsetof(VoiceChat, queue) == 0x18, "queue");
static_assert(offsetof(VoiceChat, packetSize) == 0x84, "packetSize");
static_assert(offsetof(VoiceChat, routeToReceive) == 0x88, "routeToReceive");
static_assert(offsetof(VoiceChat, buffer) == 0x8C, "buffer");
static_assert(offsetof(VoiceChat, pendingOffset) == 0x90, "pendingOffset");
static_assert(offsetof(VoiceChat, firstIndex) == 0x98, "firstIndex");
static_assert(offsetof(VoiceChat, maxSlots) == 0x9C, "maxSlots");
static_assert(offsetof(VoiceChat, commandStatus) == 0xA0, "commandStatus");
static_assert(offsetof(VoiceChat, spare) == 0xA4, "spare");

} // namespace engine::soundengine

#endif
