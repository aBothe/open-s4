/* game/LoadMapAndScripts.hpp - 0x4E6360 (LoadMapAndScripts.cpp): cdecl, two stack arguments (the map name, a MsvcString *,
 * and a flag dword), plain ret; returns true. The name is a guess. */
#pragma once

#include "msvc6.h"
#include "msvc6_string.h"

/* 0x4E6360 (cdecl, two stack arguments: name and flag; ret 0): opens the map (or takes the open savegame), loads its
 * chunks into the game and starts its scripts. */
bool CC_CDECL S4R_LoadMapAndScripts_4E6360(const msvc6::MsvcString *name, uint32_t flag);
