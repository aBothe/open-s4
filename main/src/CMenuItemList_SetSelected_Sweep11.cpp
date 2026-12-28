/* CMenuItemList_SetSelected_Sweep11.cpp - CMenuItemList::SetSelected (0x5623F0), see CMenuItemList.hpp. */
#include "msvc6.h"
#include "CMenuItemList.hpp"

/* 0x5623F0 (thiscall, one stack argument: the item; ret 4; returns al = 1): selected is the item when it is below the count
   (signed compare), else count - 1 (the last item). */
bool CMenuItemList::SetSelected(int32_t item)
{
    selected = item < count ? item : count - 1;
    return true;
}

/* 0x5623F0 (thiscall, one stack argument; ret 4; returns al = 1) */
bool CC_THISCALL S4R_CMenuItemList_SetSelected(CMenuItemList *self, int32_t item)
{
    bool result = self->SetSelected(item);
    S4R_NO_TAIL_JUMP();
    return result;
}
