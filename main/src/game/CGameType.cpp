/**
 * @file CGameType.cpp
 * @brief CGameType: the hook entry points of CGameType (CGameType.hpp)
 * @details
 *   The entry points of CGameType at 0x5839F0, 0x583A00 and 0x583A10. The game settings object itself is in
 *   CGameSettings.cpp.
 */

/* CGameType.cpp - the hook entry points of CGameType (CGameType.hpp) */
#include "s4.h"
#include "game/CGameType.hpp"
using game::CGameType;

static_assert(offsetof(CGameType, type) == 0x3C, "CGameType layout");
static_assert(offsetof(CGameType, flag67) == 0x67, "CGameType layout");

bool CC_THISCALL S4R_CGameType_IsType4(CGameType *self) { return self->IsType4(); }
bool CC_THISCALL S4R_CGameType_IsType3(CGameType *self) { return self->IsType3(); }
bool CC_THISCALL S4R_CGameType_Flag67(CGameType *self) { return self->Flag67(); }
