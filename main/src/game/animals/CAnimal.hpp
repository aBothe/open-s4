/* game/animals/CAnimal.hpp - the animal object (RTTI CAnimal, vtable 0x5C2F90), 0xAC bytes from the animal pool.
   Its base is the moving entity (game/objects/MovingEntity.hpp). Only the fields the constructor writes are named. */
#pragma once

#include "msvc6.h"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/animals/RingNode.hpp"

namespace game {
namespace animals {
struct AnimalKind;
}
namespace tasks {
class CEntityEvent;
}
}

namespace game {
namespace animals {

/* The virtual table 0x5C2F90 in its slot order. Slots 3, 6, 7 and 10 to 19 and 21 to 24 stay ObjectBase's; 25 to 32 are the
   animal's own. Slot 31 is pure in the original (_purecall); it has a body here, so that the hooks of the constructors can
   build a CAnimal in place. Only CLandAnimal objects are made. */
class CAnimal : public game::simulation::MovingEntity {
public:
    /* the kinds of the object table that are of this class (CObjectList::Get) */
    static constexpr bool AcceptsKind(game::simulation::ObjectKind kind) { return kind == game::simulation::ObjectKind::Animal; }

    /* 0x413310 (thiscall, four arguments: x, y, the kind's index, the object id) */
    CAnimal(int x, int y, int kind, int id);
    /* 0x413470 (thiscall, one stack argument: the stream; ret 4; returns this): the load constructor (the factory's stream case). The base
       MovingEntity::Read (0x479D70) first; its unwind action is MovingEntity::Destruct (0x479CD0). Then the ring list at +0x64 (the
       allocator byte, stored as 0; a sentinel of 0x20 bytes at +0x68; the count at +0x6C); its unwind action is the ring free (0x413DE0).
       Then the vptr 0x5C2F90 and the version: from 1 on, the bytes +0x74 to +0x79 (short reads), the int +0x84 and the int +0x7C; a version
       below 2 throws the invalid-map exception after those reads; from 2 on the short at +0x60 (sign-extended). */
    explicit CAnimal(io::stream::TextReader &stream);
    /* 2: 0x413410 (the body; the scalar deleting destructor is 0x4133F0): every node of the ring list is unlinked and freed
       (ringCount drops per node), the sentinel is freed, then MovingEntity::Destruct (0x479CD0) runs */
    ~CAnimal() override;

    void WriteSaveRecord(io::stream::TextWriter &stream) override { Dump(stream); }      /* 1: 0x4135C0 */
    void EntitySlot4() override { CallObjectUpdateAndGetFlags(); }               /* 4: 0x413D90 */
    game::simulation::DrawRecord *UpdateImage() override { return StepAndDraw(); } /* 5: 0x413710 */
    void ApplyDamage(int amount) override { NoOpSlot8(amount); }                 /* 8: 0x4133D0 */
    void EntitySlot9(int value) override { NoOpSlot9(value); }                   /* 9: 0x4133E0 */
    uint32_t ReceiveEvent(void *event) override;                                 /* 20: 0x471130 */
    void TickLogic() override { LogicUpdate(); }                                 /* 25: 0x4138E0 */
    void ReactToEvent(game::tasks::CEntityEvent *) override { SetFlagBit31(0); } /* 27: 0x413BB0 */
    virtual bool ReturnFalse();                                                  /* 29: 0x4133C0 */
    virtual void UpdateByState();                                                /* 30: 0x413780 (CAnimal_Update.cpp) */
    virtual void Lifecycle() { __builtin_trap(); }                               /* 31: CLandAnimal::Lifecycle (0x418570) */
    virtual void SetRecord(int flag);                                            /* 32: 0x413950 */
    void LogicUpdate();                                                          /* the body of slot 25 */

    /* 0x418910 (thiscall, one argument: the AnimalKind entry): the kind's flags, a walker (CWalkingNormal) for the
       animal, its cell entry, a random direction (0..5) and the virtual method of slot 32 */
    void SetKind(AnimalKind *kind);
    /* 0x4183D0 (thiscall, two stack arguments: the kind entry and the number of task nodes to skip; ret 8; void): kindEntry = entry,
       the walker is made as in SetKind (without the flags and the cell entry), Reregister (0x526010), then the task pointer is the
       list's first node (taskList->sentinel->next) moved on by the count. CAnimal_SetKindEntry.cpp. */
    void SetKindEntry(AnimalKind *entry, unsigned skip);
    /* 0x413BC0 (thiscall, one argument: a flag): the record pointer of the walker chain (+0x58 -> +4 -> *) changed:
       store it, call virtual slot 32 with the flag; the state goes to 0. Without a change: slot 32 with 1 when the flag is set */
    void SetPending(int flag);
    /* 0x413C60 (thiscall, one argument: a flag): the state 2 with the record pointer of the walker chain */
    void SetState2(int flag);
    /* 0x413CA0 (thiscall, one argument: a flag): the state 3 with the record pointer of the walker chain */
    void SetState3(int flag);
    /* 0x413CE0 (thiscall, no arguments): the state 4 with the record pointer of the walker chain, slot 32 with 1, and
       +0x46 = 10 */
    void SetState4();
    /* 0x413D10 (thiscall, no arguments): the state 5 (the speed byte +0x78 minus 1, or 0), the object manager (0x470C70) with 1 */
    void SetState5();
    /* 0x413C10 (thiscall, one argument: the flag): the state 1; the record chain is one step deeper than SetPending's */
    void SetState1(int flag);
    /* 0x413A50 (thiscall, one argument: the direction in the low four bits, a flag byte above; ret 4): the move of the animal
       one cell in that direction when the walker (+0x54) accepts the new cell; otherwise the flag byte gets 0x88 */
    void Move(unsigned arg);
    /* 0x413B20 (thiscall, one argument; ret 4): Move, then the object manager gets the byte +0x75 (or 1 for a flag >= 6) */
    void MoveTo(unsigned arg);
    /* 0x413B60 (thiscall, one argument; ret 4): SetState2(0), then MoveTo */
    void SetState2AndMoveTo(unsigned arg);
    /* 0x413B80 (thiscall, one argument; ret 4): SetPending(0), then the object manager with the argument */
    void SetPendingAndTask(int arg);
    /* 0x47A030 (MovingEntity): the byte +0x45 becomes 0xFF (used by Move) */
    void ClearByte45();
    /* 0x413D90 (thiscall, no arguments; ret 0): virtual slot 4. The object system's update (0x526040), then the flags (+0x14) */
    uint32_t CallObjectUpdateAndGetFlags();
    /* 0x413BB0 (thiscall, one argument, unused; ret 4): virtual slot 27. Bit 31 of the flags is set */
    void SetFlagBit31(int unused);
    /* 0x413710 (thiscall, no arguments): virtual slot 5. Runs UpdateByState, fills the record table (0x732C98), returns it */
    game::simulation::DrawRecord *StepAndDraw();
    /* the handlers of UpdateByState's jump table (guessed names): A (0x4137D3), B (0x41380A), and the sound at the end of B */
    void StepMoveByRemainder();
    void StepSoundRoll();
    void PlaySoundAtPosition(int sound);
    /* 0x4133D0 (thiscall, one argument, unused; ret 4): virtual slot 8. Does nothing. The name is a guess from the slot. */
    void NoOpSlot8(int unused);
    /* 0x4133E0 (thiscall, one argument, unused; ret 4): virtual slot 9. Does nothing. The name is a guess from the slot. */
    void NoOpSlot9(int unused);
    /* 0x4135C0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The moving record (MovingEntity::Write,
       0x479EC0) first, then 2, the bytes +0x74 to +0x79 (as int), the dword +0x84, the dword +0x7C and the word +0x60 (as short). */
    void Dump(io::stream::TextWriter &os);

    int       state;      /* +0x60: 0..5, the state of the animal (SetState1..5, Lifecycle) */
    uint8_t   pad64[4];
    RingNode *ring;       /* +0x68: the sentinel of the ring list (freed by the destructor) */
    int       ringCount;  /* +0x6C */
    void     *kindEntry;  /* +0x70: the AnimalKind of the animal (set by SetKind) */
    uint8_t   moveFlags;  /* +0x74: 0x48 (set by SetRecord); bit 3 stops the frame, the low nibble selects the move */
    uint8_t   byte75;     /* +0x75: 10 */
    uint8_t   taskType; /* +0x76: the task's type (the sub-state for the animation table) */
    uint8_t   duration; /* +0x77: the task's duration */
    uint8_t   frames; /* +0x78: the task's frame count */
    uint8_t   elapsedTicks; /* +0x79: the game ticks since the last UpdateByState (the clock minus the stored tick) */
    uint8_t   pad7A[2];
    int       stateTicks; /* +0x7C: 0; the counter of state 5 (+0xF per logic update, the animal leaves at 0x1C2) */
    int       soundHandle; /* +0x80: -1; the handle of the sound the animal plays */
    int       field84;    /* +0x84: read by the debug dump (CAnimal::Dump); the meaning is not known */
    int       scanCounter; /* +0x88: the scan counter of a runaway kind (Lifecycle) */
    int       searchCounter; /* +0x8C: counts the target moves; TargetSearch resets it past 8 */
    int       keptDirectionSteps; /* +0x90: the steps the kept direction is used (state 3), -1 when spent */
    int       cellTimeCount; /* +0x94: the time on a marked (or unmarked, type B) cell; the animal is removed past 0 */
    int       samePositionCount; /* +0x98: the ticks on the same position as the last tick; removed past LIFE_MAX_SAME */
    int       scanTarget; /* +0x9C: the encoded target that ScanPlayers found, or -1 */
    int       posCopy;    /* +0xA0: the position (set by SetKind) */
    int       keptDirection; /* +0xA4: -1; the direction kept in state 3 */
    int       lastPosition; /* +0xA8: 0; the position of the last tick */
};

static_assert(sizeof(CAnimal) == 0xAC, "animal size");
static_assert(offsetof(CAnimal, ring) == 0x68, "ring");
static_assert(offsetof(CAnimal, byte75) == 0x75, "byte75");
static_assert(offsetof(CAnimal, soundHandle) == 0x80, "soundHandle");
static_assert(offsetof(CAnimal, keptDirection) == 0xA4, "keptDirection");
static_assert(offsetof(CAnimal, moveFlags) == 0x74, "moveFlags");
static_assert(offsetof(CAnimal, frames) == 0x78, "frames");
static_assert(offsetof(CAnimal, field84) == 0x84, "field84");
static_assert(offsetof(CAnimal, state) == 0x60, "state");
static_assert(offsetof(CAnimal, stateTicks) == 0x7C, "stateTicks");
static_assert(offsetof(CAnimal, lastPosition) == 0xA8, "lastPosition");

/* 0x416D10 (cdecl, two arguments: the animal, the kind): the tasks of the kind are appended to the animal's ring
   (the list object at field58). The kinds 1..0x11 have their own job ids; the default case uses the animal's pointer
   as the job id (kept as in the original). */
void AddKindTasks(CAnimal *animal, int kind);

/* 0x586050 (thiscall, one argument: the index): the count of entries of the kind's table, read from the object
   at +0x77C of obj (the global object at 0xA32A1C is passed by the caller) */
uint32_t KindTableCount(void *obj, int index);

}
}

/* the hook entries */
game::animals::CAnimal *CC_THISCALL S4R_CAnimal_Construct(game::animals::CAnimal *self, int x, int y, int kind, int id);
uint32_t CC_THISCALL S4R_KindTableCount(void *obj, int index);
void CC_CDECL S4R_AddKindTasks(game::animals::CAnimal *animal, int kind);
void CC_THISCALL S4R_CAnimal_SetKind(game::animals::CAnimal *self, game::animals::AnimalKind *kind);
void CC_THISCALL S4R_CAnimal_SetKindEntry(game::animals::CAnimal *self, game::animals::AnimalKind *entry, unsigned skip); /* 0x4183D0 */
void CC_THISCALL S4R_CAnimal_SetRecord(game::animals::CAnimal *self, int flag);
void CC_THISCALL S4R_CAnimal_AppendTask(game::animals::CAnimal *self, const game::tasks::CEntityTask *task); /* 0x413D40 */
void CC_THISCALL S4R_CAnimal_SetPending(game::animals::CAnimal *self, int flag);
void CC_THISCALL S4R_CAnimal_SetState2(game::animals::CAnimal *self, int flag);
void CC_THISCALL S4R_CAnimal_SetState3(game::animals::CAnimal *self, int flag);
void CC_THISCALL S4R_CAnimal_SetState4(game::animals::CAnimal *self);
void CC_THISCALL S4R_CAnimal_SetState5(game::animals::CAnimal *self);
void CC_THISCALL S4R_CAnimal_SetState1(game::animals::CAnimal *self, int flag);
void CC_THISCALL S4R_CAnimal_Move(game::animals::CAnimal *self, unsigned arg);
void CC_THISCALL S4R_CAnimal_MoveTo(game::animals::CAnimal *self, unsigned arg);
void CC_THISCALL S4R_CAnimal_SetState2AndMoveTo(game::animals::CAnimal *self, unsigned arg);
void CC_THISCALL S4R_CAnimal_SetPendingAndTask(game::animals::CAnimal *self, int arg);
void CC_THISCALL S4R_MovingEntity_ClearByte45(game::simulation::MovingEntity *self);
uint32_t CC_THISCALL S4R_CAnimal_CallObjectUpdateAndGetFlags(game::animals::CAnimal *self);
void CC_THISCALL S4R_CAnimal_SetFlagBit31(game::animals::CAnimal *self, int unused);
uint8_t CC_THISCALL S4R_CAnimal_ReturnFalse(game::animals::CAnimal *self);
void CC_THISCALL S4R_CAnimal_NoOpSlot8(game::animals::CAnimal *self, int unused);
void CC_THISCALL S4R_CAnimal_NoOpSlot9(game::animals::CAnimal *self, int unused);
void CC_THISCALL S4R_CAnimal_Dump(game::animals::CAnimal *self, void *stream); /* 0x4135C0 */
game::simulation::DrawRecord *CC_THISCALL S4R_CAnimal_StepAndDraw(game::animals::CAnimal *self);
void CC_THISCALL S4R_CAnimal_LogicUpdate(game::animals::CAnimal *self);
void CC_THISCALL S4R_CAnimal_UpdateByState(game::animals::CAnimal *self);
void CC_THISCALL S4R_CAnimal_DtorBody(game::animals::CAnimal *self);
/* 0x413470 (thiscall, one stack argument: the stream; ret 4; returns this): the load constructor, see CAnimal::ConstructForLoad */
game::animals::CAnimal *CC_THISCALL S4R_CAnimal_ConstructForLoad(game::animals::CAnimal *self, void *stream);
game::animals::CAnimal *CC_THISCALL S4R_CAnimal_ScalarDeleting(game::animals::CAnimal *self, unsigned flags);

namespace game {
namespace animals {
/* the target search's direction generator (CLandAnimal_Search.cpp): the animal generator's LCG step, returns the seed >> 16 */
uint32_t AnimalNextRandom();
}
}
