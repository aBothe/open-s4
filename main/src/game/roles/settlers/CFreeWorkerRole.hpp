/* game/roles/settlers/CFreeWorkerRole.hpp - the free worker settler role (RTTI CFreeWorkerRole, vtable 0x5C715C, role id 5 = FREE_WORKER,
   see RoleCatalog.hpp). PARTIAL: the virtual slots 0, 2, 3, 5, 9, 11, 14, 16 and 18 are rebuilt here (14 and 16: 0x44B0E0 and 0x44B330);
   the logic step (slot 10, 0x44AB80, LogicStep) is rebuilt too; the load constructor (0x44A240) stays the original code; the state switch (slot 7, 0x44A580,
   StateSwitch), the walk advance (slot 8, 0x44AA70, WalkAdvance) and the dump (slot 1, 0x44A3A0, Dump) are rebuilt (see CFreeWorkerRole.cpp).
   The constructor (0x44A240) reads the role from the save stream.
   The derived fields start at 0x30 (ISettlerRole is 0x30 bytes); the float at +0x30 and +0x34 are read by the load and the dump
   (walkIncrementX, walkIncrementY). The byte at +0x2D is inside the base interface's union with walkStepX (+0x2C) and is addressed as a byte. */
#ifndef S4R_CFREEWORKERROLE_HPP
#define S4R_CFREEWORKERROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleEvent.hpp"

/* CFreeWorkerRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CFreeWorkerRole final : public ISettlerRole {
public:
    CFreeWorkerRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CFreeWorkerRole(Created) { Construct(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CFreeWorkerRole::GlobalValue());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CFreeWorkerRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CFreeWorkerRole::Unlink(settler);
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return this->CFreeWorkerRole::MakeWalker(settler);
    } /* 5 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CFreeWorkerRole::StateSwitch(settler);
    } /* 7 */
    void VirtualWalkAdvance(game::simulation::ObjectBase *settler) override
    {
        this->CFreeWorkerRole::WalkAdvance(settler);
    } /* 8 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CFreeWorkerRole::QueueStep(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CFreeWorkerRole::LogicStep(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CFreeWorkerRole::ClearWalk(settler);
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CFreeWorkerRole::HandleEvent(settler, static_cast<game::roles::RoleEvent *>(event));
    } /* 14 */
    uint8_t VirtualRelease(game::simulation::ObjectBase *settler, int value) override
    {
        return this->CFreeWorkerRole::Release(settler, value);
    } /* 16 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CFreeWorkerRole::RoleId());
    } /* 18 */

    static const float &ConstK255() { static const float value = 0x1.fe00000000000p+7f; /* 255 */ return value; } /* float constant 255 */
    static const float &ConstHalf() { static const float value = 0x1p-1f; /* 0.5 */ return value; } /* float constant 0.5 */
    static const float &ConstK127_5() { static const float value = 0x1.fe00000000000p+6f; /* 127.5 */ return value; } /* float constant 127.5 */
    static const float &ConstInvK255() { static const float value = 0x1.0101020000000p-8f; /* 0.003921568859 */ return value; } /* float constant 1/255 */
    static const float &ConstOne() { static const float value = 0x1p+0f; /* 1 */ return value; } /* float constant 1.0 */
    static const double &ConstHalfD() { static const double value = 0x1p-1; /* 0.5 */ return value; } /* double constant 0.5 */
    static int &StoredValue() { return ::game::persistence::PersistentClassIds::freeWorkerRole; }
    /* 0x44A1D0 (thiscall, no arguments; ret 0; returns this): the factory's constructor (type 5). The ISettlerRole
       constructor 0x4586C0, then the vtable 0x5C715C, the bytes +0x2C and +0x2D, the word +0x2E and the dwords +0x30
       and +0x34 cleared (the last two are the floats that the load and the dump read, walkIncrementX and walkIncrementY) */
    CFreeWorkerRole *Construct();
    /* 0x44A240 (thiscall, one stack argument: the stream; ret 4; returns this): the load constructor. ISettlerRole::Load (0x458710)
       first; its unwind action is ISettlerRole::SetVtableOnly (0x444C30). Then the vtable 0x5C715C and the version, which must be 1
       (else the invalid-version throw). Then the bytes +0x2C and +0x2D (shorts, low bytes), the floats +0x30 and +0x34 (each read as a
       whitespace-delimited token and converted with atof) and the word +0x2E (unsigned short). */
    CFreeWorkerRole *ConstructForLoad(io::stream::TextReader &stream);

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

    /* 0x44B0E0 (thiscall, two arguments: the settler, the event; ret 8). Virtual slot 14: the goal events of the free worker
       (type 1 an object goal, 5 GATHER, 6 a goal with the entity word, 9 release; the other types are traced and passed on) */
    void HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);

    /* 0x44B330 (thiscall, two arguments: the settler, the value; ret 8). Virtual slot 16: the release. Clears the cell mark of
       the taskObjectId deco object (0x40FC10), sets the Visible flag when byte2D is zero, removes the word2E deco (0x40ECA0), the
       byte2C pile deposit (0x41B6F0), then the base release (0x459470); returns its result. */
    uint8_t Release(game::simulation::ObjectBase *settler, int value);

    /* 0x44A580 (thiscall, one argument: the settler; ret 4; virtual slot 7): the state switch of the logic step. CheckGoal (slot 31,
       0x459750) first, then WalkStep (0x458CE0); the state (+4, signed) selects the case of the jump table: 0 GoVirtual, 1 and 16 the
       countdown with the release, 2 the release step, 4 and 21 PutGood, 5 and 22 GetGood, 6 the base step, 13 and 30 ResourceGather,
       25 Plant, 28 and 29 Work. The other states and the states outside 0..30 do nothing. */
    void StateSwitch(game::simulation::ObjectBase *settler);

    /* 0x44AB80 (thiscall, one argument: the settler; ret 4): virtual slot 10, the logic step of the free worker. It stores the game
       tick (the dword at +0x20 of the object at 0xA32A04) in the settler's dword +0x2C, sets the cursor (SetCursor, with the task's
       record), then dispatches on the state (signed; 0..30 by a jump table, the others trace "FreeWorkerJob - TakeJob unknown
       task"). The member hides ISettlerRole::LogicStep (which dispatches through slot 10); QueueStep calls this member directly, which
       is the same function the vtable slot holds. The x87 part of state 0 is computed in double (the game runs with 53-bit
       precision); the float stores are single. The call of 0x4742F0 in states 28 and 29 pushes three arguments to a two-argument
       function (ret 8): reproduced as the original does (see the .cpp). */
    void LogicStep(game::simulation::ObjectBase *settler);

    /* 0x44AA70 (thiscall, one argument: the settler; ret 4): virtual slot 8, the walk advance. The state (+4, signed) selects the
       case: 0 the settler's frame (+0x24 of the settler) is taken modulo frames (+7) and the walk floats +0x24 and +0x28 are
       advanced by the floats +0x30 and +0x34, elapsedTicks times; 4 and 21 the frame minus elapsedTicks; 5 and 22 the frame plus elapsedTicks with a
       limit of frames; the other states, and the states outside 0..22, do nothing. */
    void WalkAdvance(game::simulation::ObjectBase *settler);

    /* 0x44A3A0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. The base dump 0x458920 runs first, then
       ' ' 1 ' ', the byte +0x2C and the byte +0x2D (unsigned) each as ' ' value ' ', the floats +0x30 and +0x34 through
       OutFloatBits, then ' ' and the word +0x2E. */
    void Dump(io::stream::TextWriter &stream);

    /* 0x44A220 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. Its body
       0x44A1C0 is ISettlerRole::SetVtableOnly; the object is freed (0x5AFEF6) only when bit 0 of the flags is set. */
    CFreeWorkerRole *ScalarDeleting(unsigned flags);

    uint32_t walkIncrementX;   /* +0x30: the float bits added to walkX for each elapsed tick in the walk advance (state 0 branch; load and dump keep the bits) */
    uint32_t walkIncrementY;   /* +0x34: the same for walkY */
};

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CFreeWorkerRole *CC_THISCALL S4R_CFreeWorkerRole_Construct(game::roles::settlers::CFreeWorkerRole *self);
game::roles::settlers::CFreeWorkerRole *CC_THISCALL S4R_CFreeWorkerRole_ConstructForLoad(game::roles::settlers::CFreeWorkerRole *self, void *stream); /* 0x44A240, ret 4 */
int CC_THISCALL S4R_CFreeWorkerRole_GlobalValue(game::roles::settlers::CFreeWorkerRole *self);
int CC_THISCALL S4R_CFreeWorkerRole_RoleId(game::roles::settlers::CFreeWorkerRole *self);
void CC_THISCALL S4R_CFreeWorkerRole_Unlink(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler);
void *CC_THISCALL S4R_CFreeWorkerRole_MakeWalker(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CFreeWorkerRole_ClearWalk(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CFreeWorkerRole_QueueStep(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler); /* 0x44B0B0 */
void CC_THISCALL S4R_CFreeWorkerRole_HandleEvent(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev); /* 0x44B0E0, ret 8 */
uint8_t CC_THISCALL S4R_CFreeWorkerRole_Release(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler, int value); /* 0x44B330, ret 8 */
game::roles::settlers::CFreeWorkerRole *CC_THISCALL S4R_CFreeWorkerRole_ScalarDeleting(game::roles::settlers::CFreeWorkerRole *self, unsigned flags); /* 0x44A220 */
void CC_THISCALL S4R_CFreeWorkerRole_StateSwitch(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler); /* 0x44A580, ret 4 */
void CC_THISCALL S4R_CFreeWorkerRole_WalkAdvance(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler); /* 0x44AA70, ret 4 */
void CC_THISCALL S4R_CFreeWorkerRole_Dump(game::roles::settlers::CFreeWorkerRole *self, io::stream::TextWriter *stream); /* 0x44A3A0, ret 4 */
void CC_THISCALL S4R_CFreeWorkerRole_LogicStep(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler); /* 0x44AB80, ret 4 */
void CC_CDECL S4R_CFreeWorkerRole_LogNotRegistered(const char *text, game::simulation::ObjectBase *settler); /* 0x44A190 (cdecl; ret 0) */

#endif
