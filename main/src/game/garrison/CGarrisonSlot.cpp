/* game/garrison/CGarrisonSlot.cpp - the hook of the garrison slot list's CopyDown, 0x4632A0 (the body is msvc6::Vector::CopyDown). */
#include "msvc6.h"
#include "game/garrison/CGarrisonSlot.hpp"

game::garrison::CGarrisonSlot *CC_THISCALL S4R_CGarrisonSlotList_CopyDown(game::garrison::CGarrisonSlotList *self,
                                                                          game::garrison::CGarrisonSlot *dest,
                                                                          const game::garrison::CGarrisonSlot *src)
{
    return self->CopyDown(dest, src);
}
