/*
 * CGameSettings_PlayerName.hpp - hook entry points of the player's name (0x4F00C0).
 */
#ifndef S4R_CGAMESETTINGS_PLAYERNAME_HPP
#define S4R_CGAMESETTINGS_PLAYERNAME_HPP

#include "msvc6_string.h"
#include "game/CGameSettings.hpp"

extern "C" {
/* 0x4F00C0 (thiscall: the settings, the result buffer, the slot; ret 8; the result pointer is returned in eax) */
msvc6::MsvcWString *CC_THISCALL S4R_CGameSettings_PlayerName(game::CGameSettings *self, msvc6::MsvcWString *out, int32_t slot);
}

#endif
