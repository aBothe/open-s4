/* game/objects/CWheeler.hpp - the wheeled vehicle base (RTTI CWheeler, vtable 0x5CB800). It derives from CVehicle. Only the
   virtual slot 5 is rebuilt here; the other slots and the rest of the class are not. */
#ifndef S4R_CWHEELER_HPP
#define S4R_CWHEELER_HPP

#include "msvc6.h"
#include "game/objects/CVehicle.hpp"

namespace game::simulation {

class CWheeler : public CVehicle {
public:
    /* 0x46E5E0 (thiscall, no arguments; ret 0; returns the result buffer 0x732C98). Virtual slot 5 of CWheeler 0x5CB800. The same
       body as CCart::StepAndDraw (0x460C30), except that the job is the word +0x26 with no HasWork bump. The flags 0x794C02 /
       0x794BCC run 0x470E50, and 0x46A020 always runs. The speed byte +0x65 selects the virtual slot 46 call; otherwise the sprite is
       drawn through 0x586600 with the frame of the low nibble of +0x20, the job of the word +0x26, the direction of the byte +0x44 and
       the frame byte +0x24. Then the globals are set from the record of the cell's table, and the state bits 0x1000000, 0x200 and 0x400
       act as in CCart::StepAndDraw. The name StepAndDraw is a guess from the behaviour. The walk-test load calls it 38 times (hit
       counts), so the slot is live; the caller of the slot is not identified. */
    void *StepAndDraw();

    /* 0x46DF60 (thiscall, one argument, flags; ret 4). Virtual slot 2 of CWheeler 0x5CB800: the scalar deleting destructor. It runs
       the base destructor 0x45FA80 (not rebuilt; called by address) on this, and when bit 1 of flags is set it frees the object
       with operator delete (0x5AFEF6). It returns this. The same shape as CVehicle::DeletingDestructor (0x469230). */
    CWheeler *DeletingDestructor(unsigned flags);
};

} // namespace game::simulation

/* the hook entries (thiscall) */
void *CC_THISCALL S4R_CWheeler_StepAndDraw(game::simulation::CWheeler *self);
game::simulation::CWheeler *CC_THISCALL S4R_CWheeler_DeletingDestructor(game::simulation::CWheeler *self, unsigned flags);

#endif
