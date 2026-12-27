/* game/unnamed/BufferTripleRecord.cpp - 0x4FD9A0, frees the buffer of a BufferTripleRecord (see the header) */
#include "msvc6.h"
#include "msvc6_runtime.hpp"
#include "game/unnamed/BufferTripleRecord.hpp"

namespace game::unnamed {

/* 0x4FD9A0 (thiscall, no arguments; ret 0): operator delete runs on the buffer even when it is null (as the original does) */
void BufferTripleRecord::ReleaseBuffer()
{
    msvc6::OperatorDelete(buffer);
    buffer = nullptr;
    bufferLength = 0;
    bufferCapacity = 0;
}

} /* namespace game::unnamed */

/* 0x4FD9A0 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_BufferTripleRecord_ReleaseBuffer(game::unnamed::BufferTripleRecord *self)
{
    self->ReleaseBuffer();
    S4R_NO_TAIL_JUMP();
}
