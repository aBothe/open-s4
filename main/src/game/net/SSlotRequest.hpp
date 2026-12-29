/* game/net/SSlotRequest.hpp - the 12-byte payload of the lobby's two player slot requests (the messages 0x41C and 0x420) */
#ifndef S4R_SSLOTREQUEST_HPP
#define S4R_SSLOTREQUEST_HPP

#include <stdint.h>

namespace game::net {

struct SSlotRequest {
    int32_t slot;  /* +0x00: the player slot; a negative one is not sent */
    int32_t kind;  /* +0x04: the setting that changes (0x41C); -1 in the 0x420 request of the lobby's event 0x51 */
    int32_t value; /* +0x08 */
};
static_assert(sizeof(SSlotRequest) == 0xC, "the request is 12 bytes");

}

#endif
