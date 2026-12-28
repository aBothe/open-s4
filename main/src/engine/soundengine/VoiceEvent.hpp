/*
 * VoiceEvent.hpp - the 0x20-byte event that VoiceChat::SendPending (0x19003EA9) builds on its stack and passes to the event
 * engine's SendAMessage (IAT 0x19005010). Layout from the listing: ebp-0x2C .. ebp-0x0D.
 */
#ifndef S4R_SOUNDENGINE_VOICEEVENT_HPP
#define S4R_SOUNDENGINE_VOICEEVENT_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine::soundengine {

struct VoiceEvent {
    void *vtable;      /* +0x00: the value of the IAT slot 0x1900500C */
    int32_t type;      /* +0x04: 0x25 */
    int32_t zero08;    /* +0x08: 0 */
    int32_t zero0C;    /* +0x0C: 0 */
    uint32_t sender;   /* +0x10: **(event engine + 0x18) as a dword, or 0 when either pointer is null */
    uint8_t handled;   /* +0x14: 0; the CEvn_Event::handled byte of the same layout (the event engine's event) */
    uint8_t *buffer;   /* +0x18: the packet buffer (VoiceChat::buffer) */
    uint16_t size;     /* +0x1C: the low 16 bits of the packet size */
    uint8_t player;    /* +0x1E: 0; the sender byte of CEvn_Logic::player (the same layout) */
};

static_assert(sizeof(VoiceEvent) == 0x20, "VoiceEvent is 0x20 bytes");
static_assert(offsetof(VoiceEvent, vtable) == 0x00, "vtable");
static_assert(offsetof(VoiceEvent, type) == 0x04, "type");
static_assert(offsetof(VoiceEvent, sender) == 0x10, "sender");
static_assert(offsetof(VoiceEvent, handled) == 0x14, "handled");
static_assert(offsetof(VoiceEvent, buffer) == 0x18, "buffer");
static_assert(offsetof(VoiceEvent, size) == 0x1C, "size");
static_assert(offsetof(VoiceEvent, player) == 0x1E, "player");

} // namespace engine::soundengine

#endif
