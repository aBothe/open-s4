/* game/info/CInfoExchange.cpp - CInfoExchange::Reset (0x4A95A0, virtual slot 0 of the info records). */
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "game/info/CInfoExchange.hpp"

namespace game::info {

/* 0x4A95A0: size = GetSize() (slot 1); if size > 4, zero size - 4 bytes from +4 (the same bytes as memset). */
void CInfoExchange::Reset()
{
    const uint32_t size = GetSize();
    if (size > 4) {
        memset(reinterpret_cast<char *>(this) + 4, 0, size - 4);
    }
}

} /* namespace game::info */

void CC_THISCALL S4R_CInfoExchange_Reset(game::info::CInfoExchange *self)
{
    self->CInfoExchange::Reset();
    S4R_NO_TAIL_JUMP();
}
