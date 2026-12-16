/* game/ecosector/CEcoBlockQueue.cpp - CEcoBlockQueue::Reset (0x4F6BD0) and CEcoBlockQueue::IsEmpty (0x4F6C70), with their thunks. */
#include "game/ecosector/CEcoBlockQueue.hpp"

namespace game::ecosector {

/* 0x4F6BD0 (thiscall, ret 0): the original clears 0x284 dwords (0xA10 bytes) from this and returns this in eax */
CEcoBlockQueue *CEcoBlockQueue::Reset()
{
    uint32_t *words = reinterpret_cast<uint32_t *>(this);
    for (uint32_t i = 0; i < 0x284; ++i)
        words[i] = 0;
    return this;
}

/* 0x4F6C70 (thiscall, ret 0): the queue is empty when head equals tail */
bool CEcoBlockQueue::IsEmpty() const
{
    return head == tail;
}

} /* namespace game::ecosector */

/* 0x4F6BD0 (thiscall, ret 0): returns self, as the original leaves it in eax */
game::ecosector::CEcoBlockQueue *CC_THISCALL S4R_CEcoBlockQueue_Reset(game::ecosector::CEcoBlockQueue *self)
{
    return self->Reset();
}

/* 0x4F6C70 (thiscall, ret 0) */
bool CC_THISCALL S4R_CEcoBlockQueue_IsEmpty(const game::ecosector::CEcoBlockQueue *self)
{
    return self->IsEmpty();
}
