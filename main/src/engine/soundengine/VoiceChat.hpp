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
#include "msvc6.h"
#include "VoiceRecorder.hpp"

namespace engine::soundengine {

struct VoiceEvent;

class VoiceChat {
public:
    /* 0x19007268: the voice chat object, or null when voice chat is not started. */
    static VoiceChat *&Current() { return *reinterpret_cast<VoiceChat **>(0x19007268); }

    /* 0x19003EA9 (thiscall, no argument): see VoiceChat.cpp. */
    void SendPending();

    /* 0x190043DC (thiscall, one argument, ret 4; returns bool): the event handler of the voice chat. Event type 0x6A sets the
     * recorder's capture (0x19004028), type 0xFA4 is a received packet (ReceiveBlock, 0x19003FF1). Other types are not handled. */
    bool OnEvent(VoiceEvent *event);

    /* 0x19003FF1 (thiscall, two arguments: buffer, player; ret 8; returns bool): hands a received packet to the slot of the player. */
    bool ReceiveBlock(uint8_t *buffer, int32_t player);

    /* 0x19004028 (thiscall, one argument, ret 4): sets the started flag (unless the recorder keeps its input open) and the recorder's
     * input state through 0x19003990. */
    void SetCaptureState(bool wanted);

    /* 0x190043C0 (thiscall, one argument, ret 4): the route flag at +0x88; a complete packet goes to ReceiveBlock when set. */
    void SetRouteToReceive(bool route);

    /* 0x19004415 (thiscall, one argument, ret 4): the volume of every slot: maxSlots * percent / 100, clamped to 0..127. */
    void SetVolumePercent(int32_t percent);

    /* 0x19004460 (thiscall, one argument, ret 4): the mixer setting of the recorder (0x19004228) at spare * percent / 100. */
    void SetMixerPercent(int32_t percent);

    /* 0x1900447C (thiscall, no argument, ret 0; returns int32): the mixer reading (0x1900408E) as a percent of spare; 0 when the
     * reading fails. */
    int32_t GetMixerPercent();

    /* 0x1900404E (thiscall, no argument, ret 0): sends the pending packet, then pumps every slot (0x19003300). */
    void Pump();

    /* 0x19004086 (thiscall, no argument, ret 0): the recorder's level wait, see VoiceRecorder::WaitForLevelSamples (0x19003BDF). */
    void WaitForRecorderLevel();

    /* 0x19003C55 (thiscall, three arguments: slot count - 1, first index, event engine; ret 0xC; returns this): the constructor.
     * Its SEH frame (unwind of the recorder and the event handle on a throw) is not ported. */
    VoiceChat *Construct(int32_t slotCountMinusOne, int32_t firstIndex, void *eventEngine);

    /* 0x19003CFE (thiscall, no argument, ret 0): the destructor body (the object itself is not freed here). Its SEH frame is not
     * ported. */
    void Destruct();

    /* the fields, by offset */
    uint32_t initArg0;        /* +0x00: first argument of 0x19003DC3 (the driver value of VCStart) */
    uint32_t initArg1;        /* +0x04: second argument of 0x19003DC3 (the value read from the engine by VCStart) */
    int32_t slotCount;        /* +0x08: the constructor's argument + 1 (entries of slots, and the count used for the receive index) */
    void **slots;             /* +0x0C: slotCount pointers, each to an object with a vtable (0x19003EA9 / 0x19003FF1 use them) */
    char *name;               /* +0x10: copy of the string 0x1900704C (0x19003DC3) */
    uint8_t started;          /* +0x14: 1 once the constructor has run */
    uint8_t gap15[3];         /* +0x15..+0x17: not known */
    VoiceRecorder recorder;   /* +0x18..+0x83: the microphone recorder (constructor 0x190034E1), see VoiceRecorder.hpp */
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
static_assert(offsetof(VoiceChat, recorder) == 0x18, "recorder");
static_assert(offsetof(VoiceChat, packetSize) == 0x84, "packetSize");
static_assert(offsetof(VoiceChat, routeToReceive) == 0x88, "routeToReceive");
static_assert(offsetof(VoiceChat, buffer) == 0x8C, "buffer");
static_assert(offsetof(VoiceChat, pendingOffset) == 0x90, "pendingOffset");
static_assert(offsetof(VoiceChat, firstIndex) == 0x98, "firstIndex");
static_assert(offsetof(VoiceChat, maxSlots) == 0x9C, "maxSlots");
static_assert(offsetof(VoiceChat, commandStatus) == 0xA0, "commandStatus");
static_assert(offsetof(VoiceChat, spare) == 0xA4, "spare");

/* hook entry points (the thunks in VoiceChat.cpp, original calling conventions and ret sizes) */
CC_THISCALL VoiceChat *S4R_VoiceChat_Construct(VoiceChat *self, int32_t slotCountMinusOne, int32_t firstIndex, void *eventEngine);
CC_THISCALL void S4R_VoiceChat_Destruct(VoiceChat *self);
CC_THISCALL bool S4R_VoiceChat_OnEvent(VoiceChat *self, VoiceEvent *event);
CC_THISCALL bool S4R_VoiceChat_ReceiveBlock(VoiceChat *self, uint8_t *buffer, int32_t player);
CC_THISCALL void S4R_VoiceChat_SetCaptureState(VoiceChat *self, bool wanted);
CC_THISCALL void S4R_VoiceChat_SetRouteToReceive(VoiceChat *self, bool route);
CC_THISCALL void S4R_VoiceChat_SetVolumePercent(VoiceChat *self, int32_t percent);
CC_THISCALL void S4R_VoiceChat_SetMixerPercent(VoiceChat *self, int32_t percent);
CC_THISCALL int32_t S4R_VoiceChat_GetMixerPercent(VoiceChat *self);
CC_THISCALL void S4R_VoiceChat_Pump(VoiceChat *self);
CC_THISCALL void S4R_VoiceChat_WaitForRecorderLevel(VoiceChat *self);

} // namespace engine::soundengine

#endif
