/* game/objects/CSettler.hpp - the settler object (RTTI CSettler, vtable 0x5C8238), a MovingEntity with the settler's role object.
   The role (an ISettlerRole subclass, see game/roles/) is owned when the byte at +0x60 is set: the destructor then deletes
   it through its virtual slot 2. The walker of the settler is the MovingEntity's walker (+0x54), whose owner flag is the
   byte at +0x50. The creation constructor 0x453180 (with a trace and an SEH frame) and the save of the object stay original. */
#ifndef S4R_CSETTLER_HPP
#define S4R_CSETTLER_HPP

#include "msvc6.h"
#include "game/objects/MovingEntity.hpp"

namespace game {
namespace roles {
class ISettlerRole;
}
}

namespace game::simulation {

class CSettler : public MovingEntity {
public:
    /* 0x453490 (thiscall, two arguments: the word for +0x0C, the id; ret 8): the constructor of a settler that is loaded
       from a save. The kind byte (+0x0A) is set to 0 here; the loader sets it. The vtable is set last. */
    CSettler *ConstructForLoad(uint16_t word0C, int id);

    /* 0x453180 (thiscall, seven arguments: x, y, the sub-type word, the player, the owned flag, the role, the id; ret 0x1C):
       the creation constructor that places a settler. The original's order is kept (see CSettler.cpp). The name is a guess. */
    CSettler *CreateAndPlace(unsigned x, unsigned y, unsigned subType, unsigned player, uint8_t owned, game::roles::ISettlerRole *newRole, int id);

    /* 0x4534D0 (thiscall, six arguments: x, y, the type index, the owned flag, the role, the id; ret 0x18): the creation
       of a settler with its role. The rebuilt order is the original's; the role's slot 11 gets the settler itself (BUGS.md
       row 142, kept). The original's SEH frame is not reproduced. */
    CSettler *Create(unsigned x, unsigned y, unsigned typeIndex, uint8_t owned, game::roles::ISettlerRole *newRole, int id);

    /* 0x4535E0 (thiscall, no arguments; ret 0): the destructor body. The vtable becomes CSettler's; when the role is owned
       (+0x60 set and the role object non-null) its slot 2 runs with 1 (the role is freed); then MovingEntity::Destruct.
       The original's EH frame (handler 0x5B36E8) is not reproduced, as in MovingEntity::Destruct. */
    void Destruct();

    /* 0x453470 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Destruct; with
       bit 0 of the flags the block goes back to the settler pool (FreeBlock). Returns the object. */
    CSettler *ScalarDeleting(unsigned flags);

    /* 0x454510 (thiscall, no arguments; ret 0): virtual slot 25, the settler's work of one tick. Unless flag bit 26 (0x4000000)
       is set: with flag bit 7 set (cleared first) the role's slot 15 gets the settler and its answer ends the tick; then, when
       no event was handled (ConvertEventIntoGoal), the role's slot 6 gets the settler. */
    /* 0x453440 (thiscall, no arguments; ret 0; virtual slot 0): returns the global at 0x62A044 (not named yet) */
    int32_t ReturnGlobal62A044();

    /* 0x454810 (thiscall, no arguments; ret 0; virtual slot 11): the health cap of the settler's type. The byte of the
       table at 0x72E14A (4 bytes per entry) at index 11 * word0C + 770 * (the low nibble of byte20), the same table that
       CreateAndPlace reads. The name is a guess. */
    uint8_t HealthCap();

    void LogicUpdate();

    /* 0x454790 (thiscall, one argument: the amount of the hit; ret 4): virtual slot 8, the settler's damage. The role's
       virtual slot 17 (ISelectableSettlerRole::AdjustForGoal, 0x452DF0) turns the amount into the damage, which
       ObjectBase::SubHealth takes from the settler's health. Called by the fight (the caller is not rebuilt yet). */
    void TakeDamage(int amount);

    /* 0x4547B0 (thiscall, one argument: the amount; ret 4; returns the health): virtual slot 6, the settler's override of
       ObjectBase::AddHealth (0x472890, the base). The cap is HealthCap(). Unless the amount is negative, the sum of the health
       (+0x21) and the amount is stored and returned when it is at most the cap. Otherwise (a negative amount, or a sum above the
       cap) the health becomes the cap, and the cap is returned. The original tests the sign with `jl`, so the negative case
       takes the cap branch; kept as it is. The name is a guess. */
    unsigned AddHealthCapped(int amount);

    /* 0x453AF0 (thiscall, two stack arguments: the owned flag and the role, an auto_ptr by value; ret 8; void): the
       settler's change to a flee role. The role (+0x60 owned flag, +0x64 pointer) and the +0x50 auto_ptr are assigned as
       MSVC6 auto_ptr operator= does; the new role's slot 11 gets the settler, then its slot 5 makes the task object that
       goes into +0x50. The SEH frame of the original (handler 0x5B3740) guards only temporaries whose owned flags are
       cleared on every path, so no cleanup runs and it is not reproduced. */
    void AssignFleeRole(unsigned ownsArg, game::roles::ISettlerRole *roleArg);

    /* 0x4536B0 (cdecl, one argument: the block; ret 0): the settler pool's free. The pool at 0x72C450 has the BlockPool
       layout; with its debug flag the block is checked first (0x588910, kept original), then it goes to the free head. */
    static void FreeBlock(void *block);

    /* 0x453640 (cdecl, one argument: the size; ret 0; returns the block): the settler pool's alloc (the size check of the
       original is not reproduced; see CSettler.cpp) */
    static void *AllocBlock(int size);

    uint8_t roleOwned;                 /* +0x60: nonzero when the role object belongs to the settler (freed with it) */
    game::roles::ISettlerRole *role;   /* +0x64: the settler's role object (its vtable is the role's class) */
};

static_assert(offsetof(CSettler, roleOwned) == 0x60, "roleOwned");
static_assert(offsetof(CSettler, role) == 0x64, "role");

}

/* the hook entries (thiscall unless noted) */
game::simulation::CSettler *CC_THISCALL S4R_CSettler_ConstructForLoad(game::simulation::CSettler *self, unsigned word0C, int id);
void CC_THISCALL S4R_CSettler_Destruct(game::simulation::CSettler *self);
game::simulation::CSettler *CC_THISCALL S4R_CSettler_ScalarDeleting(game::simulation::CSettler *self, unsigned flags);
game::simulation::CSettler *CC_THISCALL S4R_CSettler_Create(game::simulation::CSettler *self, unsigned x, unsigned y, unsigned typeIndex, unsigned owned, game::roles::ISettlerRole *role, int id);
game::simulation::CSettler *CC_THISCALL S4R_CSettler_CreateAndPlace(game::simulation::CSettler *self, unsigned x, unsigned y, unsigned subType, unsigned player, unsigned owned, game::roles::ISettlerRole *role, int id);
void CC_CDECL S4R_CSettler_FreeBlock(void *block);
void CC_THISCALL S4R_CSettler_LogicUpdate(game::simulation::CSettler *self);
int32_t CC_THISCALL S4R_CSettler_ReturnGlobal62A044(game::simulation::CSettler *self);
int32_t CC_THISCALL S4R_CSettler_HealthCap(game::simulation::CSettler *self);
void CC_THISCALL S4R_CSettler_TakeDamage(game::simulation::CSettler *self, int amount);
unsigned CC_THISCALL S4R_CSettler_AddHealthCapped(game::simulation::CSettler *self, int amount); /* 0x4547B0 */
void CC_THISCALL S4R_CSettler_AssignFleeRole(game::simulation::CSettler *self, unsigned ownsArg, game::roles::ISettlerRole *roleArg);
void *CC_CDECL S4R_CSettler_AllocBlock(int size);

#endif
