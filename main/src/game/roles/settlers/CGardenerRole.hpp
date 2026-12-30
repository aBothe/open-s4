/* game/roles/settlers/CGardenerRole.hpp - the gardener settler role (RTTI CGardenerRole, vtable 0x5C72C8, role id 0xD = GARDENER).
   Object size 0x54 (the factory at 0x40AE80 allocates 0x54 bytes and calls the constructor 0x44B5B0; 0x44B730 is the stream constructor).
   Rebuilt: the queue step (virtual slot 9, 0x44BFF0), the queue reset (slot 3, 0x44BA10), the start of a job (slot 11,
   0x44BA70), the state switch (slot 7, 0x44BB70), the task creation (slot 5, 0x44BAC0), the release (slot 16, 0x44BAF0) and the type id (slot 18, 0x44B620).
   The stream constructor 0x44B730 (Load) is rebuilt too (the list and the entries via the shared helpers of ISettlerRole.hpp).
   Also rebuilt: the debug dump (slot 1, 0x44B880).
   Also rebuilt: the goal handler (slot 14, 0x44C040; the EH frame is not reproduced: none in that function) and the logic step
   (slot 10, 0x44BCD0; the EH frame of the original is not reproduced: it only guards the job object's allocation).
   Still the original code: the destructor body 0x44B660 (called by address by the scalar deleting destructor, slot 2, 0x44B640, which is rebuilt),
   the global name (slot 0, 0x44B630). */
#ifndef S4R_CGARDENERROLE_HPP
#define S4R_CGARDENERROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/ISelectableSettlerRole.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/tasks/EntityTaskList.hpp"

/* CGardenerRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CGardenerRole final : public ISelectableSettlerRole {
public:
    CGardenerRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CGardenerRole(Created) { Construct(); }
    ~CGardenerRole() override { DestroyBody(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CGardenerRole::ReturnGlobal6299FC());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CGardenerRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CGardenerRole::ResetQueue(settler);
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return this->CGardenerRole::NewTask(settler);
    } /* 5 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CGardenerRole::StateSwitch(settler);
    } /* 7 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CGardenerRole::QueueStep(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CGardenerRole::LogicUpdate(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CGardenerRole::Start(settler);
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CGardenerRole::HandleEvent(settler, static_cast<game::roles::RoleEvent *>(event));
    } /* 14 */
    uint8_t VirtualRelease(game::simulation::ObjectBase *settler, int value) override
    {
        return this->CGardenerRole::Release(settler, value);
    } /* 16 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CGardenerRole::TypeId());
    } /* 18 */

    static int32_t &GlobalReturned() { return reinterpret_cast<int32_t &>(::game::persistence::PersistentClassIds::gardenerRole); } /* the value ReturnGlobal6299FC returns (guess: a role id) */
    /* 0x44B630 (thiscall, no arguments; ret 0; virtual slot 0): returns the global at 0x006299FC (not named yet) */
    int32_t ReturnGlobal6299FC();

    /* 0x44B5B0 (thiscall, no arguments; ret 0; returns this): the constructor. ISelectableSettlerRole::Construct (0x452C70),
       the byte +0x30 from the frame (BUGS.md row 138; stored as 0 here), the queue sentinel of 0x20 bytes at +0x34, the
       dword +0x38 = 0, the vtable 0x5C72C8. */
    CGardenerRole *Construct();

    /* 0x44B730 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor. ISelectableSettlerRole::Load
       (0x452CC0) first; then the byte +0x30 from the stream argument's stack slot (BUGS.md row 140: the low byte of the stream
       pointer); the queue sentinel at +0x34; the count +0x38 = 0; the vtable 0x5C72C8; the version (unsigned) must be 1, else
       the settler exception; the count (unsigned) of the entries (each: ReadEntityObject, EntityTaskList::PushBack); the byte +0x0C
       (queueSkipCount, a 16-bit value); the ints +0x3C, +0x40, +0x44, +0x48, +0x4C, +0x50. The EH cleanup frame of the original
       (0x5B3413) is not rebuilt: it only frees a partly read queue when a read throws (see README). */
    CGardenerRole &Load(io::stream::TextReader &stream);

    /* 0x44BFF0 (thiscall, one argument: the settler; ret 4). Virtual slot 9: takes the next entry of the settler's queue
       (+0x5C) and runs the logic step (slot 10) with the settler. */
    void QueueStep(game::simulation::ObjectBase *settler);

    /* 0x44BA10 (thiscall, one argument: the settler; ret 4). Virtual slot 3: starts the settler's queue at the role's
       list (+0x30) and skips the entries counted by the role's byte +0x0C. */
    void ResetQueue(game::simulation::ObjectBase *settler);

    /* 0x44BA70 (thiscall, one argument: the settler; ret 4). Virtual slot 11: the settler gets this role's id (word +0x12),
       the flags 0x32000 and the cell mark cleared (cell -1), the target and the counters zeroed. */
    void Start(game::simulation::ObjectBase *settler);

    /* 0x44BAC0 (thiscall, one argument: the settler; ret 4). Virtual slot 5: creates the task object (0x5257F0 with the
       settler's kind, the object's slot 2 with (-1, 0)) and returns it. */
    void *NewTask(game::simulation::ObjectBase *settler);

    /* 0x44BAF0 (thiscall, two arguments: the settler, the value; ret 8). Virtual slot 16, the release: the cell mark of the
       target object (0x40FC10 for a deco object at rest), the target word cleared, then the base release 0x459470. */
    uint8_t Release(game::simulation::ObjectBase *settler, int value);

    /* 0x44B620 (thiscall, no arguments; ret 0). Virtual slot 18: the role id of the gardener (0xD). */
    int TypeId();

    /* 0x44BB70 (thiscall, one argument: the settler; ret 4). Virtual slot 7: the state switch of the logic. State 6: the
       settler's step byte (+0x45) is cleared and BaseStep runs. State 0x0D: when taskObjectId is set, its object gets slot 8 with 1
       (when the object exists), the cell marks (cellX, cellY) become -1 and the settler's cell loses bit 0x20; taskObjectId is
       zeroed; then ReleaseStep. State 0x10: the settler's cell loses bit 0x20, the cell marks become -1, the manager at
       0x64F0C0 gets slot 4 with (x, y, kind) and then ReleaseStep. State 0x1F: ReleaseStep. Other states log (0x4F69B0). */
    void StateSwitch(game::simulation::ObjectBase *settler);

    /* 0x44C040 (thiscall, two arguments: the settler, the event; ret 8). Virtual slot 14: the goal handler. The event's type
       selects the case (7, 13, 17, 24, 25; the others are the default, traced and registered for one logic step). */
    void HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);

    /* 0x44BCD0 (thiscall, one argument: the settler; ret 4; virtual slot 10): the logic step. WalkCheck (0x452F40) first, then
       SetCursor (0x459020); the state (+4, minus 7) selects the case: 7 and 10 walk to the next position, 13 the funghi, 16 the
       wait, 17 a random goal, 24 the object's slot 32, 31 the step count; the others trace "TakeJob unknown task". */
    void LogicUpdate(game::simulation::ObjectBase *settler);

    /* 0x44C470 (stdcall-like: four stack arguments x, y, searchType, flag; ret 0x10; ecx is not read, so static; returns al):
       the cell test of the searches. searchType 0 looks at the cell (x + 1, y - 1) for a deco object of kind 0x20 with flag
       0x02000000 and a type of 0xD4 to 0xD6 whose byte +0x44 is set; searchType 1 looks at the cell's word of 0x681E08 and bit 4
       of the cell flags; any other type traces and returns 0. */
    static bool TestCell(int x, int y, int searchType, bool flag);

    /* 0x44C5A0 (thiscall, two arguments: the settler, the search type; ret 8; returns al): the search of the best cell of the
       window of the spiral table (spiralBase to spiralBase + 0x30), the sector key of the settler's cell. The EH-free body is the
       original's; see the .cpp. */
    bool SearchCell(game::simulation::ObjectBase *settler, int searchType);

    /* 0x44B660 (thiscall, no arguments; ret 0): the destructor body. Stores the vtable, unregisters the kind object (0x526040),
       clears the cell mark, frees the queue (0x5AFEF6), then the base destructor body ResetBaseVtable (0x452CB0). The EH frame
       of the original (0x5B33F3) is not reproduced: it has no catch block. */
    void DestroyBody();

    /* 0x44B640 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. Runs
       DestroyBody; the object is freed only when bit 0 of the flags is set. */
    CGardenerRole *ScalarDeleting(unsigned flags);

    /* 0x44B880 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. ISelectableSettlerRole::Dump (0x452D30,
       rebuilt) runs first; then ' ' 1 ' ', ' ' the queue count (+0x38, unsigned) ' ', the queue's tasks (each record's slot 1 with
       the stream, in list order), ' ' the index of the target's task in the queue (below the count, else 0) ' ', and ' ' the ints
       +0x3C, +0x40, +0x44, +0x48, +0x4C and +0x50 ' ' each. */
    void Dump(io::stream::TextWriter &stream);

    /* the role's own fields, from +0x30 (the base class ends there). A nested struct keeps the class standard-layout
       for offsetof: the base already has data members. */
    struct Fields {
        /* the queue of the role: a list of the settler's walk (the settler's +0x58 points to this struct, its +0x5C is the
           current node) */
        game::tasks::EntityTaskList queue; /* +0x30: the role's task list */
        int     targetX;    /* +0x3C: the target cell x (set by the handler, zeroed by Start) */
        int     targetY;    /* +0x40: the target cell y (set by the handler, zeroed by Start) */
        int     cellX;      /* +0x44: the cell mark x (-1 = none); the release clears its bit (ROLE_CELL_BIT_RELEASE) */
        int     cellY;      /* +0x48: the cell mark y (-1 = none) */
        int     roundCount;    /* +0x4C: a counter of the logic step (zeroed by Start; the logic is original) */
        int     spiralBase;    /* +0x50: an accumulator of the logic step, +0x30 per step (zeroed by Start) */
    };

    Fields fields;  /* at +0x30 (ISettlerRole is 0x30 bytes) */
};

static_assert(sizeof(CGardenerRole::Fields) == 0x24, "the fields are 0x24 bytes: +0x30 to +0x54");
static_assert(offsetof(CGardenerRole::Fields, queue) == 0x00, "queue at +0x30");
static_assert(offsetof(CGardenerRole::Fields, targetX) == 0x0C, "targetX at +0x3C");
static_assert(offsetof(CGardenerRole::Fields, targetY) == 0x10, "targetY at +0x40");
static_assert(offsetof(CGardenerRole::Fields, cellX) == 0x14, "cellX at +0x44");
static_assert(offsetof(CGardenerRole::Fields, cellY) == 0x18, "cellY at +0x48");
static_assert(offsetof(CGardenerRole::Fields, roundCount) == 0x1C, "roundCount at +0x4C");
static_assert(offsetof(CGardenerRole::Fields, spiralBase) == 0x20, "spiralBase at +0x50");
static_assert(sizeof(CGardenerRole) == 0x54, "the gardener object is 0x54 bytes (0x40AE80)");

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CGardenerRole *CC_THISCALL S4R_CGardenerRole_Construct(game::roles::settlers::CGardenerRole *self);
void *CC_THISCALL S4R_CGardenerRole_Load(game::roles::settlers::CGardenerRole *self, void *stream);
void CC_THISCALL S4R_CGardenerRole_QueueStep(game::roles::settlers::CGardenerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CGardenerRole_ResetQueue(game::roles::settlers::CGardenerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CGardenerRole_Start(game::roles::settlers::CGardenerRole *self, game::simulation::ObjectBase *settler);
void *CC_THISCALL S4R_CGardenerRole_NewTask(game::roles::settlers::CGardenerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CGardenerRole_Release(game::roles::settlers::CGardenerRole *self, game::simulation::ObjectBase *settler, int value);
int CC_THISCALL S4R_CGardenerRole_TypeId(game::roles::settlers::CGardenerRole *self);
void CC_THISCALL S4R_CGardenerRole_StateSwitch(game::roles::settlers::CGardenerRole *self, game::simulation::ObjectBase *settler); /* 0x44BB70 */
void CC_THISCALL S4R_CGardenerRole_HandleEvent(game::roles::settlers::CGardenerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev); /* 0x44C040, ret 8 */
int32_t CC_THISCALL S4R_CGardenerRole_ReturnGlobal6299FC(game::roles::settlers::CGardenerRole *self);
game::roles::settlers::CGardenerRole *CC_THISCALL S4R_CGardenerRole_ScalarDeleting(game::roles::settlers::CGardenerRole *self, unsigned flags); /* 0x44B640 */
void CC_THISCALL S4R_CGardenerRole_Dump(game::roles::settlers::CGardenerRole *self, void *stream); /* 0x44B880, ret 4 */
void CC_THISCALL S4R_CGardenerRole_LogicUpdate(game::roles::settlers::CGardenerRole *self, game::simulation::ObjectBase *settler); /* 0x44BCD0, ret 4 */
bool CC_THISCALL S4R_CGardenerRole_SearchCell(game::roles::settlers::CGardenerRole *self, game::simulation::ObjectBase *settler, int searchType); /* 0x44C5A0, ret 8 */
void CC_THISCALL S4R_CGardenerRole_DestroyBody(game::roles::settlers::CGardenerRole *self); /* 0x44B660, ret 0 */

bool CC_STDCALL S4R_CGardenerRole_TestCell(int x, int y, int searchType, uint8_t flag);

#endif
