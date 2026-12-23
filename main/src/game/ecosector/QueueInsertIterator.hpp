/* game/ecosector/QueueInsertIterator.hpp - QueueInsertIterator: the insert iterator the original passes by value to its
   copy of a queue range into the middle of a queue (0x478B80): the queue written to and the place in it. */
#ifndef S4R_GAME_ECOSECTOR_QUEUEINSERTITERATOR_HPP
#define S4R_GAME_ECOSECTOR_QUEUEINSERTITERATOR_HPP

#include "msvc6_deque.h"

namespace game::ecosector {

struct QueueInsertIterator {
    msvc6::DequeRecord<uint16_t>  *container; /* +0 */
    msvc6::DequeIterator<uint16_t> it;        /* +4 */
};
static_assert(sizeof(QueueInsertIterator) == 0x14, "QueueInsertIterator is 0x14 bytes");

} /* namespace game::ecosector */

#endif
