/* game/animals/CAnimal.hpp - the animal object (RTTI CAnimal, vtable 0x5C2F90), 0xAC bytes from the animal pool.
   Its base is the moving entity (game/objects/MovingEntity.hpp). Only the fields the constructor writes are named; see s4.h. */
#ifndef S4R_CANIMAL_HPP
#define S4R_CANIMAL_HPP

#include "msvc6.h"
#include "game/objects/MovingEntity.hpp"

namespace game {
namespace animals {
struct AnimalKind;
}
}

namespace game {
namespace animals {

/* a node of the animal's ring list (0x20 bytes from the pool-less allocator; the first two dwords link it) */
struct RingNode {
    RingNode *next;   /* +0x00 */
    RingNode *prev;   /* +0x04 */
    uint8_t   pad[0x20 - 8];
};

class CAnimal : public game::simulation::MovingEntity {
public:
    /* 0x413310 (thiscall, four arguments: x, y, the kind's index, the object id) */
    CAnimal *Construct(int x, int y, int kind, int id);
    /* 0x418910 (thiscall, one argument: the AnimalKind entry): the kind's flags, a walker (CWalkingNormal) for the
       animal, its cell entry, a random direction (0..5) and the virtual method of slot 32 */
    void SetKind(AnimalKind *kind);
    /* 0x413950 (thiscall, one argument: a flag; virtual slot 32 of the animal classes): loads the animation record of
       the object's current record pointer (+0x5C, its byte 8) into the fields, sets the state 0x48, and calls the
       object manager (0x470C70) for the flag */
    void SetRecord(int flag);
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
    uint32_t FillRecord();
    /* 0x4138E0 (thiscall, no arguments; ret 0): virtual slot 25. The counter of state 5, or the move of the walker's answer */
    void UpdateCounterOrMove();
    /* 0x413780 (thiscall, no arguments; ret 0): virtual slot 30. The sound and sub-state update (CAnimal_Update.cpp) */
    void UpdateByState();
    /* the handlers of UpdateByState's jump table (guessed names): A (0x4137D3), B (0x41380A), and the sound at the end of B */
    void StepMoveByRemainder();
    void StepSoundRoll();
    void PlaySoundAtPosition(int sound);
    /* 0x4133C0 (thiscall, no arguments; ret 0): virtual slot 29. Always false */
    bool ReturnFalse();

    void     *field58;    /* +0x58: this + 0x64 (set by the land animal constructor) */
    int       field5C;    /* +0x5C */
    int       field60;    /* +0x60: 0 */
    uint8_t   pad64[4];
    RingNode *ring;       /* +0x68: the sentinel of the ring list (the nodes are freed by the land animal) */
    int       ringCount;  /* +0x6C */
    void     *kindEntry;  /* +0x70: the AnimalKind of the animal (set by SetKind) */
    uint8_t   byte74;     /* +0x74: 0x48 (set by SetRecord) */
    uint8_t   byte75;     /* +0x75: 10 */
    uint8_t   byte76;     /* +0x76: the record's byte 4 (the sub-state for the animation table) */
    uint8_t   byte77;     /* +0x77: the record's byte 7 */
    uint8_t   byte78;     /* +0x78: the record's byte 8 */
    uint8_t   byte79;     /* +0x79: the generator's byte +0x20 minus byte2C (UpdateByState) */
    uint8_t   pad7A[2];
    int       field7C;    /* +0x7C: 0 */
    int       field80;    /* +0x80: -1 */
    uint8_t   pad84[4];
    int       field88;    /* +0x88 */
    int       field8C;    /* +0x8C */
    int       field90;    /* +0x90 */
    int       field94;    /* +0x94 */
    int       field98;    /* +0x98 */
    int       field9C;    /* +0x9C */
    int       posCopy;    /* +0xA0: the position (set by SetKind) */
    int       fieldA4;    /* +0xA4: -1 (set by the land animal constructor) */
    int       fieldA8;    /* +0xA8: 0 (set by the land animal constructor) */
};

static_assert(sizeof(CAnimal) == 0xAC, "animal size");
static_assert(offsetof(CAnimal, ring) == 0x68, "ring");
static_assert(offsetof(CAnimal, byte75) == 0x75, "byte75");
static_assert(offsetof(CAnimal, field80) == 0x80, "field80");
static_assert(offsetof(CAnimal, fieldA4) == 0xA4, "fieldA4");
static_assert(offsetof(CAnimal, byte74) == 0x74, "byte74");
static_assert(offsetof(CAnimal, byte78) == 0x78, "byte78");

/* a task of the animal (RTTI CEntityTask, vtable 0x5C3018): the payload of a ring node, from node+8. Its fields are
   those of the record the registration builds (0x416D10). */
struct EntityTask {
    void     *vtbl;     /* +0x00 */
    uint8_t   type;     /* +0x04: 0x11, 0x10, 6 or 0x1B */
    uint8_t   a5;       /* +0x05: 0 */
    uint8_t   a6;       /* +0x06: 0xFF */
    uint8_t   a7;       /* +0x07: 0xFF */
    uint8_t   value;    /* +0x08: the graphics job count of the id (0x586120), 1 for the first task */
    uint8_t   a9;       /* +0x09: 0 */
    uint16_t  w0A;      /* +0x0A: 0 */
    uint16_t  w0C;      /* +0x0C: 0 */
    uint16_t  id;       /* +0x0E: the kind or the job id */
    uint16_t  w10;      /* +0x10: 0 */
    uint16_t  w12;      /* +0x12: 0 */
    uint8_t   b14;      /* +0x14: 1 */
    uint8_t   b15;      /* +0x15: 1 */
};

static_assert(offsetof(EntityTask, type) == 0x04, "type");
static_assert(offsetof(EntityTask, value) == 0x08, "value");
static_assert(offsetof(EntityTask, id) == 0x0E, "id");
static_assert(sizeof(EntityTask) == 0x18, "task size");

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
void CC_THISCALL S4R_CAnimal_SetRecord(game::animals::CAnimal *self, int flag);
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
uint32_t CC_THISCALL S4R_CAnimal_FillRecord(game::animals::CAnimal *self);
void CC_THISCALL S4R_CAnimal_UpdateCounterOrMove(game::animals::CAnimal *self);
void CC_THISCALL S4R_CAnimal_UpdateByState(game::animals::CAnimal *self);
/* 0x413E30 (cdecl, the destination and the source of an EntityTask): game/animals/EntityTask.cpp */
void CC_CDECL S4R_EntityTask_Copy(void *dst, const void *src);

namespace game {
namespace animals {
/* the target search's direction generator (CLandAnimal_Search.cpp): the animal generator's LCG step, returns the seed >> 16 */
uint32_t AnimalNextRandom();
}
}

#endif
