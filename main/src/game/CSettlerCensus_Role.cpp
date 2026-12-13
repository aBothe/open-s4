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

namespace game::simulation {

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

    switch (type) {
    case 1:
        obj = game_new(0x38);
        if (obj == nullptr) break;
        return ((RoleCtor)0x004450E0)(obj);
    case 2:
        obj = game_new(0x30);
        if (obj == nullptr) break;
        return ((RoleCtor)0x004475C0)(obj);
    case 3:
        obj = game_new(0x30);
        if (obj == nullptr) break;
        return ((RoleCtor)0x00444A60)(obj);
    case 4:
        obj = game_new(0x34);
        if (obj == nullptr) break;
        ((RoleBase)0x004586C0)(obj);
        *(uint32_t *)((char *)obj + 0x2C) = 0;
        *(uint32_t *)((char *)obj + 0x30) = 0;
        *(void **)obj = ROLE_VTBL_HOUSEWKR;
        return obj;
    case 5:
        obj = game_new(0x38);
        if (obj == nullptr) break;
        return ((RoleCtor)0x0044A1D0)(obj);
    case 7:
        obj = game_new(100);
        if (obj == nullptr) break;
        return ((RoleCtor)0x0045B200)(obj);
    case 8:
        obj = game_new(0x30);
        if (obj == nullptr) break;
        ((RoleBase)0x004586C0)(obj);
        *(void **)obj = ROLE_VTBL_LAB79F8;
        return obj;
    case 9:
        obj = game_new(0x40);
        if (obj == nullptr) break;
        ((RoleCtor)0x00452C70)(obj);
        /* the high byte of the object's address goes to +0x30 (the original's byte store) */
        *(uint8_t *)((char *)obj + 0x30) = (uint8_t)((uintptr_t)obj >> 0x18);
        *(void **)((char *)obj + 0x34) = NewListHead();
        *(uint32_t *)((char *)obj + 0x38) = 0;
        *(void **)obj = ROLE_VTBL_LAB7E0C;
        return obj;
    case 10:
        obj = game_new(0x68);
        if (obj == nullptr) break;
        return ((RoleCtor)0x00452940)(obj);
    case 0xB:
        obj = game_new(0x4C);
        if (obj == nullptr) break;
        return ((RoleCtor)0x00450DA0)(obj);
    case 0xC:
        obj = game_new(0x54);
        if (obj == nullptr) break;
        return ((RoleCtor)0x0044C8D0)(obj);
    case 0xD:
        obj = game_new(0x54);
        if (obj == nullptr) break;
        return ((RoleCtor)0x0044B5B0)(obj);
    case 0xE:
        obj = game_new(0x50);
        if (obj == nullptr) break;
        ((RoleBase)0x004586C0)(obj);
        *(uint8_t *)((char *)obj + 0x2C) = (uint8_t)((uintptr_t)obj >> 0x18);
        *(void **)((char *)obj + 0x30) = NewListHead();
        *(uint32_t *)((char *)obj + 0x34) = 0;
        *(void **)obj = ROLE_VTBL_LAB6A60;
        return obj;
    case 0xF:
        obj = game_new(0x30);
        if (obj == nullptr) break;
        return ((RoleCtor)0x00450550)(obj);
    case 0x10:
        obj = game_new(0x74);
        if (obj == nullptr) break;
        return ((RoleCtor)0x00459AF0)(obj);
    case 0x11:
        obj = game_new(0x38);
        if (obj == nullptr) break;
        return ((RoleCtor)0x0045A270)(obj);
    case 0x13:
        obj = game_new(0x44);
        if (obj == nullptr) break;
        return ((RoleCtor)0x0045D7F0)(obj);
    case 0x14:
        obj = game_new(0x7C);
        if (obj == nullptr) break;
        return ((RoleCtor)0x00448050)(obj);
    case 0x17:
        obj = game_new(0x74);
        if (obj == nullptr) break;
        return ((RoleCtor)0x0045D170)(obj);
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
