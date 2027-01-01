/* game/ai/SAIOwnerIterator.cpp - SAIOwnerIterator (SAIOwnerIterator.hpp), the owner's list iterator. Rebuilt: Begin (0x514FC0).
   Next (0x514FE0) is still the original's call. */
#include "msvc6.h"
#include "game/ai/SAIOwnerIterator.hpp"
#include "game/ai/taskforce/CAITaskForceGroup.hpp"

namespace game::ai {

/* 0x514FC0 (thiscall, two stack arguments: the base (owner + 0x5C) and the bucket index; ret 8). See the header. */
void SAIOwnerIterator::Begin(void *base, uint32_t index)
{
    cur = nullptr;
    next = static_cast<const taskforce::CAITaskForceGroup *>(base)->lists[index];
}

}

/* 0x514FC0 */
void CC_THISCALL S4R_SAIOwnerIterator_Begin(game::ai::SAIOwnerIterator *self, void *base, uint32_t index)
{
    self->Begin(base, index);
    S4R_NO_TAIL_JUMP();
}
