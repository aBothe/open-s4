/* game/CLineList_SetAnchor_Sweep11.cpp - CLineList::SetAnchor (0x538EB0), see CLineList.hpp. */
#include "msvc6.h"
#include "game/CLineList.hpp"

namespace game {

/* 0x538EB0 (thiscall, one stack argument: the line; ret 4; returns al = 1): the anchor is the line when it is below the count
   (signed compare), else count - 1 (the last line). */
bool CLineList::SetAnchor(int32_t line)
{
    anchor = line < count ? line : count - 1;
    return true;
}

}

/* 0x538EB0 (thiscall, one stack argument; ret 4; returns al = 1) */
bool CC_THISCALL S4R_CLineList_SetAnchor(game::CLineList *self, int32_t line)
{
    bool result = self->SetAnchor(line);
    S4R_NO_TAIL_JUMP();
    return result;
}
