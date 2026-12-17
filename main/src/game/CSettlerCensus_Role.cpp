/**
 * @file CSettlerCensus_Role.cpp
 * @brief CSettlerCensus
 * @details
 *   `src/game/CSettlerCensus_Role.cpp` (with `CSettlerCensus.hpp`)
 *   `CSettlerCensus::CreateRole` (0x455E70, stdcall, the settler role of a player and index). Hooked. The first rebuild read the role type at 11 bytes per entry; the original reads it at 44 bytes per entry (it computes 11 * k and then reads `[eax * 4 + 0x72E148]`), so it read other bytes and took the default case. That null role caused the earlier romans1 crash at 0x453330 in the settler creation 0x453180. Verified: the romans1, vikings1 and mayans1 seed traces are identical with the hook on and off (7/7 each; one vikings1 run showed 6/7 from harness timing and passed on re-run), and a romans1 mission run reaches the game without a crash. Constructors not rebuilt: 0x452C70, 0x44A1D0, 0x45B200, 0x452940, 0x450DA0, 0x44C8D0, 0x44B5B0, 0x450550, 0x459AF0, 0x45A270, 0x45D7F0, 0x448050, 0x45D170. The default case's report and debugger break are not reproduced.
 */

/* game/CSettlerCensus_Role.cpp - CSettlerCensus::CreateRole (0x455E70, stdcall: the player and the settler index as stack
   arguments; ret 8). It creates the role object of the settler index of the player: the role type is the byte at
   0x72E148 + (index + player * 0x46) * 44 (the original computes 11 * k and then reads [eax * 4 + 0x72E148], so the
   row stride is 44 bytes; the first rebuild used 11 and read the wrong rows); each type gets a block of its size from the game's heap (game_new), then its
   constructor, or the base constructor and the vtable inline. An empty allocation returns null.
   Not reproduced: the default case (no role for the type) reports through the trace and the debug report, then the
   original breaks into the debugger (int3) when the report says so; here it only reports and returns null. The EH frame
   of the original is not reproduced, as in the other functions. */
#include "msvc6.h"
#include "s4.h"
#include "game/CSettlerCensus.hpp"
#include "game/roles/settlers/CBuilderRole.hpp"
#include "game/roles/settlers/CCarrierRole.hpp"
#include "game/roles/settlers/CDiggerRole.hpp"
#include "game/roles/settlers/CDonkeyRole.hpp"
#include "game/roles/settlers/CFreeWorkerRole.hpp"
#include "game/roles/settlers/CGardenerRole.hpp"
#include "game/roles/settlers/CGeologistRole.hpp"
#include "game/roles/settlers/CMushroomFarmerRole.hpp"
#include "game/roles/settlers/CPioneerRole.hpp"
#include "game/roles/settlers/CSaboteurRole.hpp"
#include "game/roles/settlers/CShamanRole.hpp"
#include "game/roles/settlers/CSlaveRole.hpp"
#include "game/roles/settlers/CSoldierRole.hpp"
#include "game/roles/settlers/CSquadLeaderRole.hpp"
#include "game/roles/settlers/CThiefRole.hpp"
#include "game/roles/ISelectableSettlerRole.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/SettlerRoleId.hpp"

namespace game::simulation {

using game::roles::SettlerRoleId;

#define ROLE_TYPE_TABLE      ((uint8_t *)0x0072E148)     /* 44 bytes per entry (4 * 11), the role type first */
#define ROLE_ROW_STRIDE     44
#define ROLE_VTBL_HOUSEWKR   ((void *)0x005C7890)        /* CHouseWorkerRole */
#define ROLE_VTBL_LAB79F8    ((void *)0x005C79F8)        /* the role of type 8 */
#define ROLE_VTBL_LAB7E0C    ((void *)0x005C7E0C)        /* the role of type 9 */
#define ROLE_VTBL_LAB6A60    ((void *)0x005C6A60)        /* the role of type 0xE */
#define ROLE_LIST_NODE_SIZE  0x20

typedef void *(CC_THISCALL *RoleCtor)(void *);            /* a constructor: this in ecx, returns the object */
typedef void (CC_THISCALL *RoleBase)(void *);             /* the base constructor 0x4586C0: this in ecx, no result */

/* the base constructor and the list head of a settler role (the node points at itself) */
static void *NewListHead()
{
    void *node = InitListSentinel(game_new(ROLE_LIST_NODE_SIZE));
    return node;
}

/* 0x455E70 (stdcall, two stack arguments; ret 8) */
void *CSettlerCensus::CreateRole(int player, int index)
{
    uint8_t type = ROLE_TYPE_TABLE[(index + player * 0x46) * ROLE_ROW_STRIDE];
    void *obj;

    switch (static_cast<SettlerRoleId>(type)) {
    case SettlerRoleId::CARRIER:
        obj = game_new(0x38);
        if (obj == nullptr) break;
        return S4R_CCarrierRole_Construct(static_cast<game::roles::settlers::CCarrierRole *>(obj));
    case SettlerRoleId::DIGGER:
        obj = game_new(0x30);
        if (obj == nullptr) break;
        return S4R_CDiggerRole_Construct(static_cast<game::roles::settlers::CDiggerRole *>(obj));
    case SettlerRoleId::BUILDER:
        obj = game_new(0x30);
        if (obj == nullptr) break;
        return S4R_CBuilderRole_Construct(static_cast<game::roles::settlers::CBuilderRole *>(obj));
    case SettlerRoleId::HOUSE_WORKER:
        obj = game_new(0x34);
        if (obj == nullptr) break;
        S4R_ISettlerRole_Construct(static_cast<game::roles::ISettlerRole *>(obj));
        *(uint32_t *)((char *)obj + 0x2C) = 0;
        *(uint32_t *)((char *)obj + 0x30) = 0;
        *(void **)obj = ROLE_VTBL_HOUSEWKR;
        return obj;
    case SettlerRoleId::FREE_WORKER:
        obj = game_new(0x38);
        if (obj == nullptr) break;
        return S4R_CFreeWorkerRole_Construct(static_cast<game::roles::settlers::CFreeWorkerRole *>(obj));
    case SettlerRoleId::SOLDIER:
        obj = game_new(100);
        if (obj == nullptr) break;
        return S4R_CSoldierRole_Construct(static_cast<game::roles::settlers::CSoldierRole *>(obj));
    case SettlerRoleId::HUNTER:
        obj = game_new(0x30);
        if (obj == nullptr) break;
        S4R_ISettlerRole_Construct(static_cast<game::roles::ISettlerRole *>(obj));
        *(void **)obj = ROLE_VTBL_LAB79F8;
        return obj;
    case SettlerRoleId::PRIEST:
        obj = game_new(0x40);
        if (obj == nullptr) break;
        S4R_ISelectableSettlerRole_Construct(static_cast<game::roles::ISelectableSettlerRole *>(obj));
        /* the high byte of the object's address goes to +0x30 (the original's byte store) */
        *(uint8_t *)((char *)obj + 0x30) = (uint8_t)((uintptr_t)obj >> 0x18);
        *(void **)((char *)obj + 0x34) = NewListHead();
        *(uint32_t *)((char *)obj + 0x38) = 0;
        *(void **)obj = ROLE_VTBL_LAB7E0C;
        return obj;
    case SettlerRoleId::SABOTEUR:
        obj = game_new(0x68);
        if (obj == nullptr) break;
        return S4R_CSaboteurRole_Construct(static_cast<game::roles::settlers::CSaboteurRole *>(obj));
    case SettlerRoleId::PIONEER:
        obj = game_new(0x4C);
        if (obj == nullptr) break;
        return S4R_CPioneerRole_Construct(static_cast<game::roles::settlers::CPioneerRole *>(obj));
    case SettlerRoleId::GEOLOGIST:
        obj = game_new(0x54);
        if (obj == nullptr) break;
        return S4R_CGeologistRole_Construct(static_cast<game::roles::settlers::CGeologistRole *>(obj));
    case SettlerRoleId::GARDENER:
        obj = game_new(0x54);
        if (obj == nullptr) break;
        return S4R_CGardenerRole_Construct(static_cast<game::roles::settlers::CGardenerRole *>(obj));
    case SettlerRoleId::DARK_GARDENER:
        obj = game_new(0x50);
        if (obj == nullptr) break;
        S4R_ISettlerRole_Construct(static_cast<game::roles::ISettlerRole *>(obj));
        *(uint8_t *)((char *)obj + 0x2C) = (uint8_t)((uintptr_t)obj >> 0x18);
        *(void **)((char *)obj + 0x30) = NewListHead();
        *(uint32_t *)((char *)obj + 0x34) = 0;
        *(void **)obj = ROLE_VTBL_LAB6A60;
        return obj;
    case SettlerRoleId::MUSHROOM_FARMER:
        obj = game_new(0x30);
        if (obj == nullptr) break;
        return S4R_CMushroomFarmerRole_Construct(static_cast<game::roles::settlers::CMushroomFarmerRole *>(obj));
    case SettlerRoleId::SHAMAN:
        obj = game_new(0x74);
        if (obj == nullptr) break;
        return S4R_CShamanRole_Ctor(static_cast<game::roles::settlers::CShamanRole *>(obj));
    case SettlerRoleId::SLAVE:
        obj = game_new(0x38);
        if (obj == nullptr) break;
        return S4R_CSlaveRole_Ctor(static_cast<game::roles::settlers::CSlaveRole *>(obj));
    case SettlerRoleId::THIEF:
        obj = game_new(0x44);
        if (obj == nullptr) break;
        return S4R_CThiefRole_Construct(static_cast<game::roles::settlers::CThiefRole *>(obj));
    case SettlerRoleId::DONKEY:
        obj = game_new(0x7C);
        if (obj == nullptr) break;
        return S4R_CDonkeyRole_Construct(static_cast<game::roles::settlers::CDonkeyRole *>(obj));
    case SettlerRoleId::SQUAD_LEADER:
        obj = game_new(0x74);
        if (obj == nullptr) break;
        return S4R_CSquadLeaderRole_Construct(static_cast<game::roles::settlers::CSquadLeaderRole *>(obj));
    default:
        /* no role for the type: the original reports it (the trace 0x4F69B0 and the debug report) and breaks into the
           debugger when the report says so; neither is reproduced here, the function returns null */
        return nullptr;
    }
    return nullptr;
}

}

void *CC_STDCALL S4R_CSettlerCensus_CreateRole(int player, int index)
{
    return game::simulation::CSettlerCensus::CreateRole(player, index);
}
