/*
 * CGameSettings_StartSetup.hpp - hook entry point of the start setup of a slot (0x4F1220).
 */
#ifndef S4R_CGAMESETTINGS_STARTSETUP_HPP
#define S4R_CGAMESETTINGS_STARTSETUP_HPP

#include "msvc6_string.h"

extern "C" {
/* 0x4F1220 (cdecl, seven stack arguments: race, start x, start y, colour, address, the name (a std::wstring by value, 16
 * bytes), the player type; ret 0; eax = the player's index, or 0 on the early exits) */
int32_t CC_CDECL S4R_CGameSettings_StartSetup(int32_t race, int32_t startX, int32_t startY, int32_t colour, int32_t address,
                                              msvc6::MsvcWString name, int32_t playerType);
}

#endif
