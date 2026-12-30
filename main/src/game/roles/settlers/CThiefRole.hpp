/* game/roles/settlers/CThiefRole.hpp - the thief settler role (RTTI CThiefRole, vtable 0x5C98C0, role id 0x13 = THIEF), see s4.h.
   Rebuilt: the constructor (0x45D7F0, the default one that CSettlers::CreateRole calls; the loader constructor is 0x45D900),
   the queue step (slot 9, 0x45E160), the logic step (slot 10, 0x45DE70, states 7, 10, 14, 17, 21, 22, 24),
   the release (slot 16, 0x45DC40), the assign (slot 11, 0x45DBD0), the task creation (slot 5, 0x45DC10), the scalar
   deleting destructor (slot 2), and slots 0 and 18.
   Rebuilt also: the queue reset (slot 3, 0x45DB70, the same routine as the gardener's ResetQueue) and the random walk
   of the stock (slot 6, 0x45DC90).
   Rebuilt also: the logic update (slot 7, 0x45DCC0: the states 6, 21 and 22), the walk value (slot 8, 0x45DE00: the
   states 21 and 22) and the handler's cell check CellOfOwnerTeam (0x45E660, stdcall).
   Rebuilt also: the handler (slot 14, 0x45E190: the jump table on the event type 7, 9, 17, 24, 25; the goal sends).
   Rebuilt also: the stream loader constructor (0x45D900, CThiefRole::Load).
   Rebuilt also: the dump (slot 1, 0x45DA60). Still the original code: the handler's helper
   0x452E80 (a boundary: also called from other subsystems). */
#ifndef S4R_CTHIEFROLE_HPP
#define S4R_CTHIEFROLE_HPP

#include "game/roles/SettlerRoleId.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/ISelectableSettlerRole.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/tasks/EntityTaskList.hpp"

/* CThiefRole.cpp */

namespace game {
namespace roles {
namespace settlers {

/* the thief's list (queue) is an EntityTaskList */

class CThiefRole final : public ISelectableSettlerRole {
public:
    CThiefRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CThiefRole(Created) { Construct(); }
    ~CThiefRole() override { DtorBody(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CThiefRole::Slot0Value());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CThiefRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CThiefRole::ResetQueue(settler);
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return this->CThiefRole::CreateTask(settler);
    } /* 5 */
    void VirtualStepTarget(game::simulation::ObjectBase *settler) override
    {
        this->CThiefRole::RandomWalk(settler);
    } /* 6 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CThiefRole::LogicUpdate(settler);
    } /* 7 */
    void VirtualWalkAdvance(game::simulation::ObjectBase *settler) override
    {
        this->CThiefRole::AdjustWalkValue(settler);
    } /* 8 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CThiefRole::QueueStep(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CThiefRole::LogicStep(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CThiefRole::Assign(reinterpret_cast<game::roles::RoleEvent *>(settler));
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CThiefRole::HandleEvent(settler, static_cast<game::roles::RoleEvent *>(event));
    } /* 14 */
    uint8_t VirtualRelease(game::simulation::ObjectBase *settler, int value) override
    {
        return this->CThiefRole::Release(settler, value);
    } /* 16 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CThiefRole::RoleId());
    } /* 18 */

    static uint32_t &GlobalSlot0Value() { return reinterpret_cast<uint32_t &>(::game::persistence::PersistentClassIds::thiefRole); } /* the role type id of slot 0 (the global of Slot0Value) */
    /* 0x45D900 (thiscall, one argument: the stream; ret 4; returns this): the loader constructor. The base load 0x452CC0, the
       byte +0x30 from the stream argument's stack slot (BUGS.md row 140), the list (sentinel and the entries read by the
       persistence registry), the version (1 only, else the settler exception), the carry +0x40 and the byte +0x0C.
       Not reproduced: the EH frame of the original (its handler only restores the chain). */
    CThiefRole &Load(io::stream::TextReader &stream);

    /* 0x45D7F0 (thiscall, no arguments; ret 0; returns this): the default constructor. ISelectableSettlerRole::Construct
       (0x452C70), the byte +0x30 (copied from an unwritten frame byte, BUGS.md row 138; stored as 0 here), the list
       sentinel of 0x20 bytes at +0x34, dword +0x38 = 0, the vtable 0x5C98C0, dword +0x3C = 0, byte +0x40 = 0. */
    CThiefRole *Construct();

    /* 0x45D860 (slot 18, thiscall, no arguments; ret 0): the role id of the thief (0x13) */
    int RoleId() const { return static_cast<int>(game::roles::SettlerRoleId::THIEF); }

    /* 0x45D870 (slot 0, thiscall, no arguments; ret 0): the dword at 0x62C03C (its meaning is not known) */
    uint32_t Slot0Value() const;

    /* 0x45D880 (slot 2, thiscall, one argument: the flags; ret 4): the scalar deleting destructor. The destructor
       0x45D8A0 (the list is freed) runs, then the object is freed when bit 1 of the flags is set. Returns this. */
    CThiefRole *ScalarDelete(unsigned flags);

    /* 0x45D8A0 (thiscall, no arguments; ret 0): the destructor body. The vptr becomes 0x5C98C0, every node of the queue is
       unlinked and freed (the count at +0x38 goes down by one per node), the sentinel is freed and the queue's sentinel and
       count are zeroed; then the base destructor body ISelectableSettlerRole::ResetBaseVtable (0x452CB0) runs. */
    void DtorBody();

    /* 0x45DB70 (slot 3, thiscall, one argument: the settler; ret 4): the queue reset. The settler's walk registration
       (0x526010), then, when the list has entries, the settler's mark word +0x48 = 0xFFFF and its queue ref +0x58 = the
       role's kind30 field; the cursor +0x5C becomes the first node, moved on by the role's queueSkipCount count; the counter and the
       role's entity (+0x0B) take the carry (nextWatchTick = 0, entity = carriedAmount). */
    void ResetQueue(game::simulation::ObjectBase *settler);

    /* 0x45DC90 (slot 6, thiscall, one argument: the settler; ret 4): the random walk of the stock. When the game tick has
       reached nextWatchTick, nextWatchTick = tick + 0x452FF0(settler); then the settler-role base step 0x458C10 runs. */
    void RandomWalk(game::simulation::ObjectBase *settler);

    /* 0x45DCC0 (slot 7, thiscall, one argument: the settler; ret 4): the logic update of the states 6, 21 and 22; the other
       states log the message (0x62C040) and copy the carry to byte +0x0B */
    void LogicUpdate(game::simulation::ObjectBase *settler);

    /* 0x45DE00 (slot 8, thiscall, one argument: the settler; ret 4): the settler's walk value (byte +0x24) for the states 22
       and 21; other states change nothing */
    void AdjustWalkValue(game::simulation::ObjectBase *settler);

    /* 0x45E660 (stdcall, two arguments: the settler, the packed position (x in the low word, y in the high word); ret 8):
       whether the owning player of the cell's TileRecord (the record index of the cell from 0x681DFC)
       equals the team table value (0x8076DC) at the settler's owner (byte +0x20 >> 4). Only the handler
       (slot 14) calls it. The settler's owner comes from the byte; the comparison is the original's (not checked further). */
    static bool CellOfOwnerTeam(game::simulation::ObjectBase *settler, game::map::MapPosition pos);

    /* 0x45E4F0 (thiscall, one argument: the settler; ret 4; returns bool): the carry walk check. Scans the 80 ring offsets
       (dx at 0x66E6EC + 4k, dy at 0x66E6ED + 4k, signed) around the settler's cell. A cell inside the map whose tile owner is
       the settler's player, or not an ally of it, holds a pile of the settler's kind (ObjectKind::Pile; with the same owner the
       pile's roleType must be 3) without ObjectFlags::Marked, and the pile has HasAvailable(1, HexDistance from the settler).
       That pile takes the settler's id (AddEntry(id, 1, 2)), the role's targetPos becomes the cell, and the result is true. */
    bool FindCarryCell(game::simulation::ObjectBase *settler);

    /* 0x45DC10 (slot 5, thiscall, one argument: the settler; ret 4): creates the thief task object of the settler's kind
       (0x5257F0 with (0, kind)) and calls its slot 2 with (-1, 0). Returns the object. */
    void *CreateTask(game::simulation::ObjectBase *settler);

    /* 0x45DBD0 (slot 11, thiscall, one argument: the event; ret 4): the event's sub-type to the role's word +0x12, the
       event flags 0x32000, the walk registration (0x526010), the target count and the flags of the carry cleared; the
       role's +0x1C takes the event's value at +0x18 */
    void Assign(game::roles::RoleEvent *ev);

    /* 0x45E160 (slot 9, thiscall, one argument: the settler; ret 4): the queue step. Advances the settler's queue cursor
       (+0x5C); at the end of the list the state is set to 0x11, otherwise the logic step runs */
    void QueueStep(game::simulation::ObjectBase *settler);

    /* 0x45DE70 (slot 10, thiscall, one argument: the settler; ret 4): the logic step, the switch on the role's state byte
       +4 (states 7, 10, 14, 17, 21, 22, 24; other states log the TakeJob message) */
    void LogicStep(game::simulation::ObjectBase *settler);

    /* 0x45DC40 (slot 16, thiscall, two arguments: the settler, the value; ret 8): the release: the cell mark of the carry
       (0x41B6F0, when the role's byte +0x40 is set; the byte is cleared), then the base release (0x459470). Returns false. */
    bool Release(game::simulation::ObjectBase *settler, int value);

    /* 0x45E190 (slot 14, thiscall, two arguments: the settler, the event; ret 8): the goal events of the thief. The jump
       table is on the event type (7, 9, 17, 24, 25); the other types are logged (UnknownEvent) */
    void HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);

    /* 0x45DA60 (slot 1, thiscall, one argument: the stream; ret 4): the debug dump. The base dump 0x452D30
       (ISelectableSettlerRole::Dump, called directly), then the carry byte +0x40, the queue's size, each queue entry's dump
       and the index of the owner's cursor (see the .cpp) */
    void Dump(io::stream::TextWriter &stream);

    /* the role's own fields (from +0x30) */
    game::tasks::EntityTaskList queue; /* +0x30: the role's task list */
    int      nextWatchTick;    /* +0x3C: 0 after the constructor and the assign; RandomWalk sets it to the tick plus WatchAreaInterval once
                                  the tick reaches it (the name is a guess from that use, the same as CSaboteurRole::nextWatchTick) */
    uint8_t  carriedAmount;    /* +0x40: the goods the thief carries: the amount that the release and the deposit put into a pile
                                  (the slot 15 result of the target object); the cell mark of the release is set while it is non-zero */
};

/* the class adds fields to ISettlerRole (which has fields), so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CThiefRole, queue) == 0x30, "queue");
static_assert(offsetof(CThiefRole, nextWatchTick) == 0x3C, "nextWatchTick");
static_assert(offsetof(CThiefRole, carriedAmount) == 0x40, "carriedAmount");
#pragma clang diagnostic pop

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CThiefRole *CC_THISCALL S4R_CThiefRole_Construct(game::roles::settlers::CThiefRole *self);
void *CC_THISCALL S4R_CThiefRole_Load(game::roles::settlers::CThiefRole *self, void *stream);
void CC_THISCALL S4R_CThiefRole_ResetQueue(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CThiefRole_RandomWalk(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CThiefRole_LogicUpdate(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CThiefRole_AdjustWalkValue(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler);
/* 0x45E660 is a stdcall free function (the thief's helper), not a member entry */
bool CC_STDCALL S4R_CThiefRole_CellOfOwnerTeam(game::simulation::ObjectBase *settler, uint32_t pos);
int CC_THISCALL S4R_CThiefRole_RoleId(game::roles::settlers::CThiefRole *self);
uint32_t CC_THISCALL S4R_CThiefRole_Slot0Value(game::roles::settlers::CThiefRole *self);
game::roles::settlers::CThiefRole *CC_THISCALL S4R_CThiefRole_ScalarDelete(game::roles::settlers::CThiefRole *self, unsigned flags);
void CC_THISCALL S4R_CThiefRole_DtorBody(game::roles::settlers::CThiefRole *self); /* 0x45D8A0 */
void *CC_THISCALL S4R_CThiefRole_CreateTask(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler);
bool CC_THISCALL S4R_CThiefRole_FindCarryCell(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler); /* 0x45E4F0 (ret 4) */
void CC_THISCALL S4R_CThiefRole_Assign(game::roles::settlers::CThiefRole *self, game::roles::RoleEvent *ev);
void CC_THISCALL S4R_CThiefRole_QueueStep(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CThiefRole_LogicStep(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler);
bool CC_THISCALL S4R_CThiefRole_Release(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler, int value);
void CC_THISCALL S4R_CThiefRole_HandleEvent(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);
void CC_THISCALL S4R_CThiefRole_Dump(game::roles::settlers::CThiefRole *self, void *stream); /* 0x45DA60, ret 4 */

#endif
