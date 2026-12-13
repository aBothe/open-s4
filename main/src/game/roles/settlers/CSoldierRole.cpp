/* CSoldierRole.cpp - CSoldierRole (CSoldierRole.hpp): 0x45B200 (Construct), 0x45B2A0 (TypeId), 0x45B290 (Kind).
   Not rebuilt yet (original code): the constructor body 0x45B2D0, the scalar deleting
   destructor 0x45B2B0, and the secondary-subobject functions 0x47B350, 0x45CD60, 0x45CFB0, 0x45CD90, 0x45CF80 (they
   run with this = object + 0x30); the shared functions 0x45B590, 0x45B7D0, 0x45B8C0, 0x45B710, 0x45CFF0, 0x45BE40,
   0x45C550, 0x45C1E0, 0x45C600, 0x45D010, 0x45D050, 0x45D060 and the interface slots 0x458F20, 0x458C10, 0x444A90,
   0x444AA0, 0x4597F0, 0x452DF0, 0x444AC0, 0x459410, 0x459440, 0x459870, 0x459860, 0x459630, 0x459750, 0x459260,
   0x452D90-0x452DD0 (see the notes at the end of CSquadLeaderRole.cpp). */
#include "s4.h"
#include "game/roles/settlers/CSoldierRole.hpp"
#include "game/roles/CWarriorBehavior.hpp"

/* the soldier's type id (slot 0, 0x45B2A0 reads it) */
#define SOLDIER_TYPE_ID  GAME_VAR(int, 0x0062BF80)
/* the soldier's kind number (slot 18, 0x45B290) */
#define SOLDIER_KIND     7
/* the byte copied into +0x49 by the constructor (the owner is not known) */
#define SOLDIER_FLAG_49  GAME_VAR(uint8_t, 0x00731E18)
/* the vtables of the soldier: the primary one at +0, the ISettlerRole part at +0x30 (RTTI offset 48) */
#define SOLDIER_VTABLE_PRIMARY    0x005C967C
#define SOLDIER_VTABLE_SECONDARY  0x005C9664
/* the offset of the warrior behaviour mixin in the soldier */
#define SOLDIER_MIXIN_OFFSET      0x30

namespace game {
namespace roles {
namespace settlers {

/* 0x45B200 (thiscall, no arguments; ret 0; returns this). The original runs in an EH frame; its cleanup on an exception is
   not reproduced. The byte at +0x54 is copied from the stack byte [esp+0x0F] of the original frame, which the original
   never writes: its value is undefined there (bug of the original, see BUGS.md); the rebuild stores 0. */
CSoldierRole *CSoldierRole::Construct()
{
    game::roles::ISelectableSettlerRole::Construct();
    char *s = reinterpret_cast<char *>(this);
    reinterpret_cast<game::roles::CWarriorBehavior *>(s + SOLDIER_MIXIN_OFFSET)->Construct();
    *(uint8_t *)(s + 0x54) = 0;
    void *sentinel = game_new(0x20);
    *(void **)sentinel = sentinel;
    *(void **)((char *)sentinel + 4) = sentinel;
    *(void **)(s + 0x58) = sentinel;
    *(uint32_t *)(s + 0x5C) = 0;
    *(void **)s = (void *)SOLDIER_VTABLE_PRIMARY;
    *(void **)(s + SOLDIER_MIXIN_OFFSET) = (void *)SOLDIER_VTABLE_SECONDARY;
    *(uint8_t *)(s + 0x48) = 0;
    *(uint8_t *)(s + 0x49) = SOLDIER_FLAG_49;
    *(uint32_t *)(s + 0x4C) = 0;
    *(uint32_t *)(s + 0x50) = 0;
    *(uint32_t *)(s + 0x60) = 0;
    return this;
}

/* 0x45B2A0 (thiscall, no arguments; ret 0) */
int CSoldierRole::TypeId()
{
    return SOLDIER_TYPE_ID;
}

/* 0x45B290 (thiscall, no arguments; ret 0) */
int CSoldierRole::Kind()
{
    return SOLDIER_KIND;
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

CC_THISCALL game::roles::settlers::CSoldierRole *S4R_CSoldierRole_Construct(game::roles::settlers::CSoldierRole *self)
{
    return self->Construct();
}

CC_THISCALL int S4R_CSoldierRole_TypeId(game::roles::settlers::CSoldierRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSoldierRole_Kind(game::roles::settlers::CSoldierRole *self)
{
    auto result = self->Kind();
    ROLE_NO_TAIL_JUMP();
    return result;
}
