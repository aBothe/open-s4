/* game/ecosector/EcoSectorQueue.hpp - EcoSectorQueue: one of the 43 records of CEcoSector::kindQueues */
#ifndef S4R_GAME_ECOSECTOR_ECOSECTORQUEUE_HPP
#define S4R_GAME_ECOSECTOR_ECOSECTORQUEUE_HPP

#include <stdint.h>

namespace game::ecosector {

struct EcoSectorQueue {
    uint8_t deque[0x2C];  /* +0x00: a msvc6::DequeRecord<uint16_t> */
    int32_t field2C;      /* +0x2C: saved before the deque; meaning not known */
};
static_assert(sizeof(EcoSectorQueue) == 0x30, "EcoSectorQueue is 0x30 bytes");

} /* namespace game::ecosector */

#endif
