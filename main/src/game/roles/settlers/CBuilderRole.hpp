/* game/roles/settlers/CBuilderRole.hpp - the builder's settler role (RTTI CBuilderRole, vtable 0x5C6720), see s4.h.
   The role has no fields of its own: its object is the 0x30 bytes of ISettlerRole (the constructor 0x444A60 and the
   scalar deleting destructor are of that size). The byte at +0x2D is not named by ISettlerRole: AtSite() reads it.
   Also rebuilt: the dump (slot 1, 0x444C40). Still the original code: the stream constructor (0x444B90) and the base functions. */
#ifndef S4R_CBUILDERROLE_HPP
#define S4R_CBUILDERROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "game/roles/RoleEvent.hpp"

/* CBuilderRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CBuilderRole final : public ISettlerRole {
public:
    CBuilderRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CBuilderRole(Created) { Construct(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CBuilderRole::TypeId());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CBuilderRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CBuilderRole::ReleaseWalk(reinterpret_cast<game::movement::CWalking *>(settler));
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return this->CBuilderRole::CreateWalk(settler);
    } /* 5 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CBuilderRole::GetJob(settler);
    } /* 7 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CBuilderRole::QueueStep(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CBuilderRole::LogicUpdate(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CBuilderRole::ReleaseWalkAndClear(reinterpret_cast<game::movement::CWalking *>(settler));
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CBuilderRole::HandleEvent(settler, static_cast<game::roles::RoleEvent *>(event));
    } /* 14 */
    uint8_t VirtualRelease(game::simulation::ObjectBase *settler, int value) override
    {
        return this->CBuilderRole::Release(settler, value);
    } /* 16 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CBuilderRole::Kind());
    } /* 18 */

    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::builderRole; } /* the role's type id (slot 0) */
    /* 0x444A60 (thiscall, no arguments; ret 0; returns this): the constructor. The ISettlerRole constructor 0x4586C0,
       then the vtable 0x5C6720 and the bytes +0x2C and +0x2D cleared */
    CBuilderRole *Construct();

    /* 0x444B40 (thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor. The vtable goes
       back to ISettlerRole (0x5C67A8); bit 0 of the flags frees the object */
    CBuilderRole *ScalarDeleting(unsigned flags);

    /* 0x444B30 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x62947C) */
    int TypeId();

    /* 0x444B20 (thiscall, no arguments; ret 0): virtual slot 18, the builder's kind number (3) */
    game::roles::SettlerRoleId Kind();

    /* 0x444CB0 (thiscall, one argument: the walk; ret 4): virtual slot 3, the walk's cleanup (CWalking::Reregister) */
    void ReleaseWalk(game::movement::CWalking *walk);

    /* 0x444CC0 (thiscall, one argument: the walk; ret 4): virtual slot 11, the walk's cleanup, then the byte +0x2D = 0 */
    void ReleaseWalkAndClear(game::movement::CWalking *walk);

    /* 0x444CE0 (thiscall, one argument: the settler; ret 4; returns the walk): virtual slot 5, a walk of type 1 for the
       settler's kind (byte +0x20 >> 4), started with (-1, 0) through the walk's virtual slot 2 */
    game::movement::CWalking *CreateWalk(game::simulation::ObjectBase *settler);

    /* 0x444D10 (thiscall, one argument: the settler; ret 4): virtual slot 7, the job step: state 6 runs the base step,
       state 16 takes the job of the settler's queue entry (+0x5C, byte +0x10) and asks the manager (or releases) */
    void GetJob(game::simulation::ObjectBase *settler);

    /* 0x444E60 (thiscall, one argument: the settler; ret 4): virtual slot 9, takes the next entry of the settler's queue
       (+0x5C; the list at +0x58 is circular) and runs the logic step (slot 10) */
    void QueueStep(game::simulation::ObjectBase *settler);

    /* 0x444DB0 (thiscall, one argument: the settler; ret 4): virtual slot 10, the logic step. States 7 (walk to the
       role's position, then state 6), 16 (the goal of the job: manager slot 19 and RegisterForLogicUpdate) and 17 */
    void LogicUpdate(game::simulation::ObjectBase *settler);

    /* 0x444F70 (thiscall, two arguments: the settler, the event; ret 8): virtual slot 14, the events: type 1 (object goal,
       the target's walk position), types 7 and 9 (release with the event's value), others (RegisterForLogicUpdate(1)) */
    void HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev);

    /* 0x444EB0 (thiscall, two arguments: the settler, the value; ret 8; returns true when the base release did): virtual
       slot 16, the release: the manager of the target object (dynamic_cast) and the base release 0x459470 */
    uint8_t Release(game::simulation::ObjectBase *settler, int value);

    /* 0x444C40 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. The base dump 0x458920
       (ISettlerRole, called by address), then ' ' 1 ' ', then the byte +0x2C and the byte +0x2D as signed ints, each
       as ' ' value ' ' */
    void Dump(io::stream::TextWriter &stream);
    /* 0x444B90 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. ISettlerRole::Load (0x458710) runs on
       this, under the unwind action ISettlerRole::SetVtableOnly (0x444C30); then the vtable 0x5C6720, the version (must be 1), the
       byte2C and the byte2D (each read as a short, the low byte kept). */
    CBuilderRole *ConstructForLoad(io::stream::TextReader &stream);

    /* the byte at +0x2D: 1 while the builder works at its site (set when LogicUpdate's state 16 starts the work; cleared by a
       new object goal and by the walk release). Not named by ISettlerRole (its +0x2C is the byte2C union member). */
    uint8_t &AtSite();
};

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CBuilderRole *CC_THISCALL S4R_CBuilderRole_Construct(game::roles::settlers::CBuilderRole *self);
game::roles::settlers::CBuilderRole *CC_THISCALL S4R_CBuilderRole_ScalarDeleting(game::roles::settlers::CBuilderRole *self, unsigned flags);
int CC_THISCALL S4R_CBuilderRole_TypeId(game::roles::settlers::CBuilderRole *self);
int CC_THISCALL S4R_CBuilderRole_Kind(game::roles::settlers::CBuilderRole *self);
void CC_THISCALL S4R_CBuilderRole_ReleaseWalk(game::roles::settlers::CBuilderRole *self, game::movement::CWalking *walk);
void CC_THISCALL S4R_CBuilderRole_ReleaseWalkAndClear(game::roles::settlers::CBuilderRole *self, game::movement::CWalking *walk);
game::movement::CWalking *CC_THISCALL S4R_CBuilderRole_CreateWalk(game::roles::settlers::CBuilderRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CBuilderRole_GetJob(game::roles::settlers::CBuilderRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CBuilderRole_QueueStep(game::roles::settlers::CBuilderRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CBuilderRole_LogicUpdate(game::roles::settlers::CBuilderRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CBuilderRole_HandleEvent(game::roles::settlers::CBuilderRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);
uint8_t CC_THISCALL S4R_CBuilderRole_Release(game::roles::settlers::CBuilderRole *self, game::simulation::ObjectBase *settler, int value);
game::roles::settlers::CBuilderRole *CC_THISCALL S4R_CBuilderRole_ConstructForLoad(game::roles::settlers::CBuilderRole *self, void *stream); /* 0x444B90 (thiscall, ret 4) */
void CC_THISCALL S4R_CBuilderRole_Dump(game::roles::settlers::CBuilderRole *self, void *stream); /* 0x444C40 */

#endif
