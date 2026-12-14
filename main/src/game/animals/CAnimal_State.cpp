/**
 * @file CAnimal_State.cpp
 * @brief CAnimal::SetRecord (0x413950, virtual slot 32 of the animal classes: loads the animation record, the sub-state for the object manager), SetPending (0x413BC0), SetState2 (0x413C60), SetState3 (0x413CA0), SetState4 (0x413CE0), SetState5 (0x413D10): the state setters, each reading the record through the chain at +0x58
 * @details
 *   Boundary: the object manager's 0x470C70 (called by SetRecord and SetState5). Checked: `checkrets.py` 0 mismatches of 869 hooks; the hunt test map (`seedrun.ps1 -Mission hunt -Skip` the six): 62 of 62 trace lines identical; with the rebuilt setters the calls were: SetRecord 146, SetState2 47, SetPending 69, SetState3 2, SetState4 1, SetState5 1 (temporary logs, removed).
 */

/*
 * game/animals/CAnimal_State.cpp - the animation states of the animals: CAnimal::SetRecord (0x413950, virtual slot 32 of
 * the animal classes), SetPending (0x413BC0), SetState2 (0x413C60), SetState3 (0x413CA0), SetState4 (0x413CE0) and
 * SetState5 (0x413D10). Each reads its animation record through the chain this->field58 -> +4 -> ... (the walker chain)
 * and calls the virtual slot 32 with its flag. SetRecord and SetState5 call the object manager (0x470C70, not rebuilt:
 * the object system's function).
 */
#include "s4.h"
#include "game/animals/CAnimal.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/EntityAction.hpp"

namespace game {
namespace animals {

/* the object manager's sub-state function (thiscall, one argument; the object system's, not rebuilt) */
#define OBJECT_SUBSTATE(self, value) S4R_ObjectBase_SetTaskByManager(reinterpret_cast<game::simulation::ObjectBase *>(self), (value)) /* 0x470C70 */

/* CAnimal::SetRecord (0x413950) is virtual slot 32 of the animal vtables (0x5C2F90 and CLandAnimal 0x5C3558 agree),
   so the calls below are direct calls of the member */

/* the case of SetRecord by the sub-state byte (byte76 - 6, 0..21) */
static const uint8_t kSubStateCase[22] = {0, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 1, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2};

/* 0x413950 (thiscall, one argument: the flag). The record at +0x5C (its byte 4..8, its byte 6 to +0x44 when it is not
   negative, its word at 0x0E to the gfxJob) is loaded into the fields; the sub-state byte goes to the object manager
   by a table (case 0: the byte 8; case 2: the byte 8 minus 1, or 1; cases 1 and 3, and out of the table: 1). */
void CAnimal::SetRecord(int flag)
{
    uint8_t *rec = (uint8_t *)(uintptr_t)field5C + 8;
    if ((int8_t)rec[6] >= 0)
        heading = static_cast<game::Heading>(rec[6]);
    uint32_t f14 = (uint32_t)field14;
    if (rec[0x14] != 0)
        f14 |= 0x100u;
    else
        f14 &= ~0x100u;
    field14 = (int)f14;
    byte76 = rec[4];
    byte77 = rec[7];
    byte78 = rec[8];
    stepRemaining = 0;
    frame = 0;
    gfxJob = *(uint16_t *)(rec + 0x0E);
    byte74 = 0x48;
    action = game::EntityAction::None;
    if (flag == 0)
        return;

    uint32_t idx = (uint32_t)byte76 - 6;
    if (idx > 0x15) {
        OBJECT_SUBSTATE(this, 1);
        return;
    }
    switch (kSubStateCase[idx]) {
    case 0:
        OBJECT_SUBSTATE(this, (int)byte78);
        break;
    case 2: {
        uint32_t v = byte78;
        OBJECT_SUBSTATE(this, v <= 1 ? 1 : (int)(v - 1));
        break;
    }
    default:
        OBJECT_SUBSTATE(this, 1);
        break;
    }
}

/* 0x413BC0 (thiscall, one argument: the flag). The record of the chain (A = field58, B = [A+4], value = [B]) is taken;
   when it differs from the current record (field5C) it is stored and slot 32 gets the flag. Otherwise slot 32 gets 1
   when the flag's low byte is set. The state (field60) becomes 0. */
void CAnimal::SetPending(int flag)
{
    void *a = field58;
    void *b = *(void **)((uint8_t *)a + 4);
    uint32_t value = *(uint32_t *)b;
    if ((uint32_t)field5C != value) {
        field5C = (int)value;
        SetRecord(flag);
    } else if ((uint8_t)flag != 0) {
        SetRecord(1);
    }
    field60 = 0;
}

/* 0x413C10 (thiscall, one argument: the flag). The record of the chain (A, B = [A+4], C = [B], value = [C]) is stored when
   it differs and slot 32 gets the flag; otherwise slot 32 gets 1 when the flag's low byte is set. The state is 1. */
void CAnimal::SetState1(int flag)
{
    void *a = field58;
    void *b = *(void **)((uint8_t *)a + 4);
    void *c = *(void **)b;
    uint32_t value = *(uint32_t *)c;
    if ((uint32_t)field5C != value) {
        field5C = (int)value;
        SetRecord(flag);
    } else if ((uint8_t)flag != 0) {
        SetRecord(1);
    }
    field60 = 1;
}

/* 0x413C60 (thiscall, one argument: the flag). The record of the chain (A, B = [A+4], C = [B], D = [C], value = [D]),
   stored when it differs; slot 32 gets the flag; the state is 2. */
void CAnimal::SetState2(int flag)
{
    void *a = field58;
    void *b = *(void **)((uint8_t *)a + 4);
    void *c = *(void **)b;
    void *d = *(void **)c;
    uint32_t value = *(uint32_t *)d;
    if ((uint32_t)field5C != value)
        field5C = (int)value;
    SetRecord(flag);
    field60 = 2;
}

/* 0x413CA0 (thiscall, one argument: the flag). As SetState2, one more step of the chain (value = [E], E = [D]); the
   state is 3. */
void CAnimal::SetState3(int flag)
{
    void *a = field58;
    void *b = *(void **)((uint8_t *)a + 4);
    void *c = *(void **)b;
    void *d = *(void **)c;
    void *e = *(void **)d;
    uint32_t value = *(uint32_t *)e;
    if ((uint32_t)field5C != value)
        field5C = (int)value;
    SetRecord(flag);
    field60 = 3;
}

/* 0x413CE0 (thiscall, no arguments). The chain goes one step further (value = [F], F = [E]); the record is stored
   unconditionally; the state is 4; slot 32 gets 1; the byte +0x46 becomes 10. */
void CAnimal::SetState4()
{
    void *a = field58;
    void *b = *(void **)((uint8_t *)a + 4);
    void *c = *(void **)b;
    void *d = *(void **)c;
    void *e = *(void **)d;
    void *f = *(void **)e;
    uint32_t value = *(uint32_t *)f;
    field5C = (int)value;
    field60 = 4;
    SetRecord(1);
    action = game::EntityAction::InPlace;
}

/* 0x413D10 (thiscall, no arguments): the state 5. The speed byte +0x78 gives the sub-state (its value minus 1, or 0 when
   it is 0), which goes to the object manager with 1; the state is 5 and the field +0x7C is 0. */
void CAnimal::SetState5()
{
    uint8_t al = byte78;
    frame = (uint8_t)(al == 0 ? 0 : (uint32_t)al - 1);
    field60 = 5;
    field7C = 0;
    OBJECT_SUBSTATE(this, 1);
}

}
}

/* the hook entries (thiscall) */
void CC_THISCALL S4R_CAnimal_SetRecord(game::animals::CAnimal *self, int flag) { self->SetRecord(flag); }
void CC_THISCALL S4R_CAnimal_SetPending(game::animals::CAnimal *self, int flag) { self->SetPending(flag); }
void CC_THISCALL S4R_CAnimal_SetState2(game::animals::CAnimal *self, int flag) { self->SetState2(flag); }
void CC_THISCALL S4R_CAnimal_SetState3(game::animals::CAnimal *self, int flag) { self->SetState3(flag); }
void CC_THISCALL S4R_CAnimal_SetState4(game::animals::CAnimal *self) { self->SetState4(); }
void CC_THISCALL S4R_CAnimal_SetState5(game::animals::CAnimal *self) { self->SetState5(); }
void CC_THISCALL S4R_CAnimal_SetState1(game::animals::CAnimal *self, int flag) { self->SetState1(flag); }
