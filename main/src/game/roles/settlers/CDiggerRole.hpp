/* game/roles/settlers/CDiggerRole.hpp - the digger's settler role (RTTI CDiggerRole, vtable 0x5C6BBC), see s4.h.
   The role has no fields of its own: its object is the 0x30 bytes of ISettlerRole. The word at +0x2C (the walk's byte2C
   and byte2D together) and the byte at +0x2E are not named by ISettlerRole: TargetHeight() and Byte2E() read them.
   Still the original code: the stream constructor (0x447630) and the base functions. The cell check 0x447D70 is LevelSiteCell. */
#ifndef S4R_CDIGGERROLE_HPP
#define S4R_CDIGGERROLE_HPP

#include "game/buildings/CBuildingLists.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "game/roles/RoleEvent.hpp"

/* CDiggerRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CDiggerRole final : public ISettlerRole {
public:
    CDiggerRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CDiggerRole(Created) { Construct(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CDiggerRole::TypeId());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CDiggerRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CDiggerRole::ReleaseWalk(reinterpret_cast<game::movement::CWalking *>(settler));
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return this->CDiggerRole::CreateWalk(settler);
    } /* 5 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CDiggerRole::GetJob(settler);
    } /* 7 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CDiggerRole::QueueStep(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CDiggerRole::LogicUpdate(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CDiggerRole::ReleaseWalkAndClear(reinterpret_cast<game::movement::CWalking *>(settler));
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CDiggerRole::HandleEvent(settler, static_cast<game::roles::RoleEvent *>(event));
    } /* 14 */
    uint8_t VirtualRelease(game::simulation::ObjectBase *settler, int value) override
    {
        return this->CDiggerRole::Release(settler, value);
    } /* 16 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CDiggerRole::Kind());
    } /* 18 */

    /* 0x6E803D: the cell table of the search: index = the step of the walk */
    static uint8_t *CellTable() { return game::buildings::CBuildingLists::ByteAt(0x30BD); }
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::diggerRole; } /* the role's type id (slot 0) */
    /* 0x4475C0 (thiscall, no arguments; ret 0; returns this): the constructor. The ISettlerRole constructor 0x4586C0,
       then the vtable 0x5C6BBC and the word +0x2C and the byte +0x2E cleared */
    CDiggerRole *Construct();

    /* 0x447600 (thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor. The vtable goes
       back to ISettlerRole (0x5C67A8); bit 0 of the flags frees the object */
    CDiggerRole *ScalarDeleting(unsigned flags);

    /* 0x4475F0 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x62963C) */
    int TypeId();

    /* 0x4475E0 (thiscall, no arguments; ret 0): virtual slot 18, the digger's kind number (2) */
    game::roles::SettlerRoleId Kind();

    /* 0x447740 (thiscall, one argument: the walk; ret 4): virtual slot 3, the walk's cleanup (CWalking::Reregister) */
    void ReleaseWalk(game::movement::CWalking *walk);

    /* 0x447750 (thiscall, one argument: the walk; ret 4): virtual slot 11, the walk's cleanup, then the word +0x20 and
       the byte +0x2E cleared */
    void ReleaseWalkAndClear(game::movement::CWalking *walk);

    /* 0x447770 (thiscall, one argument: the settler; ret 4; returns the walk): virtual slot 5, a walk of type 1 for the
       settler's kind (byte +0x20 >> 4), started with (-1, 0) through the walk's virtual slot 2 */
    game::movement::CWalking *CreateWalk(game::simulation::ObjectBase *settler);

    /* 0x4477A0 (thiscall, one argument: the settler; ret 4): virtual slot 7, the job step: state 6 runs the base step,
       state 16 takes the job of the settler's queue entry (+0x5C, byte +0x10) when the cell check (0x447D70) passes */
    void GetJob(game::simulation::ObjectBase *settler);

    /* 0x4477F0 (thiscall, one argument: the settler; ret 4): virtual slot 10, the logic step (states 6 to 24, see the .cpp) */
    void LogicUpdate(game::simulation::ObjectBase *settler);

    /* 0x447A10 (thiscall, one argument: the settler; ret 4): virtual slot 9, takes the next entry of the settler's queue
       (+0x5C; the list at +0x58 is circular) and runs the logic step (slot 10) */
    void QueueStep(game::simulation::ObjectBase *settler);

    /* 0x447980 (thiscall, two arguments: the settler, the event; ret 8): virtual slot 14, the events: type 1 (object goal
       with the 0x1000 flag of the target), types 7 and 9 (release with the event's value), others (RegisterForLogicUpdate(1)) */
    void HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev);

    /* 0x447A60 (thiscall, two arguments: the settler, the value; ret 8; returns the base release's result): virtual slot 16,
       the release: the manager of the target object (its slot 28; when that returns 0, 0x42C3B0 with the settler's id),
       then the base release 0x459470 */
    uint8_t Release(game::simulation::ObjectBase *settler, int value);

    /* 0x447D70 (thiscall, one argument: the settler; ret 4; answers al): the digger's cell check for its target site. The cell
       of the settler (index y * width + x) has the height in byte 0; it is compared with the word +0x2C (the step's value).
       Unequal and nonzero: the height moves one step towards the value unless a neighbour blocks it (true when it moved: the
       site's counter +0x188 drops, CanChangeGround (x, y, 0x1C) allows the kind 0x1C, and the kind is then set). Otherwise the
       walk-table entry of the site's slot (gridSlot + 30 * player) is cleared, and the flag byte loses 0x10 and 0x20; false.
       A blocked move clears 0x20 only. Both false paths end with the settler's walk step WalkStep (0x447AB0). */
    bool LevelSiteCell(game::simulation::ObjectBase *settler);

    /* 0x447AB0 (thiscall, one argument: the settler; ret 4): the digger's walk step toward a free cell of the site of its target (the
       name is a guess). See the .cpp */
    void WalkStep(game::simulation::ObjectBase *settler);

    /* 0x4476D0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. The base dump 0x458920
       (ISettlerRole, called by address), then ' ' 1 ' ', ' ' the word +0x2C ' ', ' ' the byte +0x2E (int) ' ' */
    void Dump(io::stream::TextWriter &stream);
    /* 0x447630 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. ISettlerRole::Load (0x458710) runs on
       this, under the unwind action ISettlerRole::SetVtableOnly (0x444C30); then the vtable 0x5C6BBC, the version (must be 1), the
       word Word2C() (+0x2C) and the byte Byte2E() (+0x2E, read as a short, the low byte kept). */
    CDiggerRole *ConstructForLoad(io::stream::TextReader &stream);

    /* the word at +0x2C: the height the settler's cell must reach. LogicUpdate's state 16 and WalkStep take it from the walk
       table (CellTable and the site's grid); LevelSiteCell moves the cell's height towards it. Not named by ISettlerRole
       (its +0x2C is a union member). */
    uint16_t &TargetHeight();

    /* the byte at +0x2E: not named by ISettlerRole */
    uint8_t &Byte2E();
};

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CDiggerRole *CC_THISCALL S4R_CDiggerRole_Construct(game::roles::settlers::CDiggerRole *self);
game::roles::settlers::CDiggerRole *CC_THISCALL S4R_CDiggerRole_ScalarDeleting(game::roles::settlers::CDiggerRole *self, unsigned flags);
int CC_THISCALL S4R_CDiggerRole_TypeId(game::roles::settlers::CDiggerRole *self);
int CC_THISCALL S4R_CDiggerRole_Kind(game::roles::settlers::CDiggerRole *self);
void CC_THISCALL S4R_CDiggerRole_ReleaseWalk(game::roles::settlers::CDiggerRole *self, game::movement::CWalking *walk);
void CC_THISCALL S4R_CDiggerRole_ReleaseWalkAndClear(game::roles::settlers::CDiggerRole *self, game::movement::CWalking *walk);
game::movement::CWalking *CC_THISCALL S4R_CDiggerRole_CreateWalk(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CDiggerRole_GetJob(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CDiggerRole_LogicUpdate(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CDiggerRole_QueueStep(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CDiggerRole_HandleEvent(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);
uint8_t CC_THISCALL S4R_CDiggerRole_Release(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler, int value);
game::roles::settlers::CDiggerRole *CC_THISCALL S4R_CDiggerRole_ConstructForLoad(game::roles::settlers::CDiggerRole *self, void *stream); /* 0x447630 (thiscall, ret 4) */
void CC_THISCALL S4R_CDiggerRole_Dump(game::roles::settlers::CDiggerRole *self, void *stream); /* 0x4476D0 */
uint8_t CC_THISCALL S4R_CDiggerRole_LevelSiteCell(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler); /* 0x447D70 (ret 4) */
void CC_THISCALL S4R_CDiggerRole_WalkStep(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler); /* 0x447AB0 (ret 4) */

#endif
