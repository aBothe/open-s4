/* game/roles/settlers/CDoorRole.hpp - the door settler role (RTTI CDoorRole, vtable 0x5C6EA4, role id 0x15 = DOOR, see RoleCatalog.hpp).
   The object is allocated with 0x2C bytes (the factory at 0x455420 pushes 0x2C), so the walk floats of ISettlerRole at
   +0x24 to +0x2C are not part of the object; the door does not use them. The fields are the base interface's: settlerId
   (the settler id given by Assign), targetId (the target object id), the settler's bytes.
   Rebuilt: the load (0x449940) and the virtual slots 0, 3, 5 to 11, 14, 16, 17 and 18 (the goal counter, the release,
   the assignment).
   Also rebuilt: the deleting destructor (slot 2, 0x449A30; its body 0x449A50 is still called by address).
   Also rebuilt: the dump (slot 1, 0x449A60).
   Still the original code: the constructors (see CDoorRole.cpp). */
#ifndef S4R_CDOORROLE_HPP
#define S4R_CDOORROLE_HPP

#include "config/ConfigVariables.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleEvent.hpp"

/* CDoorRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CDoorRole final : public ISettlerRole {
public:
    CDoorRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CDoorRole(Created) { Construct(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CDoorRole::GlobalValue());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CDoorRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CDoorRole::Unlink(settler);
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return reinterpret_cast<void *>(static_cast<uintptr_t>(this->CDoorRole::Slot5(static_cast<int>(reinterpret_cast<uintptr_t>(settler)))));
    } /* 5 */
    void VirtualStepTarget(game::simulation::ObjectBase *settler) override
    {
        this->CDoorRole::CountGoal(settler);
    } /* 6 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CDoorRole::Slot7(static_cast<int>(reinterpret_cast<uintptr_t>(settler)));
    } /* 7 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CDoorRole::ReleaseStep(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CDoorRole::LogicStep(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CDoorRole::Assign(settler);
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CDoorRole::HandleEvent(settler, static_cast<game::roles::RoleEvent *>(event));
    } /* 14 */
    uint8_t VirtualRelease(game::simulation::ObjectBase *settler, int value) override
    {
        return this->CDoorRole::Release(settler, value);
    } /* 16 */
    int VirtualAdjustValue(int value) override
    {
        return this->CDoorRole::CheckTask(value);
    } /* 17 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CDoorRole::RoleId());
    } /* 18 */

    static uint32_t &StoredLimit() { return reinterpret_cast<uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::Logic_MaxTowerDoorHealth)); }
    static int &StoredValue() { return ::game::persistence::PersistentClassIds::doorRole; }
    /* 0x449A30 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. Calls
       the destructor body 0x449A50 (not rebuilt: it stores the vptr 0x5C67A8), then frees the object when bit 0 of the flags is
       set (operator delete 0x5AFEF6, cdecl). */
    CDoorRole *ScalarDeleting(unsigned flags);

    /* 0x449A00 (thiscall, no arguments; ret 0): virtual slot 0, the global at 0x6296F8 (-1 until the game sets it; its
       owner is not known, so the name is a guess) */
    int GlobalValue();

    /* 0x4499F0 (thiscall, no arguments; ret 0): virtual slot 18, the role id of the door (0x15, DOOR) */
    int RoleId();

    /* 0x449AC0 (thiscall, one argument: the settler; ret 4): virtual slot 3, unlinks the settler from its cell (0x526010)
       when it is not null */
    void Unlink(game::simulation::ObjectBase *settler);

    /* 0x4499C0 (thiscall, one argument; ret 4): virtual slot 5, returns 0 */
    int Slot5(int unused);

    /* 0x4499D0 (thiscall, one argument; ret 4): virtual slot 7, empty */
    void Slot7(int unused);

    /* 0x444A80 (thiscall, one argument; ret 4): virtual slot 8, empty (the accessor of the other roles is 0x444A90 at slot 12) */
    void Slot8(int unused);

    /* 0x449A10 (thiscall, one argument: the settler; ret 4): virtual slot 9 (the step after a release), empty */
    void ReleaseStep(game::simulation::ObjectBase *settler);

    /* 0x449A20 (thiscall, one argument: the settler; ret 4): virtual slot 10 (the logic step), empty */
    void LogicStep(game::simulation::ObjectBase *settler);

    /* 0x449A90 (thiscall, one argument: the settler; ret 4): virtual slot 11: the settler's id becomes settlerId of the door, the
       cell link is cleared (0x526010) and the settler's health takes the global limit (0x72C3E8) */
    void Assign(game::simulation::ObjectBase *settler);

    /* 0x4499E0 (thiscall, two arguments: the settler, the event; ret 8): virtual slot 14, empty */
    void HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev);

    /* 0x449B70 (thiscall, two arguments: the settler, the value; ret 8): virtual slot 16 (the release). When targetId is set,
       the manager of the target object (+0x58) gets the settler's id (its slot 20). Returns false. */
    uint8_t Release(game::simulation::ObjectBase *settler, int value);

    /* 0x449B40 (thiscall, one argument: the value; ret 4): virtual slot 17. When the value is positive and the object of settlerId
       has no ObjectFlags::EventHandled, that object gets the manager task 0xF. Returns the value. */
    int CheckTask(int value);

    /* 0x449AE0 (thiscall, one argument: the settler; ret 4): virtual slot 6. The goal table entry of the settler's kind and
       word0C: when the settler's health is below the entry's byte 2, it is counted up (up to the global limit) and the
       settler's manager task 0xF is set. */
    void CountGoal(game::simulation::ObjectBase *settler);

    /* 0x449940 (thiscall, one argument: the stream; ret 4): the door's load. The base load (0x458710) reads the settler
       fields, then the vtable is CDoorRole's, then a dword version which must be 1 (else the invalid-map error) */
    CDoorRole &Load(io::stream::TextReader &stream);

    /* 0x449A60 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. The base dump 0x458920
       (ISettlerRole, called by address), then ' ' 1 ' ' (unsigned literal). */
    void Dump(io::stream::TextWriter &stream);
};

}
}
}

/* the hook entries (thiscall) */
int CC_THISCALL S4R_CDoorRole_GlobalValue(game::roles::settlers::CDoorRole *self);
int CC_THISCALL S4R_CDoorRole_RoleId(game::roles::settlers::CDoorRole *self);
void CC_THISCALL S4R_CDoorRole_Unlink(game::roles::settlers::CDoorRole *self, game::simulation::ObjectBase *settler);
int CC_THISCALL S4R_CDoorRole_Slot5(game::roles::settlers::CDoorRole *self, int unused);
void CC_THISCALL S4R_CDoorRole_Slot7(game::roles::settlers::CDoorRole *self, int unused);
void CC_THISCALL S4R_CDoorRole_Slot8(game::roles::settlers::CDoorRole *self, int unused);
void *CC_THISCALL S4R_CDoorRole_Load(game::roles::settlers::CDoorRole *self, void *stream);
void CC_THISCALL S4R_CDoorRole_ReleaseStep(game::roles::settlers::CDoorRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CDoorRole_LogicStep(game::roles::settlers::CDoorRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CDoorRole_Assign(game::roles::settlers::CDoorRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CDoorRole_HandleEvent(game::roles::settlers::CDoorRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);
uint8_t CC_THISCALL S4R_CDoorRole_Release(game::roles::settlers::CDoorRole *self, game::simulation::ObjectBase *settler, int value);
int CC_THISCALL S4R_CDoorRole_CheckTask(game::roles::settlers::CDoorRole *self, int value);
void CC_THISCALL S4R_CDoorRole_CountGoal(game::roles::settlers::CDoorRole *self, game::simulation::ObjectBase *settler);
game::roles::settlers::CDoorRole *CC_THISCALL S4R_CDoorRole_ScalarDeleting(game::roles::settlers::CDoorRole *self, unsigned flags); /* 0x449A30 */
void CC_THISCALL S4R_CDoorRole_Dump(game::roles::settlers::CDoorRole *self, void *stream); /* 0x449A60 */

#endif
