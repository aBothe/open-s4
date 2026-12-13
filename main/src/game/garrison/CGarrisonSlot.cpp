/* game/garrison/CGarrisonSlot.cpp - the hooks of the garrison slot list: CopyDown (0x4632A0) and the insert (0x462FF0);
   the bodies are msvc6::Vector::CopyDown and msvc6::Vector::InsertN. */
#include "msvc6.h"
#include "game/garrison/CGarrisonSlot.hpp"

game::garrison::CGarrisonSlot *CC_THISCALL S4R_CGarrisonSlotList_CopyDown(game::garrison::CGarrisonSlotList *self,
                                                                          game::garrison::CGarrisonSlot *dest,
                                                                          const game::garrison::CGarrisonSlot *src)
{
    return self->CopyDown(dest, src);
}

void CC_THISCALL S4R_CGarrisonSlotList_InsertN(game::garrison::CGarrisonSlotList *self, game::garrison::CGarrisonSlot *pos,
                                               unsigned count, const game::garrison::CGarrisonSlot *value)
{
    self->InsertN(pos, count, value);
}
