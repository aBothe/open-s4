/*
 * game/animals/CAnimal_Update.cpp - three virtual slots of the land animal (vtable 0x5C3558) that update the animal's
 * sound and its record: slot 5 (0x413710, FillRecord), slot 25 (0x4138E0, UpdateCounterOrMove) and slot 30 (0x413780,
 * UpdateByState, with the handlers of its jump table at 0x4138B4). Names of the handlers are guesses from what they do.
 * Not rebuilt (other subsystems): 0x470CD0 (object base check, ret 0), 0x479FF0 (move/speed of the entity, ret 4),
 * 0x4F4B00 (sound is playing, ret 4), 0x4F35F0 (play a sound, ret 0x10), 0x5866B0 (record table, ret 0x10),
 * the view object's cell test (vtable slot 8 of 0x66063C), the generator object (0xA32A04, byte +0x20 and dword +0x20).
 */
#include "s4.h"
#include "game/animals/CAnimal.hpp"
#include "game/animals/AnimalKind.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "resources/CGfxManager.hpp"
#include "resources/CSoundManager.hpp"

namespace game {
namespace animals {

#define UPD_RNG          GAME_VAR(uint8_t *, 0x00A32A04)   /* the generator object: byte +0x20, dword +0x20 */
#define UPD_SOUND_OBJ    GAME_VAR(void *, 0x00A32A20)      /* the sound object (not rebuilt) */
#define UPD_RECORD_OBJ   GAME_VAR(void *, 0x00A32A1C)      /* the record object (not rebuilt) */
#define UPD_VIEW_OBJ     GAME_VAR(void *, 0x0066063C)      /* the view object: slot 8 tests a cell (not rebuilt) */
#define UPD_RECORD_TABLE 0x00732C98                         /* the record table passed to 0x5866B0 */
#define UPD_RECORD_BYTE44 GAME_VAR(uint8_t, 0x00732F65)     /* the record's copies of the animal fields */
#define UPD_RECORD_BYTE45 GAME_VAR(uint8_t, 0x00732F64)
#define UPD_RECORD_BYTE0A GAME_VAR(uint8_t, 0x00732F60)
#define UPD_RECORD_FLAG   GAME_VAR(uint8_t, 0x00732F62)

/* the case of UpdateByState for each sub-state byte (taskType - 6, 0..21): 0 = StepMoveByRemainder, 1 = StepSoundRoll,
   2 = frame = 0, 3 = nothing (the jump table at 0x4138B4) */
static const uint8_t kUpdateCase[22] = {0, 3, 3, 3, 3, 3, 3, 3, 3, 3, 1, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 1};

/* the object base check (0x470CD0, thiscall, no arguments; ret 0; not rebuilt) */
#define UPD_BASE_CHECK(self)   (((uint8_t (CC_THISCALL *)(void *))0x00470CD0)((self)))
/* the entity's move/speed (0x479FF0, thiscall, one argument; ret 4; not rebuilt) */
#define UPD_ENTITY_SPEED(self, v) (((void (CC_THISCALL *)(void *, int))0x00479FF0)((self), (v)))
/* the sound is playing (0x4F4B00, thiscall with the sound object, one argument; ret 4; not rebuilt) */
#define UPD_SOUND_BUSY(obj, handle) S4R_CSoundManager_IsRunning(static_cast<resources::CSoundManager *>(obj), (handle)) /* 0x4F4B00 */
/* play a sound (0x4F35F0, thiscall with the sound object, four arguments; ret 0x10) */
#define UPD_SOUND_PLAY(obj, sound, x, y) S4R_CSoundManager_PlaySoundFXAt(static_cast<resources::CSoundManager *>(obj), (sound), (x), (y), 0) /* 0x4F35F0 */
/* the record table update (0x5866B0, thiscall with the record object, four arguments; ret 0x10) */
#define UPD_RECORD_UPDATE(obj, table, w, b44, b24) S4R_GfxGetAnimalImage(static_cast<resources::CGfxManager *>(obj), reinterpret_cast<uintptr_t *>((uintptr_t)(table)), (w), (b44), (b24)) /* 0x5866B0 */

/* 0x413710 (thiscall, no arguments): virtual slot 5. The state update (slot 30), the record table update (0x5866B0), the
   record's bytes copied from the animal (+0x44, +0x45, +0x0A, and the flag for +0x14 bit 8 with bit 16 clear); returns the table */
uint32_t CAnimal::FillRecord()
{
    UpdateByState(); /* virtual slot 30 (0x413780) */
    UPD_RECORD_UPDATE(UPD_RECORD_OBJ, UPD_RECORD_TABLE, (int)gfxJob, (int)(int8_t)heading, (int)frame);
    UPD_RECORD_BYTE44 = static_cast<uint8_t>(heading);
    UPD_RECORD_BYTE45 = stepRemaining;
    UPD_RECORD_BYTE0A = (uint8_t)kind;
    UPD_RECORD_FLAG = ((uint32_t)field14 & 0x80100u) == 0x100u ? 1 : 0;
    return UPD_RECORD_TABLE;
}

/* 0x4138E0 (thiscall, no arguments; ret 0): virtual slot 25. Unless the base check (0x470CD0) holds: in state 5 without
   flag bit 26, the counter +0x7C gains 15; at 0x1C2 or more the animal leaves the manager (0x415970), else the object
   manager gets 15 (RegisterForLogicUpdate). In the other states the walker (+0x54, slot 4) gives a move: bit 3 of its answer
   calls slot 31 (the lifecycle), otherwise SetState2AndMoveTo with the answer. */
void CAnimal::UpdateCounterOrMove()
{
    if (UPD_BASE_CHECK(this) != 0)
        return;
    if (field60 == 5) {
        if ((uint32_t)field14 & 0x4000000u)
            return;
        field7C += 0xF;
        if (field7C >= 0x1C2) {
            CAnimalManager::Instance().Remove(id);
            return;
        }
        RegisterForLogicUpdate(0xF);
        return;
    }
    void *walker = this->walker;
    uint32_t answer = ((uint32_t (CC_THISCALL *)(void *, int, int))VFUNC(walker, 4))(walker, (int)pos, 0);
    if ((answer & 8) != 0) {
        ((void (CC_THISCALL *)(void *))VFUNC(this, 31))(this);
        return;
    }
    SetState2AndMoveTo(answer);
}

/* 0x413780 (thiscall, no arguments; ret 0): virtual slot 30. The sound's byte79 = (generator byte +0x20) - byte2C; zero or
   state 5 ends it. Otherwise byte2C takes the generator's dword +0x20 and the sub-state (taskType - 6, 0..21) selects a
   handler through the jump table (A: StepMoveByRemainder, B: StepSoundRoll, C: frame = 0, else nothing). */
void CAnimal::UpdateByState()
{
    uint8_t delta = (uint8_t)(UPD_RNG[0x20] - (uint8_t)dword2C);
    byte79 = delta;
    if (delta == 0)
        return;
    if (field60 == 5)
        return;
    uint32_t value = *(uint32_t *)(UPD_RNG + 0x20);
    uint32_t sub = (uint32_t)taskType - 6;
    dword2C = (int)value;
    if (sub > 0x15)
        return;
    switch (kUpdateCase[sub]) {
    case 0:
        StepMoveByRemainder();
        break;
    case 1:
        StepSoundRoll();
        break;
    case 2:
        frame = 0;
        break;
    default:
        break;
    }
}

/* the handler A of UpdateByState (0x4137D3): with byte74 bit 3 clear, frame becomes the remainder of (byte79 + frame) /
   frames, and the entity gets the quotient of (byte79 << 8) / byte75. With bit 3 set, frame = 0 */
void CAnimal::StepMoveByRemainder()
{
    if ((byte74 & 8) != 0) {
        frame = 0;
        return;
    }
    int sum = (int)byte79 + (int)frame;
    int divisor = (int)frames;
    int remainder = sum % divisor;
    frame = (uint8_t)remainder;
    int speed = ((int)byte79 << 8) / (int)byte75;
    UPD_ENTITY_SPEED(this, speed);
}

/* the handler B of UpdateByState (0x41380A): frame becomes the remainder of (byte79 + frame) / frames. With the kind's
   sound (not 0) and its interval: the interval 100 plays at once, otherwise (rand() % 100) + 1 must not exceed the interval */
void CAnimal::StepSoundRoll()
{
    int sum = (int)byte79 + (int)frame;
    frame = (uint8_t)(sum % (int)frames);
    AnimalKind *kind = (AnimalKind *)kindEntry;
    if (kind->sound == 0)
        return;
    if (kind->soundInterval != 100) {
        int roll = ((int (CC_CDECL *)(void))IAT_PTR(0x005C1784))() % 100 + 1;
        if (roll > (int)kind->soundInterval)
            return;
    }
    PlaySoundAtPosition(kind->sound);
}

/* the tail of StepSoundRoll (0x413850): the previous sound handle (+0x80) must be finished (0x4F4B00 false), the view
   object's slot 8 accepts the position, then the sound starts there and its handle goes to +0x80 */
void CAnimal::PlaySoundAtPosition(int sound)
{
    if (UPD_SOUND_BUSY(UPD_SOUND_OBJ, field80) != 0)
        return;
    const game::MapPosition at(static_cast<int>(static_cast<unsigned>(pos)));
    int x = at.FineX();
    int y = at.FineY();
    void *view = UPD_VIEW_OBJ;
    if (((uint8_t (CC_THISCALL *)(void *, int, int))VFUNC(view, 8))(view, x, y) == 0)
        return;
    field80 = UPD_SOUND_PLAY(UPD_SOUND_OBJ, sound, x, y);
}

}
}

/* the hook entries (thiscall) */
uint32_t CC_THISCALL S4R_CAnimal_FillRecord(game::animals::CAnimal *self) { return self->FillRecord(); }
void CC_THISCALL S4R_CAnimal_UpdateCounterOrMove(game::animals::CAnimal *self) { self->UpdateCounterOrMove(); }
void CC_THISCALL S4R_CAnimal_UpdateByState(game::animals::CAnimal *self) { self->UpdateByState(); }
