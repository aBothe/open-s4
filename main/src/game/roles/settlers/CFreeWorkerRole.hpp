/* game/roles/settlers/CFreeWorkerRole.hpp - the free worker settler role (RTTI CFreeWorkerRole, vtable 0x5C715C, role id 5 = FREE_WORKER,
   see RoleCatalog.hpp). PARTIAL: the small virtual slots are rebuilt here (0, 3, 5, 9, 11, 18); the logic step (slot 7, 0x44A580),
   the handler and the step functions (slots 8, 10, 14, 16: 0x44AA70, 0x44AB80, 0x44B0E0, 0x44B330) and
   their helpers are still the original code (see CFreeWorkerRole.cpp).
   The constructor (0x44A240) reads the role from the save stream and the dump (slot 1, 0x44A3A0) prints it: both stay original.
   The derived fields start at 0x30 (ISettlerRole is 0x30 bytes); the float at +0x30 and +0x34 are read by the load and the dump
   (field30, field34). The byte at +0x2D is inside the base interface's union with walkStepX (+0x2C) and is addressed as a byte. */
#ifndef S4R_CFREEWORKERROLE_HPP
#define S4R_CFREEWORKERROLE_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/ISettlerRole.hpp"

/* CFreeWorkerRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CFreeWorkerRole : public ISettlerRole {
public:
    /* 0x44A1D0 (thiscall, no arguments; ret 0; returns this): the factory's constructor (type 5). The ISettlerRole
       constructor 0x4586C0, then the vtable 0x5C715C, the bytes +0x2C and +0x2D, the word +0x2E and the dwords +0x30
       and +0x34 cleared (the last two are the floats that the load and the dump read, field30 and field34) */
    CFreeWorkerRole *Construct();

    /* 0x44A210 (thiscall, no arguments; ret 0): virtual slot 0, the global at 0x629750 (its owner is not known) */
    int GlobalValue();

    /* 0x44A200 (thiscall, no arguments; ret 0): virtual slot 18, the role id of the free worker (5, FREE_WORKER) */
    int RoleId();

    /* 0x44A510 (thiscall, one argument: the settler; ret 4): virtual slot 3, unlinks the settler from its cell (0x526010) */
    void Unlink(game::simulation::ObjectBase *settler);

    /* 0x44A550 (thiscall, one argument: the settler; ret 4): virtual slot 5. The settler's walker (0x5257F0 with type 1 and the
       settler's player, the byte at +0x20 shifted by 4) gets its slot 2 call with (-1, 0). Returns the walker. The this
       pointer is not read (the original overwrites ecx with the argument). */
    void *MakeWalker(game::simulation::ObjectBase *settler);

    /* 0x44A520 (thiscall, one argument: the settler; ret 4): virtual slot 11. Unlinks the settler (0x526010), then the walk
       floats (+0x24, +0x28) and the bytes +0x2C and +0x2D are zeroed. */
    void ClearWalk(game::simulation::ObjectBase *settler);

    /* 0x44B0B0 (thiscall, one argument: the settler; ret 4). Virtual slot 9: the queue step. The current node moves to its
       next node; when that is not the list's sentinel the logic step (virtual slot 10) runs, otherwise the state becomes 0x11. */
    void QueueStep(game::simulation::ObjectBase *settler);

    /* 0x44A220 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. Its body
       0x44A1C0 is ISettlerRole::SetVtableOnly; the object is freed (0x5AFEF6) only when bit 0 of the flags is set. */
    CFreeWorkerRole *ScalarDeleting(unsigned flags);

    uint32_t field30;   /* +0x30: a float read by the load and the dump (not used as one by the rebuilt code) */
    uint32_t field34;   /* +0x34: the same */
};

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CFreeWorkerRole *CC_THISCALL S4R_CFreeWorkerRole_Construct(game::roles::settlers::CFreeWorkerRole *self);
int CC_THISCALL S4R_CFreeWorkerRole_GlobalValue(game::roles::settlers::CFreeWorkerRole *self);
int CC_THISCALL S4R_CFreeWorkerRole_RoleId(game::roles::settlers::CFreeWorkerRole *self);
void CC_THISCALL S4R_CFreeWorkerRole_Unlink(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler);
void *CC_THISCALL S4R_CFreeWorkerRole_MakeWalker(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CFreeWorkerRole_ClearWalk(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CFreeWorkerRole_QueueStep(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler); /* 0x44B0B0 */
game::roles::settlers::CFreeWorkerRole *CC_THISCALL S4R_CFreeWorkerRole_ScalarDeleting(game::roles::settlers::CFreeWorkerRole *self, unsigned flags); /* 0x44A220 */

#endif
