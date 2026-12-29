/* game/net/SSlotSwapRequest.hpp - the message of CGameHost's slot swap (0x57B4B0, handler table slot 0x10C).
 * Only the two slot indexes are read: the first at +0x00, the second at +0x08. The bytes between them are not decoded.
 * The name is a guess; see CGameHost_SlotSwap.cpp. */
#ifndef S4R_SSLOTSWAPREQUEST_HPP
#define S4R_SSLOTSWAPREQUEST_HPP

#include <stdint.h>

namespace game::net {

struct SSlotSwapRequest {
    int32_t first;          /* +0x00: the first slot index (negative: the handler does nothing) */
    uint8_t unknown04[4];   /* +0x04: not read */
    int32_t second;         /* +0x08: the second slot index (negative: the handler does nothing) */
};

static_assert(__builtin_offsetof(SSlotSwapRequest, first) == 0x00, "SSlotSwapRequest::first");
static_assert(__builtin_offsetof(SSlotSwapRequest, second) == 0x08, "SSlotSwapRequest::second");

}

#endif
