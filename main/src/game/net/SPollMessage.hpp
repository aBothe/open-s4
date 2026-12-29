/* game/net/SPollMessage.hpp - one message as the network engine's PopMessage (slot 7) hands it to CGameHost's receive step */
#ifndef S4R_SPOLLMESSAGE_HPP
#define S4R_SPOLLMESSAGE_HPP

#include <stddef.h>
#include <stdint.h>

namespace game::net {

/* The 6 bytes of a message that the receive step reads and writes: the kind (+0, 16 bits) and the first dword of the payload
 * (+2, not aligned: a timeGetTime value of the sender). A kind 4 reply is sent with these 6 bytes. */
struct SPollMessage {
    uint16_t kind;     /* +0: the message kind */
    uint8_t  stamp[4]; /* +2: the first dword of the payload, read byte by byte (it is not aligned) */

    /* the payload as an address: the list dispatch takes it as its third argument (the message at +2) */
    uint32_t PayloadAddress() const { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(stamp)); }

    /* the dword at +2 (little endian) */
    uint32_t Stamp() const
    {
        return static_cast<uint32_t>(stamp[0]) | (static_cast<uint32_t>(stamp[1]) << 8) |
               (static_cast<uint32_t>(stamp[2]) << 16) | (static_cast<uint32_t>(stamp[3]) << 24);
    }
};

static_assert(sizeof(SPollMessage) == 6, "game::net::SPollMessage");
static_assert(offsetof(SPollMessage, stamp) == 2, "game::net::SPollMessage::stamp");

} // namespace game::net

#endif
