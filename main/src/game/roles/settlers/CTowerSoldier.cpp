/**
 * @file CTowerSoldier.cpp
 * @brief CTowerSoldier (RTTI, vtable 0x5C9A1C), a settler role; the four stub slots 23 to 26 (see CTowerSoldier.hpp)
 */

/* CTowerSoldier.cpp - the stub slots 0x444AE0, 0x444AF0, 0x444B00, 0x444B10 (each returns 0). The other own slots of
   CTowerSoldier (0x45E850 to 0x45F580) are not rebuilt yet. */
#include "s4.h"
#include "game/roles/settlers/CTowerSoldier.hpp"

namespace game {
namespace roles {
namespace settlers {

/* 0x444AE0 (thiscall, no arguments; ret 0) */
uint32_t CTowerSoldier::ReturnZero()
{
    return 0;
}

/* 0x444AF0 (thiscall, one argument; ret 4) */
uint32_t CTowerSoldier::ReturnZero24(int unused)
{
    (void)unused;
    return 0;
}

/* 0x444B00 (thiscall, one argument; ret 4) */
uint32_t CTowerSoldier::ReturnZero25(int unused)
{
    (void)unused;
    return 0;
}

/* 0x444B10 (thiscall, one argument; ret 4) */
uint32_t CTowerSoldier::ReturnZero26(int unused)
{
    (void)unused;
    return 0;
}

}
}
}

CC_THISCALL uint32_t S4R_CTowerSoldier_ReturnZero(game::roles::settlers::CTowerSoldier *self)
{
    uint32_t result = self->ReturnZero();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CTowerSoldier_ReturnZero24(game::roles::settlers::CTowerSoldier *self, int unused)
{
    uint32_t result = self->ReturnZero24(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CTowerSoldier_ReturnZero25(game::roles::settlers::CTowerSoldier *self, int unused)
{
    uint32_t result = self->ReturnZero25(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CTowerSoldier_ReturnZero26(game::roles::settlers::CTowerSoldier *self, int unused)
{
    uint32_t result = self->ReturnZero26(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}
