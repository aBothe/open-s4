/**
 * @file CTiling.cpp
 * @brief CTiling (game/map/CTiling.hpp): the table readers of its vtable (slots 9 and 10)
 */

#include "s4.h"
#include "game/map/CTiling.hpp"

namespace game::map {

/* 0x522DA0 (thiscall, one argument, ret 4; vtable slot 9): the int32 at the table 0x849D34 indexed by the argument, not below 0 */
int32_t CTiling::ClampedTable849D34(int32_t index)
{
    const int32_t value = GAME_VAR(int32_t, 0x00849D34 + static_cast<uintptr_t>(static_cast<uint32_t>(index)) * 4);
    return value < 0 ? 0 : value;
}

/* 0x522DC0 (thiscall, one argument, ret 4; vtable slot 10): the table 0x8F3E0C at the argument, when below 0x4000 (unsigned)
   and negative; otherwise 0 */
int32_t CTiling::NegativeOrZeroTable8F3E0C(int32_t index)
{
    if (static_cast<uint32_t>(index) >= 0x4000) {
        return 0;
    }
    const int32_t value = GAME_VAR(int32_t, 0x008F3E0C + static_cast<uintptr_t>(static_cast<uint32_t>(index)) * 4);
    return value < 0 ? value : 0;
}

} /* namespace game::map */

int32_t CC_THISCALL S4R_CTiling_ClampedTable849D34(game::map::CTiling *self, int32_t index)
{
    const int32_t result = self->ClampedTable849D34(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CTiling_NegativeOrZeroTable8F3E0C(game::map::CTiling *self, int32_t index)
{
    const int32_t result = self->NegativeOrZeroTable8F3E0C(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x522F20 (thiscall, no arguments; ret 0; virtual slot 14): the global at 0x009A40FC */
int32_t game::map::CTiling::ReturnGlobal9A40FC()
{
    return GAME_VAR(int32_t, 0x009A40FC);
}

int32_t CC_THISCALL S4R_CTiling_ReturnGlobal9A40FC(game::map::CTiling *self)
{
    const int32_t result = self->ReturnGlobal9A40FC();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x523170 (thiscall, one argument; ret 4; virtual slot 18): the constant 0 */
int32_t game::map::CTiling::ReturnZero(int32_t unused)
{
    (void)unused;
    return 0;
}

int32_t CC_THISCALL S4R_CTiling_ReturnZero(game::map::CTiling *self, int32_t unused)
{
    const int32_t result = self->ReturnZero(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x522F10 (virtual slot 13; no arguments): the global at 0x9A4138 minus the global at 0x9A40FC */
int32_t game::map::CTiling::ReturnGlobalDifference()
{
    return GAME_VAR(int32_t, 0x009A4138) - GAME_VAR(int32_t, 0x009A40FC);
}

int32_t CC_THISCALL S4R_CTiling_ReturnGlobalDifference(game::map::CTiling *self)
{
    const int32_t result = self->ReturnGlobalDifference();
    S4R_NO_TAIL_JUMP();
    return result;
}
