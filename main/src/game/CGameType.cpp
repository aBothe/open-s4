/**
 * @file CGameType.cpp
 * @brief -
 * @details
 *   the hook entry points of CGameType (CGameType.hpp)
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
