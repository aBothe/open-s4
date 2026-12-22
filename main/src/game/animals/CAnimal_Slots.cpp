/*
 * game/animals/CAnimal_Slots.cpp - small virtual slots of the animal classes (their vtables 0x5C2F90 / 0x5C3558):
 * slot 4 (0x413D90: calls 0x526040, a cdecl of the object system, not rebuilt, then returns the flags +0x14), slot 27
 * (0x413BB0: sets bit 31 of the flags) and slot 29 (0x4133C0: returns false).
 */
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "game/animals/CAnimal.hpp"
#include "game/movement/CWalking.hpp"
#include "game/simulation/CMapObjectMgr.hpp"

using game::simulation::ObjectFlags;

namespace game {
namespace animals {

/* the object system's cdecl (one argument: the animal; not rebuilt) */
#define SLOT_OBJECT_UPDATE(self) S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(self)) /* 0x526040 */

/* 0x413D90 (thiscall, no arguments; ret 0): virtual slot 4. The object system's update of the animal, then the flags (+0x14) */
uint32_t CAnimal::CallObjectUpdateAndGetFlags()
{
    SLOT_OBJECT_UPDATE(this);                                   /* 0x526040 (cdecl, the walker's unregister) */
    uint32_t eax = Bits(this->flags);                           /* mov eax,[esi+0x14] */
    if (HasNoFlag(ObjectFlags::Held)) {                         /* test ah,0x80 */
        AddFlag(ObjectFlags::Held);                             /* or ah,0x80: the flag is set in the object */
        eax = CellIndex();                                      /* ObjectBase::CellIndex (0x472930, ret 0) */
        ::game::map::Landscape::Get().CellWords()[eax] = 0;                              /* the cell's object id word (0x681E08) is cleared */
    }
    if (this->HasFlag(ObjectFlags::OnUpdateList)) {               /* test [esi+0x14],0x20000000 */
        void *mgr = game::simulation::CMapObjectMgr::Current();                              /* 0xA32A2C */
        eax = ((uint32_t (CC_THISCALL *)(void *, int, int))0x00476940)(mgr, logicUpdateSlot, (int)id);   /* ret 8 */
    }
    return eax;
}

/* 0x413BB0 (thiscall, one argument, unused; ret 4): virtual slot 27. Bit 31 of the flags (+0x14) is set */
void CAnimal::SetFlagBit31(int unused)
{
    (void)unused;
    this->AddFlag(ObjectFlags::EventPending);
}

/* 0x4133C0 (thiscall, no arguments; ret 0): virtual slot 29. Always false */
bool CAnimal::ReturnFalse()
{
    return false;
}

/* 0x4133D0 (thiscall, one argument, unused; ret 4): virtual slot 8. Does nothing */
void CAnimal::NoOpSlot8(int unused)
{
    (void)unused;
}

/* 0x4133E0 (thiscall, one argument, unused; ret 4): virtual slot 9. Does nothing */
void CAnimal::NoOpSlot9(int unused)
{
    (void)unused;
}

}
}

/* the hook entries (thiscall) */
uint32_t CC_THISCALL S4R_CAnimal_CallObjectUpdateAndGetFlags(game::animals::CAnimal *self)
{
    return self->CallObjectUpdateAndGetFlags();
}

void CC_THISCALL S4R_CAnimal_SetFlagBit31(game::animals::CAnimal *self, int unused)
{
    self->SetFlagBit31(unused);
}

uint8_t CC_THISCALL S4R_CAnimal_ReturnFalse(game::animals::CAnimal *self)
{
    return self->ReturnFalse() ? 1 : 0;
}

void CC_THISCALL S4R_CAnimal_NoOpSlot8(game::animals::CAnimal *self, int unused)
{
    self->NoOpSlot8(unused);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CAnimal_NoOpSlot9(game::animals::CAnimal *self, int unused)
{
    self->NoOpSlot9(unused);
    S4R_NO_TAIL_JUMP();
}

/* 0x4135C0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump (CAnimal.hpp). The moving record first
   (MovingEntity::Write, 0x479EC0, rebuilt), then 2, the bytes +0x74 to +0x79, the dword +0x84, the dword +0x7C and the word +0x60. */
void game::animals::CAnimal::Dump(msvc6::OStream &os)
{
    game::simulation::MovingEntity::Write(os);
    os.OutSpace(); os << 2u; os.OutSpace();
    os.OutSpace(); os << static_cast<int>(byte74); os.OutSpace();
    os.OutSpace(); os << static_cast<int>(byte75); os.OutSpace();
    os.OutSpace(); os << static_cast<int>(taskType); os.OutSpace();
    os.OutSpace(); os << static_cast<int>(duration); os.OutSpace();
    os.OutSpace(); os << static_cast<int>(frames); os.OutSpace();
    os.OutSpace(); os << static_cast<int>(byte79); os.OutSpace();
    os.OutSpace(); os << field84; os.OutSpace();
    os.OutSpace(); os << field7C; os.OutSpace();
    os.OutSpace(); os << static_cast<short>(field60); os.OutSpace();
}

void CC_THISCALL S4R_CAnimal_Dump(game::animals::CAnimal *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
