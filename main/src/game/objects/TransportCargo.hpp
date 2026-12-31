/* game/objects/TransportCargo.hpp - TransportCargo: one of the eight 12-byte cargo elements of CTransportShip (+0xC0). The
   names are guesses. */
#pragma once

#include <stdint.h>

namespace game::simulation {

struct TransportCargo {
    uint32_t key;     /* +0x00: 0 when free */
    uint32_t count;   /* +0x04 */
    uint32_t word8;   /* +0x08: written by Write (meaning not known) */
};
static_assert(sizeof(TransportCargo) == 12, "TransportCargo is 12 bytes");

} /* namespace game::simulation */
