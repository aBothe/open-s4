/* game/ai/darktribe/SAIKindIterator.cpp - SAIKindIterator (SAIKindIterator.hpp), the squad manager's object iterator. Rebuilt: Init
   (0x50BBC0). The original's other two iterator functions (0x50BBE0, 0x50BC00) are still original. */
#include "s4.h"
#include "game/ai/darktribe/SAIKindIterator.hpp"

namespace game::ai::darktribe {

/* 0x50BBC0 (thiscall, two stack arguments: the player, then the kind; ret 8). See the header. */
void SAIKindIterator::Init(uint32_t p, uint32_t k)
{
    kind = k;
    current = nullptr;
    player = p;
}

}

/* 0x50BBC0 */
void CC_THISCALL S4R_SAIKindIterator_Init(game::ai::darktribe::SAIKindIterator *self, uint32_t player, uint32_t kind)
{
    self->Init(player, kind);
    S4R_NO_TAIL_JUMP();
}
