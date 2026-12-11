/* CTradingBuildingRole.cpp - CTradingBuildingRole (CTradingBuildingRole.hpp): 0x43B3B0 (slot 0), 0x43C610 (slot 19),
   0x43B3C0 (slot 10), 0x43B390 (slot 13), 0x43B3A0 (slot 28). Not rebuilt: see the header. */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CTradingBuildingRole.hpp"
#include "game/roles/IBuildingRole.hpp"

/* game globals and constants */
#define TRADING_TYPE_ID        GAME_VAR(int, 0x006293E4)                /* the role's type id (slot 0) */
#define TRADING_KIND           0xD                                      /* the kind number of the trading building (slot 28) */

namespace game {
namespace roles {
namespace buildings {

/* 0x43B3B0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CTradingBuildingRole::TypeId()
{
    return TRADING_TYPE_ID;
}

/* 0x43C610 (thiscall, two arguments, the first unused; ret 8): virtual slot 19 */
void CTradingBuildingRole::SetTarget(int unused, uint16_t target)
{
    (void)unused;
    targetId = target;
    byte1D = 1;
}

/* 0x43B3C0 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CTradingBuildingRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x43B390 (thiscall, one argument; ret 4): virtual slot 13 */
int CTradingBuildingRole::ReturnZeroSlot13(int unused)
{
    (void)unused;
    return 0;
}

/* 0x43B3A0 (thiscall, no arguments; ret 0): virtual slot 28 */
int CTradingBuildingRole::KindSlot28()
{
    return TRADING_KIND;
}

}
}
}

/* the hook thunks end in their own ret N (no tail jump) */
CC_THISCALL int S4R_CTradingBuildingRole_TypeId(game::roles::buildings::CTradingBuildingRole *self)
{
    int r = self->TypeId();
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL void S4R_CTradingBuildingRole_SetTarget(game::roles::buildings::CTradingBuildingRole *self, int unused, int target)
{
    self->SetTarget(unused, (uint16_t)target);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL uint8_t S4R_CTradingBuildingRole_ReturnTrueSlot10(game::roles::buildings::CTradingBuildingRole *self)
{
    bool r = self->ReturnTrueSlot10();
    __asm__ __volatile__("" ::: "memory");
    return r ? 1 : 0;
}

CC_THISCALL int S4R_CTradingBuildingRole_ReturnZeroSlot13(game::roles::buildings::CTradingBuildingRole *self, int unused)
{
    int r = self->ReturnZeroSlot13(unused);
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL int S4R_CTradingBuildingRole_KindSlot28(game::roles::buildings::CTradingBuildingRole *self)
{
    int r = self->KindSlot28();
    __asm__ __volatile__("" ::: "memory");
    return r;
}
