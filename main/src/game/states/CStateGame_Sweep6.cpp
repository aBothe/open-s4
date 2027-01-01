/* game/states/CStateGame_Sweep6.cpp - CStateGame::EmptyReturnsFalse (0x4C7220), see game/states/CStateGame.hpp */
#include "msvc6.h"
#include "game/states/CStateGame.hpp"

namespace game::states::game {

/* 0x4c7220 (thiscall, one stack argument; ret 4; returns false in al): an empty method; Construct drops the result */
bool CStateGame::EmptyReturnsFalse(int unused)
{
    return false;
}

} /* namespace game::states::game */

/* hook entry of 0x4C7220: the global thunk (thiscall, ret 4) */
bool CC_THISCALL S4R_CStateGame_EmptyReturnsFalse(::game::states::game::CStateGame *self, int unused)
{
    bool result = self->EmptyReturnsFalse(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}
