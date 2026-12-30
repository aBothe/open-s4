/* game/objects/MovingEntity.hpp - the moving-entity base of the animals (vtable 0x5CC494, the interface IMovingEntity in
   the RTTI); the constructor 0x479C50 (thiscall, one argument: the id). See s4.h. */
#ifndef S4R_MOVINGENTITY_HPP
#define S4R_MOVINGENTITY_HPP

#include "msvc6.h"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/map/Heading.hpp"
#include "game/EntityAction.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "msvc6_vector.h"

namespace game::simulation {

class MovingEntity : public ObjectBase {
public:
    /* The default leaves the fields as they are. The other two run Construct (0x479C50) and Read (0x479D70) as base
       constructors: the converted vehicle classes derive from them, so their vptr is stored after these have written the
       vtables of the binary. */
    MovingEntity() {}
    explicit MovingEntity(int id) { Construct(id); }
    explicit MovingEntity(io::stream::TextReader &stream) { Read(&stream); }

    /* 0x479C50 (thiscall, one argument: the id; the low byte goes to +0x34) */
    MovingEntity *Construct(int id);

    /* the virtual slots of IMovingEntity (the exe's vtable 0x5CC494) past ObjectBase's; 25 and 27 stay ObjectBase's */
    void DiscardEvents() override { ClearEvents(); }                                   /* 26: 0x471340 */
    virtual void AssignTaskList(game::tasks::EntityTaskList *list, int unused) { SetTaskList(list, unused); } /* 28: 0x479FB0 */

    /* the bodies and the destructor (MovingEntity_Slots.cpp); slot 1 is the object's Save */
    void Destruct();                                    /* 0x479CD0, the destructor body */
    MovingEntity *ScalarDeleting(unsigned flags);       /* 0x479CB0, slot 2 */
    void SetTaskList(game::tasks::EntityTaskList *list, int unused); /* 0x479FB0, slot 28 */
    void NoOp4d(int unused);                            /* 0x40D740, slot 27 (HandleEvent: the default takes the event and does nothing) */
    /* 0x479FD0 (thiscall, two arguments: pos, flags; ret 8): the goal of the walker at +0x54, through its virtual slot 2 */
    void WalkTo(int pos, int flags);
    /* 0x47A040 (thiscall, one argument; ret 4): the walker at +0x54 gets the argument through its virtual slot 6 (the walker's
       function is not documented; the name is a guess). Not checked for NULL, as in the original. */
    uint32_t WalkerSlot6(int arg);   /* the walker's eax: callers test al */
    /* 0x47A050 (thiscall, one argument; ret 4): the walker at +0x54 gets the argument through its virtual slot 5 (CellFlagClear,
       CWalking::CallCellFlagClear). The walker's eax is returned whole; the callers test al. Not checked for NULL, as in the original. */
    uint32_t WalkerSlot5(int arg);
    /* 0x479FF0 (thiscall, one argument: the amount; ret 4): the step still to go (stepRemaining, +0x45) is reduced by the amount.
       It becomes 0 when the amount is at least the value; otherwise value - amount, and for the value 0xFF one more than that.
       The name is a guess. */
    void ReduceStepRemaining(uint32_t amount);
    /* 0x454550 (thiscall, no arguments; ret 0): the goal check of the entity (the settlers and soldiers call it on the settler).
       0xFFFFFFFF when the flag OutOfAction (0x04000000) is set; 0x48 without a walker (+0x54); else the walker's virtual slot 3
       (CWalking::Walk) gets the position (+0x18), and its result goes to GoalValue (0x454590),
       whose whole eax is the answer. */
    uint32_t GoalCheck();
    /* 0x454590 (thiscall, one argument: the value of the goal check, its low nibble is the state; ret 4): 0xFFFFFFFF when the flag
       OutOfAction (0x04000000) is set; the argument itself when its state is 6 or more. Otherwise the cells of the state's step
       (the encoded deltas at 0x5F7FC8, the offsets at 0x681E1C / 0x681E20) are asked of the walker (virtual slots 5 and 6). When the
       step is free, the settler moves: the cell words, the heading (the state), the position, the registry (0x526060), the step
       remaining 0xFF and, for the object of type 1, 0x4019E0 on the cell. Otherwise the answer is the argument with 0x88 in its low
       byte (or the state's low nibble with 0xF0 kept, on the move). The result is returned whole (the callers read the low byte). */
    uint32_t GoalValue(uint32_t value);
    /* 0x479EC0 (thiscall, one argument: the stream; ret 4; slot 1 of the vtable, the object's Save): the moving record.
       The base record (0x470B10, not rebuilt) first, then ' ' 1 ' ', then the fields as ' ' value ' ': the heading (signed byte
       +0x44), the byte +0x45, the action (byte +0x46), the dword +0x4C, and whether the walker +0x54 is set; the walker's
       virtual slot 0 (CWalking::Dump) writes after the flag when it is set. */
    void Write(io::stream::TextWriter &stream);
    /* 0x470B10 (thiscall, one argument: the stream; ret 4): the base part of the moving record, written before Write's fields:
       ObjectBase::Save, then the frame, the byte +0x25, the words +0x26, +0x28, +0x2A, the dword +0x2C, the update slot +0x30,
       and the count and the elements of the events list (+0x34) */
    void WriteBase(io::stream::TextWriter &stream);
    /* 0x479D70 (thiscall, one argument: the stream; ret 4; returns this): the moving record, the reverse of Write (MovingEntity.cpp).
       The base record (IAnimatedEntity::LoadBase, 0x4709C0) first, then the vptr, taskList = NULL and the walker cleared; see the
       definition for the fields and the walker's assignment. The name is a guess after Write. */
    MovingEntity *Read(io::stream::TextReader *stream);

    uint8_t frame; /* +0x24: the animation frame of gfxJob (GetSettlerImage / GetAnimalImage) */
    uint8_t   byte25;     /* +0x25 */
    uint16_t gfxJob; /* +0x26: the graphics job the entity is drawn with */
    uint16_t  previousListId;     /* +0x28 */
    uint16_t  nextListId;     /* +0x2A */
    uint32_t  lastStepTick; /* +0x2C: the game tick of the entity's last step (walk, vehicle motion, animal sound); see the users */
    int       logicUpdateSlot; /* +0x30: the update list of CMapObjectMgr it is in, -1 for none */
    /* +0x34: the events waiting for the entity, a msvc6::Vector of 0x18-byte CEntityEvent records (alloc is the allocator byte:
       the constructor leaves the id's low byte there). ConvertEventIntoGoal hands them to slot 27 one by one. */
    msvc6::Vector<tasks::CEntityEvent> events;
    game::map::Heading heading; /* +0x44: where the entity faces (the cart unloads by it) */
    uint8_t stepRemaining; /* +0x45: the part of the step from the previous cell still to go, 0xFF to 0 */
    game::EntityAction action; /* +0x46: what it is doing */
    uint8_t   pad47;      /* +0x47 */
    uint16_t  word48;     /* +0x48: a settler's mark word: the walk-task start (ISettlerRole::StartWalkTasks) and the gardener and
                             thief queue resets set it to 0xFFFF (meaning not known) */
    uint8_t   pad4A[0x4C - 0x4A];
    int32_t   dword4C;   /* +0x4C: written by Write as the fourth field */
    uint8_t   walkerOwned; /* +0x50: 1 when the entity owns walker and deletes it when it is replaced (the auto_ptr owned flag) */
    uint8_t   pad51[0x54 - 0x51];
    game::movement::CWalking *walker; /* +0x54: the walker of the entity */
    tasks::EntityTaskList *taskList; /* +0x58: the list of its tasks (a role's or, for an animal, its own) */
    tasks::EntityTaskNode *task;     /* +0x5C: the task it is on; the record the roles and SetRecord read is task->task */

    /* 0x471340 (thiscall, no arguments; ret 0): virtual slot 26 of the vehicle vtables (CCart, CShip and the others share it). It
       empties the events vector (+0x38 begin, +0x3C end): every element gets the CEntityEvent vtable 0x5C2524 at its first dword,
       then the end is set to the begin. The name is a guess. */
    __attribute__((noinline)) void ClearEvents();
    /* vtable slot 26 (ClearEvents 0x471340): called directly; the vtable route is kept for S4REBUILD_SKIP of the wrapper */
    void CallClearEvents()
    {
        S4R_COUNT_WRAPPER(MovingEntity_ClearEvents);
        if (S4R_WRAPPER_VIRTUAL(MovingEntity_ClearEvents))
            DiscardEvents(); /* slot 26 */
        else
            ClearEvents();
    }
};

static_assert(offsetof(MovingEntity, frame) == 0x24, "frame");
static_assert(offsetof(MovingEntity, gfxJob) == 0x26, "gfxJob");
static_assert(offsetof(MovingEntity, lastStepTick) == 0x2C, "lastStepTick");
static_assert(offsetof(MovingEntity, logicUpdateSlot) == 0x30, "logicUpdateSlot");
static_assert(offsetof(MovingEntity, events) == 0x34, "events");
static_assert(offsetof(MovingEntity, events.first) == 0x38, "events.first");
static_assert(offsetof(MovingEntity, events.last) == 0x3C, "events.last");
static_assert(offsetof(MovingEntity, stepRemaining) == 0x45, "stepRemaining");
static_assert(offsetof(MovingEntity, action) == 0x46, "action");
static_assert(offsetof(MovingEntity, previousListId) == 0x28, "previousListId: the sector list's previous id");
static_assert(offsetof(MovingEntity, nextListId) == 0x2A, "nextListId: the sector list's next id");
static_assert(offsetof(MovingEntity, heading) == 0x44, "heading");
static_assert(offsetof(MovingEntity, word48) == 0x48, "word48");
static_assert(offsetof(MovingEntity, dword4C) == 0x4C, "dword4C");
static_assert(offsetof(MovingEntity, walkerOwned) == 0x50, "walkerOwned");
static_assert(offsetof(MovingEntity, walker) == 0x54, "walker");
static_assert(offsetof(MovingEntity, taskList) == 0x58, "taskList");
static_assert(offsetof(MovingEntity, task) == 0x5C, "task");

}

/* the hook entry (thiscall, one argument) */
game::simulation::MovingEntity *CC_THISCALL S4R_MovingEntity_Construct(game::simulation::MovingEntity *self, int id);
void CC_THISCALL S4R_MovingEntity_Destruct(game::simulation::MovingEntity *self);
game::simulation::MovingEntity *CC_THISCALL S4R_MovingEntity_ScalarDeleting(game::simulation::MovingEntity *self, unsigned flags);
void CC_THISCALL S4R_MovingEntity_SetTaskList(game::simulation::MovingEntity *self, game::tasks::EntityTaskList *list, int unused);
void CC_THISCALL S4R_MovingEntity_ClearEvents(game::simulation::MovingEntity *self);
void CC_THISCALL S4R_MovingEntity_NoOp4d(game::simulation::MovingEntity *self, int unused);
void CC_THISCALL S4R_MovingEntity_WalkTo(game::simulation::MovingEntity *self, int pos, int flags);
uint32_t CC_THISCALL S4R_MovingEntity_WalkerSlot6(game::simulation::MovingEntity *self, int arg);
uint32_t CC_THISCALL S4R_MovingEntity_WalkerSlot5(game::simulation::MovingEntity *self, int arg); /* 0x47A050 (ret 4) */
void CC_THISCALL S4R_MovingEntity_ReduceStepRemaining(game::simulation::MovingEntity *self, uint32_t amount);
void CC_THISCALL S4R_MovingEntity_Write(game::simulation::MovingEntity *self, io::stream::TextWriter *stream);
void CC_THISCALL S4R_MovingEntity_WriteBase(game::simulation::MovingEntity *self, io::stream::TextWriter *stream);
game::simulation::MovingEntity *CC_THISCALL S4R_MovingEntity_Read(game::simulation::MovingEntity *self, io::stream::TextReader *stream); /* 0x479D70 (ret 4) */
uint32_t CC_THISCALL S4R_MovingEntity_GoalCheck(game::simulation::MovingEntity *self); /* 0x454550 (ret 0) */
uint32_t CC_THISCALL S4R_MovingEntity_GoalValue(game::simulation::MovingEntity *self, uint32_t value); /* 0x454590 (ret 4) */

/* 0x46E230 (thiscall, one argument: the event (CEntityEvent: type +4, +8, +0xC, +0x10, +0x14); ret 4): the base event handler of the moving
   entities (CCart and CCatapult call it by address). Types 7, 0x11 (with +8 = 0xD), 0x18 and 0x19 have their own code; the others go to 0x46A8F0.
   The SEH frame of the original is not reproduced. */
void CC_THISCALL S4R_MovingEntity_HandleEvent46E230(void *self, void *event);

/* 0x47A030 (thiscall, no arguments; ret 0): sets the byte at +0x45 to 0xFF (see CAnimal.hpp) */
void CC_THISCALL S4R_MovingEntity_ClearByte45(game::simulation::MovingEntity *self);

#endif
