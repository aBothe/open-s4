/* game/roles/settlers/CDarkGardenerRole.hpp - the dark gardener settler role (RTTI CDarkGardenerRole, vtable 0x5C6A60, role id 0xE =
   DARK_GARDENER). Its queue struct is at +0x2C (the byte of ISettlerRole::byte2C), the list sentinel at +0x30, the count
   at +0x34. The role is constructed inline by the role factory at 0x456250 (the sentinel node, 0x20 bytes, is allocated
   there; the object size is not found yet).
   Rebuilt: the queue step (virtual slot 9, 0x446FD0), the queue reset (slot 3, 0x446BA0), the start of a job (slot 11,
   0x446C00), the task creation (slot 5, 0x446C50), the state switch (slot 7, 0x446C80) and the type id (slot 18, 0x446880). The release is the base release
   0x459470 (virtual slot 16 of this vtable, no own function).
   Also rebuilt: the logic step (slot 10, 0x446D80) and the goal handler (slot 14, 0x447020, HandleEvent).
   Also rebuilt: the debug dump (slot 1, 0x446A10).
   Still the original code: the slot 0 (0x446890), and the constructor and the destructor body 0x4467E0
   (the scalar deleting destructor, slot 2, 0x4468A0, is rebuilt). */
#ifndef S4R_CDARKGARDENERROLE_HPP
#define S4R_CDARKGARDENERROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/tasks/CEntityEvent.hpp"

/* CDarkGardenerRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CDarkGardenerRole final : public ISettlerRole {
public:
    CDarkGardenerRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CDarkGardenerRole(Created);                              /* the factory case DARK_GARDENER of CreateRole: the base constructor and an empty task list at +0x2C */
    ~CDarkGardenerRole() override { DestroyBody(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CDarkGardenerRole::ReturnGlobal6294DC());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CDarkGardenerRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CDarkGardenerRole::ResetQueue(settler);
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return this->CDarkGardenerRole::NewTask(settler);
    } /* 5 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CDarkGardenerRole::StateSwitch(settler);
    } /* 7 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CDarkGardenerRole::QueueStep(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CDarkGardenerRole::LogicUpdate(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CDarkGardenerRole::Start(settler);
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CDarkGardenerRole::HandleEvent(settler, static_cast<game::tasks::CEntityEvent *>(event));
    } /* 14 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CDarkGardenerRole::TypeId());
    } /* 18 */

    static int32_t &GlobalReturned() { return reinterpret_cast<int32_t &>(::game::persistence::PersistentClassIds::darkGardenerRole); } /* the value ReturnGlobal6294DC returns (guess: a role id) */
    /* 0x446890 (thiscall, no arguments; ret 0; virtual slot 0): returns the global at 0x006294DC (not named yet) */
    int32_t ReturnGlobal6294DC();

    /* 0x446FD0 (thiscall, one argument: the settler; ret 4). Virtual slot 9: the queue step (the same walk as the
       gardener's queue step, CGardenerRole::QueueStep) and the logic step. */
    void QueueStep(game::simulation::ObjectBase *settler);

    /* 0x447230 (thiscall, one argument: the settler; ret 4; returns a byte): the search for the next target cell near the settler
       (the candidates of the neighbour table from spiralBase, the cell probe 0x447190, the lowest metric). When one is found the
       target (targetX, targetY) is set, the cell marks are updated and ISettlerRole::SetTargetPos runs. Returns true when found. */
    bool FindTargetCell(game::simulation::ObjectBase *settler);

    /* 0x446BA0 (thiscall, one argument: the settler; ret 4). Virtual slot 3: starts the settler's queue at this role's
       struct (+0x2C) and skips the entries counted by the role's byte +0x0C. */
    void ResetQueue(game::simulation::ObjectBase *settler);

    /* 0x446C00 (thiscall, one argument: the settler; ret 4). Virtual slot 11: the settler's job reset (0x526010), the
       settler's flags |= 0x32000, the role's cell marks and counters cleared, the settler id into word +0x12. */
    void Start(game::simulation::ObjectBase *settler);

    /* 0x446C50 (thiscall, one argument: the settler; ret 4). Virtual slot 5: creates the task object (0x5257F0 with the
       settler's kind) and initialises it through its slot 2 with (-1, 0). Returns the task. */
    void *NewTask(game::simulation::ObjectBase *settler);

    /* 0x446880 (thiscall, no arguments; ret 0). Virtual slot 18: the role id of the dark gardener (0xE). */
    int TypeId();

    /* 0x4468A0 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. Runs
       DestroyBody; the object is freed only when bit 0 of the flags is set. */
    CDarkGardenerRole *ScalarDeleting(unsigned flags);

    /* 0x4467E0 (thiscall, no arguments; ret 0): the destructor body. Stores the vtable 0x5C6A60, clears the target cell mark
       (targetX, targetY) when set, frees the queue nodes (EntityTaskList::Erase at +0x2C) and the sentinel, zeroes the queue and
       stores the ISettlerRole vtable 0x5C67A8. The EH frame of the original (0x5B32A8) is not reproduced: it has no catch block. */
    void DestroyBody();

    /* 0x447190 (stdcall-like: x, y, flag; ret 0xC; ecx is not read, so static; returns al): the cell probe of the target search.
       The cell must be inside the map; with flag 0 its flag byte must lack 0x3F, with flag 1 it must have bit 0x20 and lack
       0x1F; the word of 0x681E08 must be 0 unless flag is set; the tile word of 0x6829A4 must be 0; and the byte +1 of the record
       of 0x6829A0 (4 bytes a cell) must have a high nibble other than 0x2 (the result). */
    static bool ProbeCell(int x, int y, bool flag);

    /* 0x446A10 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The base dump 0x458920 (ISettlerRole,
       not rebuilt, called by address) runs first; then ' ' 1 ' ', ' ' the queue count (+0x34, unsigned) ' ', the queue's tasks
       (each record's slot 1 with the stream, in list order), ' ' the index of the target's task in the queue (below the count,
       else 0) ' ', and ' ' the dwords +0x38, +0x3C, +0x40, +0x44, +0x48 and +0x4C (int) ' ' each. */
    void Dump(io::stream::TextWriter &stream);

    /* 0x4468C0 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor. ISettlerRole::Load (0x458710)
       first; then the byte +0x2C (ISettlerRole::byte2C, the queue struct) is the low byte of the stream argument (the stale slot
       of the original, the same as CGardenerRole::Load); the queue sentinel, the count +0x34 = 0; the vtable 0x5C6A60; the version
       (unsigned) must be 1, else the settler exception; the count (unsigned) of entries, each a CEntityTask pushed on the queue;
       queueSkipCount (16-bit, low byte); the ints +0x38, +0x3C, +0x40, +0x44, +0x48 and +0x4C. */
    CDarkGardenerRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x446C80 (thiscall, one argument: the settler; ret 4). Virtual slot 7: the state switch of the logic. State 6: the
       settler's step byte (+0x45) is cleared and BaseStep runs. State 0x1F: ReleaseStep. State 0x10: when the target (targetX,
       targetY) is set and the cell test 0x40E730 is true, 0x40E8D0 runs with it and the target is cleared after the walker call;
       then the manager at 0x64F0C0 (slot 3) gets the settler's position, then ReleaseStep. Other states log (0x4F69B0). */
    void StateSwitch(game::simulation::ObjectBase *settler);

    /* 0x446D80 (thiscall, one argument: the settler; ret 4; virtual slot 10): the logic step (states 7, 16, 17 and 31; the others log).
       State 7 walks the settler by the task step; 16 turns it to a free neighbour of the target; 17 registers a random delay; 31 counts
       the job steps and releases. */
    void LogicUpdate(game::simulation::ObjectBase *settler);

    /* 0x447020 (thiscall, two arguments: the settler, the event; ret 8; virtual slot 14): the goal handler. Event 0xD goes to the
       role's slot 32; event 0x11 clears the target mark and sets the target (GoalTable::Send); other events are logged unless the
       settler has EventHandled, then the settler is registered for one step. */
    void HandleEvent(game::simulation::ObjectBase *settler, game::tasks::CEntityEvent *ev);

    /* the target mark: when targetX is set, bit 5 of its cell flag is cleared; then targetX and targetY are -1 (used by the logic
       step and the handler) */
    void ClearTargetCell();

    /* the role's own fields from +0x30 (a nested struct keeps the class standard-layout for offsetof: the base already has
       data members). The queue struct the settler points to is at +0x2C (ISettlerRole::byte2C is its flag byte). */
    struct Fields {
        void   *queueList;  /* +0x30: the sentinel node of the list (node[0] = next, node[1] = prev) */
        int     queueCount; /* +0x34: the number of entries of the list */
        int     spiralOriginX;    /* +0x38: zeroed by Start; not identified */
        int     spiralOriginY;    /* +0x3C: zeroed by Start; not identified */
        int     targetX;    /* +0x40: -1 after Start; not identified */
        int     targetY;    /* +0x44: -1 after Start; not identified */
        int     roundCount;    /* +0x48: zeroed by Start; not identified */
        int     spiralBase;    /* +0x4C: zeroed by Start; not identified */
    };

    Fields fields;  /* at +0x30 */
};

static_assert(sizeof(CDarkGardenerRole::Fields) == 0x20, "the fields are 0x20 bytes: +0x30 to +0x50");
static_assert(offsetof(CDarkGardenerRole::Fields, queueList) == 0x00, "queueList at +0x30");
static_assert(offsetof(CDarkGardenerRole::Fields, queueCount) == 0x04, "queueCount at +0x34");
static_assert(offsetof(CDarkGardenerRole::Fields, spiralOriginX) == 0x08, "spiralOriginX at +0x38");
static_assert(offsetof(CDarkGardenerRole::Fields, spiralBase) == 0x1C, "spiralBase at +0x4C");

}
}
}

/* the hook entries (thiscall) */
void CC_THISCALL S4R_CDarkGardenerRole_QueueStep(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler);
uint8_t CC_THISCALL S4R_CDarkGardenerRole_FindTargetCell(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler); /* 0x447230, ret 4 */
void CC_THISCALL S4R_CDarkGardenerRole_ResetQueue(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CDarkGardenerRole_Start(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler);
void *CC_THISCALL S4R_CDarkGardenerRole_NewTask(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler);
int CC_THISCALL S4R_CDarkGardenerRole_TypeId(game::roles::settlers::CDarkGardenerRole *self);
int32_t CC_THISCALL S4R_CDarkGardenerRole_ReturnGlobal6294DC(game::roles::settlers::CDarkGardenerRole *self);
void CC_THISCALL S4R_CDarkGardenerRole_StateSwitch(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler); /* 0x446C80 */
void CC_THISCALL S4R_CDarkGardenerRole_LogicUpdate(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler); /* 0x446D80, ret 4 */
void CC_THISCALL S4R_CDarkGardenerRole_HandleEvent(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler, game::tasks::CEntityEvent *ev); /* 0x447020, ret 8 */
game::roles::settlers::CDarkGardenerRole *CC_THISCALL S4R_CDarkGardenerRole_ScalarDeleting(game::roles::settlers::CDarkGardenerRole *self, unsigned flags); /* 0x4468A0 */
void CC_THISCALL S4R_CDarkGardenerRole_Dump(game::roles::settlers::CDarkGardenerRole *self, void *stream); /* 0x446A10, ret 4 */
game::roles::settlers::CDarkGardenerRole *CC_THISCALL S4R_CDarkGardenerRole_ConstructForLoad(game::roles::settlers::CDarkGardenerRole *self, void *stream); /* 0x4468C0, ret 4 */

bool CC_STDCALL S4R_CDarkGardenerRole_ProbeCell(int x, int y, uint8_t flag);
void CC_THISCALL S4R_CDarkGardenerRole_DestroyBody(game::roles::settlers::CDarkGardenerRole *self);

#endif
