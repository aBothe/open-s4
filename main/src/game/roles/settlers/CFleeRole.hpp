/* game/roles/settlers/CFleeRole.hpp - the flee settler role (RTTI CFleeRole, vtable 0x5C7000, role id 0x12 = FLEE), see s4.h.
   Rebuilt: the queue step (slot 9, 0x44A0C0), the logic step (slot 10, 0x44A090), the event handler (slot 14, 0x44A0F0),
   the start (slot 11, 0x449D60), the scalar deleting destructor (slot 2), slots 0, 3, 5, 7, 8, 15, 16 and 18.
   Also rebuilt: the dump (slot 1, 0x449D20).
   Still the original code: the flee search (slot 6, 0x449DD0: map scan with the RNG, the settler's flee target) and the
   stream loader constructor (0x449CA0, not a vtable slot).
   The object's own fields: none found yet (the allocation size is not known; the class adds no fields in the rebuilt code). */
#ifndef S4R_CFLEEROLE_HPP
#define S4R_CFLEEROLE_HPP

#include "game/RingStepTable.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleEvent.hpp"

/* CFleeRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CFleeRole final : public ISettlerRole {
public:
    CFleeRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CFleeRole(Created) { Construct(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CFleeRole::Slot0Value());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CFleeRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CFleeRole::WalkRegister(settler);
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return this->CFleeRole::CreateTask(settler);
    } /* 5 */
    void VirtualStepTarget(game::simulation::ObjectBase *settler) override
    {
        this->CFleeRole::FleeSearch(settler);
    } /* 6 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CFleeRole::Stub7(settler);
    } /* 7 */
    void VirtualWalkAdvance(game::simulation::ObjectBase *settler) override
    {
        this->CFleeRole::Stub8(settler);
    } /* 8 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CFleeRole::QueueStep(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CFleeRole::LogicStep(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CFleeRole::Begin(settler);
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CFleeRole::HandleEvent(settler, static_cast<game::roles::RoleEvent *>(event));
    } /* 14 */
    uint8_t VirtualStepSector(game::simulation::ObjectBase *settler) override
    {
        return this->CFleeRole::Slot15(settler) ? 1 : 0;
    } /* 15 */
    uint8_t VirtualRelease(game::simulation::ObjectBase *settler, int value) override
    {
        return this->CFleeRole::Release(settler, value);
    } /* 16 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CFleeRole::RoleId());
    } /* 18 */

    static uint32_t &GlobalSlot0Value() { return reinterpret_cast<uint32_t &>(::game::persistence::PersistentClassIds::fleeRole); } /* the role type id of slot 0 (the global of Slot0Value) */
    static uint16_t &SectorSearchLimit() { return GAME_VAR(uint16_t, ::game::RingStepTable::Bytes(0xCEu)); } /* the limit of the sector loop in FindCellNearSector (guess) */
    /* 0x449C20 (fastcall: this in ecx; ret 0; returns this): the base constructor (ISettlerRole::Construct, 0x4586C0), then the
       vtable 0x5C7000 at +0x00 */
    CFleeRole *Construct();
    /* 0x449CA0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. ISettlerRole::Load (0x458710) runs
       first; its unwind action is ISettlerRole::SetVtableOnly (0x444C30). Then the vtable 0x5C7000 at +0x00 and the version (must be 1). */
    CFleeRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x449C50 (slot 18, thiscall, no arguments; ret 0): the role id of the flee role (0x12) */
    int RoleId() const { return static_cast<int>(game::roles::SettlerRoleId::FLEE); }

    /* 0x449C40 (slot 7, thiscall, one argument; ret 4): empty */
    void Stub7(void *arg) { (void)arg; }

    /* 0x44A080 (slot 8, thiscall, one argument; ret 4): empty */
    void Stub8(void *arg) { (void)arg; }

    /* 0x449C60 (slot 0, thiscall, no arguments; ret 0): the dword at 0x629730 (its meaning is not known) */
    uint32_t Slot0Value() const;

    /* 0x449C70 (slot 2, thiscall, one argument: the flags; ret 4): the scalar deleting destructor (the base has no
       destructor work); the object is freed when bit 1 of the flags is set. Returns this. */
    CFleeRole *ScalarDelete(unsigned flags);

    /* 0x449D50 (slot 3, thiscall, one argument; ret 4): the walk re-registration (0x526010) of the argument */
    void WalkRegister(void *arg);

    /* 0x449DA0 (slot 5, thiscall, one argument: the settler; ret 4): creates the flee task object of the settler's kind
       (0x5257F0 with (0, kind)) and calls its slot 2 with (-1, 0). Returns the object. */
    void *CreateTask(game::simulation::ObjectBase *settler);

    /* 0x449D60 (slot 11, thiscall, one argument: the settler; ret 4): the start of the flee: the walk re-registration,
       CreateTask, the settler's 0x454010 and 0x470C70(1); the role's byte +6 is set to 1 */
    void Begin(game::simulation::ObjectBase *settler);

    /* 0x44A0C0 (slot 9, thiscall, one argument: the settler; ret 4): the step after a release: the logic step */
    void QueueStep(game::simulation::ObjectBase *settler);

    /* 0x44A090 (slot 10, thiscall, one argument: the settler; ret 4): the logic step. The settler's position goal is
       checked (0x459020 with the cursor entry +8); in state 0x11 the settler's byte +0x46 is cleared */
    void LogicStep(game::simulation::ObjectBase *settler);

    /* 0x44A0F0 (slot 14, thiscall, two arguments: the settler, the event; ret 8): the event is passed on: when the
       settler does not have the flag 0x20000000, its 0x470C70 is called with 1 */
    void HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);

    /* 0x449DD0 (slot 6, thiscall, one argument: the settler; ret 4): the flee search. The settler's own sector gets the
       role (CSettlers::CreateRole with the race and the type; AssignFleeRole; the sector's push and the goal). Otherwise
       the role's byte +5 is set from 0x459880 and the walk to a free cell of the same sector is set up (see CFleeRole.cpp).
       The EH frame of the original is not reproduced (no try block). */
    void FleeSearch(game::simulation::ObjectBase *settler);

    /* 0x51E100 (cdecl, three arguments: the player, the x and the y pointers; ret 0; bool in al): the first cell in the offset
       order from *x, *y whose territory tile lies in the sector of the start cell (the tile of TileIds) and is owned by the
       player. The offsets
       of the table at 0x66E6EC are tried in order, 0 up to and including the u16 limit at 0x66E686. On success *x and *y
       get the cell. A start sector of 0 gives false. */
    static bool FindCellNearSector(int player, int32_t *x, int32_t *y);

    /* 0x44A0E0 (slot 15, thiscall, one argument; ret 4): returns false */
    bool Slot15(void *arg) { (void)arg; return false; }

    /* 0x44A0D0 (slot 16, thiscall, two arguments: the settler, the value; ret 8): the release; returns false and does nothing */
    bool Release(game::simulation::ObjectBase *settler, int value) { (void)settler; (void)value; return false; }

    /* 0x449D20 (slot 1, thiscall, one argument: the stream; ret 4): the debug dump. The base dump 0x458920 (ISettlerRole,
       called by address), then ' ' 1 ' ' (unsigned literal). */
    void Dump(io::stream::TextWriter &stream);
};

}
}
}

/* the hook entries (thiscall) */
int CC_THISCALL S4R_CFleeRole_RoleId(game::roles::settlers::CFleeRole *self);
void CC_THISCALL S4R_CFleeRole_Stub7(game::roles::settlers::CFleeRole *self, void *arg);
void CC_THISCALL S4R_CFleeRole_Stub8(game::roles::settlers::CFleeRole *self, void *arg);
uint32_t CC_THISCALL S4R_CFleeRole_Slot0Value(game::roles::settlers::CFleeRole *self);
game::roles::settlers::CFleeRole *CC_THISCALL S4R_CFleeRole_ScalarDelete(game::roles::settlers::CFleeRole *self, unsigned flags);
void CC_THISCALL S4R_CFleeRole_WalkRegister(game::roles::settlers::CFleeRole *self, void *arg);
void *CC_THISCALL S4R_CFleeRole_CreateTask(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CFleeRole_Begin(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CFleeRole_QueueStep(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CFleeRole_LogicStep(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CFleeRole_HandleEvent(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);
bool CC_THISCALL S4R_CFleeRole_Slot15(game::roles::settlers::CFleeRole *self, void *arg);
bool CC_THISCALL S4R_CFleeRole_Release(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler, int value);
game::roles::settlers::CFleeRole *CC_THISCALL S4R_CFleeRole_Construct(game::roles::settlers::CFleeRole *self);
void CC_THISCALL S4R_CFleeRole_Dump(game::roles::settlers::CFleeRole *self, void *stream); /* 0x449D20 */
game::roles::settlers::CFleeRole *CC_THISCALL S4R_CFleeRole_ConstructForLoad(game::roles::settlers::CFleeRole *self, void *stream); /* 0x449CA0 (ret 4; returns this) */
void CC_THISCALL S4R_CFleeRole_FleeSearch(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler); /* 0x449DD0, ret 4 */
bool CC_CDECL S4R_CFleeRole_FindCellNearSector(int player, int32_t *x, int32_t *y); /* 0x51E100, cdecl, ret 0 */

#endif
