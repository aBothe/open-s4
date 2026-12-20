/**
 * @file CBuildingKindCursor.cpp
 * @brief CBuildingKindCursor (CBuildingKindCursor.hpp): the start of the building-kind cursor.
 */
#include "s4.h"
#include "game/ai/CBuildingKindCursor.hpp"
#include "game/CBuildingLists.hpp"

namespace game::ai {

/* the original 0x50C370 (Next of the cursor; thiscall, no arguments; ret 0), called by address */
#define AI_BUILDING_KIND_CURSOR_NEXT ((void(CC_THISCALL *)(void *))0x0050C370)

/* 0x50C330 (thiscall, no arguments; ret 0): Begin. The base Start (0x50BB70) runs first; its leftover eax, which the original
   tests, is the start index, so a start of 0 leaves the value and the found object at 0. */
void CBuildingKindCursor::Begin()
{
    Start();
    if (start == 0) {
        value = 0;
        found = 0;
        return;
    }
    value = kind;
    found = static_cast<uint32_t>(reinterpret_cast<game::simulation::CBuildingLists *>(0x006E4F80)->FirstObject(index, static_cast<int>(kind)));
    if (found == 0)
        AI_BUILDING_KIND_CURSOR_NEXT(this);
}

} /* namespace game::ai */

void CC_THISCALL S4R_CBuildingKindCursor_Begin(game::ai::CBuildingKindCursor *self)
{
    self->Begin();
    S4R_NO_TAIL_JUMP();
}
