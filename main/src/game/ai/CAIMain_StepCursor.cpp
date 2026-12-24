/**
 * @file CAIMain_StepCursor.cpp
 * @brief CAIMain::StepCursor (0x50E890) and CAIMain::PlayerStatValueA (0x509690), cdecl, ret 0; namespace game::ai.
 */
#include "s4.h"
#include "game/ai/CAIMain.hpp"
#include "game/ai/CAIPlayerSlotTable.hpp"
#include "game/ai/CAIResourceMap.hpp"
#include "game/statistics/CStatistic.hpp"

namespace game::ai {

/* 0x50E890 (cdecl, no arguments; ret 0): StepCursor. The original's loop runs as many times as the count at 0x805E28, each time
   calling the cell update (UpdateCellNeighbourhood, 0x50E900) at the cursor and advancing the cursor: x first, and when x reaches the
   limit (0x805E3C) y advances and x goes back to 0; when y reaches the limit too, y goes back to 0 and 0x805E2C becomes -1. */
void CAIMain::StepCursor()
{
    if (CAIResourceMap::ReadyFlag() == 0)
        return;
    int32_t count = CAIResourceMap::StepCount();
    if (count <= 0)
        return;

    int32_t x = CAIResourceMap::CursorX();
    int32_t y = CAIResourceMap::CursorY();
    do {
        UpdateCellNeighbourhood(x, y);
        const int32_t limit = CAIResourceMap::BlockCount();
        ++x;
        if (x >= limit) {
            ++y;
            x = 0;
            if (y >= limit) {
                y = 0;
                CAIResourceMap::CachedThreshold() = -1;
            }
            CAIResourceMap::CursorY() = y;
        }
        CAIResourceMap::CursorX() = x;
        --count;
    } while (count != 0);
}

/* 0x509690 (cdecl, one argument (the player); ret 0): PlayerStatValueA. The original pushes the argument and calls the statistic
   value A (0x4B72F0, S4R_StatValueA) and returns its result unchanged. */
int32_t CAIMain::PlayerStatValueA(int player)
{
    return S4R_StatValueA(player);
}

/* 0x507950 (cdecl, one argument (the player); ret 0): the manager (the pointer at 0x65F01C) gets HasPlayer (its slot 10, thiscall,
   the player as argument). When it holds, eax is the dword at +0 of the player's slot (the kind); otherwise eax is 0. */
int32_t CAIMain::AiPlayerValue(int player)
{
    if (Current()->HasPlayer(player))
        return static_cast<int32_t>(CAIPlayerSlotTable::Instance().slots[player].kind);
    return 0;
}

} /* namespace game::ai */

void CC_CDECL S4R_CAIMain_StepCursor(void)
{
    game::ai::CAIMain::StepCursor();
    S4R_NO_TAIL_JUMP();
}

int32_t CC_CDECL S4R_CAIMain_PlayerStatValueA(int32_t player)
{
    const int32_t result = game::ai::CAIMain::PlayerStatValueA(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x507950: thunk to CAIMain::AiPlayerValue (cdecl, one argument, ret 0; eax = the value) */
int32_t CC_CDECL S4R_CAIMain_AiPlayerValue(int32_t player)
{
    const int32_t result = game::ai::CAIMain::AiPlayerValue(player);
    S4R_NO_TAIL_JUMP();
    return result;
}
