/* game/unnamed/BufferTripleRecord.hpp - a record whose buffer triple sits at +0x40 (pointer, count, capacity). The owner is not
   known (the destructor 0x4FD9A0 runs from an unwind funclet at 0x5BA203), so the name says what the record holds. The
   destructor frees the buffer without a reference count and clears the triple. */
#ifndef S4R_GAME_UNNAMED_BUFFERTRIPLERECORD_HPP
#define S4R_GAME_UNNAMED_BUFFERTRIPLERECORD_HPP

#include "msvc6.h"

namespace game::unnamed {

struct BufferTripleRecord {
    uint8_t  unknown00[0x40];
    void    *buffer;         /* +0x40: operator delete is called on it, even when it is null */
    uint32_t bufferLength;   /* +0x44: cleared */
    uint32_t bufferCapacity; /* +0x48: cleared */

    /* 0x4FD9A0 (thiscall, no arguments; ret 0): frees the buffer, then clears the buffer, its length and its capacity */
    void ReleaseBuffer();
};

static_assert(offsetof(BufferTripleRecord, buffer) == 0x40, "buffer");
static_assert(offsetof(BufferTripleRecord, bufferLength) == 0x44, "bufferLength");
static_assert(offsetof(BufferTripleRecord, bufferCapacity) == 0x48, "bufferCapacity");

} /* namespace game::unnamed */

/* hook thunk of BufferTripleRecord::ReleaseBuffer (0x4FD9A0) */
void CC_THISCALL S4R_BufferTripleRecord_ReleaseBuffer(game::unnamed::BufferTripleRecord *self);

#endif
