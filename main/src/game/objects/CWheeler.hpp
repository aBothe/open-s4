/* game/objects/CWheeler.hpp - the wheeled vehicle base (RTTI CWheeler, vtable 0x5CB800). It derives from CVehicle. Only the
   virtual slot 5 is rebuilt here; the other slots and the rest of the class are not. */
#pragma once

#include "msvc6.h"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/CVehicle.hpp"

namespace game::simulation {

class CWheeler : public CVehicle {
public:
    /* The constructors, 0x46DEA0 and 0x46DF80; abstract like CVehicle (slot 47), so only the derived classes run them. */
    CWheeler(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished);
    explicit CWheeler(io::stream::TextReader &stream);

    /* The virtual table 0x5CB800: what it changes of CVehicle's, then slots 55 and 56. */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;        /* 1: 0x46E030 */
    void EntitySlot4() override;                                   /* 4: 0x46E0D0 */
    DrawRecord *UpdateImage() override;                            /* 5: 0x46E5E0 */
    void EntitySlot17(int first, int second) override;             /* 17: 0x46E7B0 */
    unsigned EntitySlot18(int value) override;                     /* 18: 0x46E7E0 */
    void ReactToEvent(game::tasks::CEntityEvent *event) override; /* 27: 0x46E230 */
    void VirtualSlot37(uint32_t argument) override;                /* 37: 0x4637E0 */
    void VirtualSlot38() override;                                 /* 38: 0x45FA40 */
    void VirtualRegisterCell(uint32_t position) override;          /* 49: 0x46E530 */
    void VirtualUnregisterCell(uint32_t position) override;        /* 50: 0x46E590 */
    void VirtualMove(uint32_t argument) override;                  /* 54: 0x46E400 */
    virtual void VirtualSlot55(uint32_t argument);                 /* 55: 0x4637F0 */
    virtual void VirtualHandleObjectReached(uint32_t objectId);    /* 56: 0x46E100 */

    /* Not in the original. A wheeled vehicle writes the words 1 to 6 into the six cells around its own (slot 49). Returns
       the word that a vehicle standing next to the cell keeps there, or 0 when no vehicle does. */
    static uint16_t FootprintMarkAt(int32_t cell);

    /* what the constructors do after CVehicle's, without the vptr */
    void InitialiseWheelerCreated(int32_t x);
    void InitialiseWheelerLoaded(io::stream::TextReader &stream);

    /* 0x46DEA0 (thiscall, seven stack arguments; ret 0x1C; returns this): the constructor of a new wheeled object, called by the
       catapult's constructor (CCatapult::Construct), which the binary treats as a CWheeler. Not a C++ constructor. The base
       constructor 0x468F60 (CVehicle::ConstructCreated) takes (id, y), or (3, 1) when id is -1, then player to finished. Then the vtable
       0x5CB800, the words fieldA4, fieldA8 and fieldAC are zeroed. When id is not negative: the position dword goes to 0x46E530
       (CCart::MarkCellAndNeighbours, by address) and the CWalking registration 0x526010 runs on this; when id is negative the flag
       Visible is cleared and Held set. The original's SEH frame is not reproduced. Argument names are guesses. */

    /* 0x46E5E0 (thiscall, no arguments; ret 0; returns the result buffer 0x732C98). Virtual slot 5 of CWheeler 0x5CB800. The same
       body as CCart::StepAndDraw (0x460C30), except that the job is the word +0x26 with no HasWork bump. The flags 0x794C02 /
       0x794BCC run 0x470E50, and 0x46A020 always runs. The speed byte +0x65 selects the virtual slot 46 call; otherwise the sprite is
       drawn through 0x586600 with the frame of the low nibble of +0x20, the job of the word +0x26, the direction of the byte +0x44 and
       the frame byte +0x24. Then the globals are set from the record of the cell's table, and the state bits 0x1000000, 0x200 and 0x400
       act as in CCart::StepAndDraw. The name StepAndDraw is a guess from the behaviour. The walk-test load calls it 38 times (hit
       counts), so the slot is live; the caller of the slot is not identified. */
    DrawRecord *StepAndDraw();

    /* 0x46DF60 (thiscall, one argument, flags; ret 4). Virtual slot 2 of CWheeler 0x5CB800: the scalar deleting destructor. It runs
       the base destructor 0x45FA80 (not rebuilt; called by address) on this, and when bit 1 of flags is set it frees the object
       with operator delete (0x5AFEF6). It returns this. The same shape as CVehicle::DeletingDestructor (0x469230). 0x45FA80 is a
       bare jump to 0x469250 (CVehicle::DestroyBase, hooked). */
    CWheeler *DeletingDestructor(unsigned flags);

    /* 0x46E030 (thiscall, one argument, the stream; ret 4). Virtual slot 1 of CWheeler 0x5CB800: the save side. The base writer
       0x469610 (CVehicle::Write, called by address) runs first. Then the text ' ' 1u ' ' and, for each of the three dwords at
       +0xA4, +0xA8 and +0xAC, ' ' value ' ' with the value as an int. The same field form as CShip::Write (0x4675A0). */
    void Write(io::stream::TextWriter &stream);

    /* 0x46DF80 (thiscall, one argument, the stream; ret 4). The load side, the partner of Write; the constructor of the object from a
       save. The base loader 0x469300 (CVehicle::LoadBase) runs first, then the vtable is set to 0x5CB800. The version dword
       must be 1, or ThrowInvalidEntityVersion throws; then the three ints at +0xA4, +0xA8 and +0xAC are read. Returns this. The same
       form as CShip::ConstructForLoad. */

    /* 0x4637E0 (thiscall, one argument; ret 4): virtual slot 37 of CWheeler 0x5CB800. The body is empty; the argument is ignored.
       The caller of the slot is not identified. */
    void Slot37(uint32_t arg);

    /* 0x4637F0 (thiscall, one argument; ret 4): virtual slot 55 of CWheeler 0x5CB800. The body is empty; the argument is ignored. */
    void Slot55(uint32_t arg);

    uint32_t packedA4;   /* +0xA4: the packed position of the object HandleObjectReached (slot 56) went to */
    uint32_t objectIdA8; /* +0xA8: an object id, set by slot 17 (SetValueA8), cleared once it is served */
    int32_t fieldAC;   /* +0xAC: saved and loaded (meaning not known) */
};
static_assert(offsetof(CWheeler, packedA4) == 0xA4, "packedA4");
static_assert(offsetof(CWheeler, fieldAC) == 0xAC, "fieldAC");
static_assert(sizeof(CWheeler) == 0xB0, "the wheeled part ends at 0xB0");

} // namespace game::simulation

/* the hook entries (thiscall) */
game::simulation::DrawRecord *CC_THISCALL S4R_CWheeler_StepAndDraw(game::simulation::CWheeler *self);
game::simulation::CWheeler *CC_THISCALL S4R_CWheeler_DeletingDestructor(game::simulation::CWheeler *self, unsigned flags);
void CC_THISCALL S4R_CWheeler_Write(game::simulation::CWheeler *self, io::stream::TextWriter *stream);
game::simulation::CWheeler *CC_THISCALL S4R_CWheeler_ConstructForLoad(game::simulation::CWheeler *self, io::stream::TextReader *stream);
game::simulation::CWheeler *CC_THISCALL S4R_CWheeler_ConstructCreated(game::simulation::CWheeler *self, int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished); /* 0x46DEA0 (ret 0x1C) */
void CC_THISCALL S4R_CWheeler_Slot37(game::simulation::CWheeler *self, uint32_t arg);
void CC_THISCALL S4R_CWheeler_Slot55(game::simulation::CWheeler *self, uint32_t arg);
