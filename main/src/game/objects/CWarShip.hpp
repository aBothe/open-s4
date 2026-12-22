/* game/objects/CWarShip.hpp - the warship (RTTI CWarShip, primary vtable 0x5CB250, derived from CVehicle; the mixin sub-object
   at +0xA8 is CWarShipMixin, see CWarShipMixin.hpp). PARTIAL: only the virtual slot 55 is rebuilt here; the rest of the class,
   including the constructor, is not. */
#ifndef S4R_CWARSHIP_HPP
#define S4R_CWARSHIP_HPP

#include "msvc6.h"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/CVehicle.hpp"
#include "game/objects/CWarShipMixin.hpp"

namespace msvc6 { class OStream; }

namespace game::simulation {

class CWarShip : public CVehicle {
public:
    /* 0x46CF30 (thiscall, no arguments; ret 0; virtual slot 55 of CWarShip 0x5CB250): returns 4, the same class constant as
       CCatapult::ConstantFour (virtual slot 57 of the catapult). */
    uint32_t ClassConstant();

    /* 0x46CF20 (thiscall, no arguments; ret 0; virtual slot 0 of CWarShip 0x5CB250): returns the dword at the global 0x62C50C.
       Nothing else in the rebuild reads that global yet. The name is a guess. */
    uint32_t GlobalWord62C50C();

    /* 0x46D290 (thiscall, no arguments; ret 0; virtual slot 5 of CWarShip 0x5CB250): calls 0x467600 on this; when the bit 0x200 of
       +0x14 is set, stores the byte results of 0x467D30 and 0x46D1F0 (both thiscall on this, not rebuilt) at 0x732CAC and 0x732CAD.
       Returns 0x732C98. The same shape as CCatapult::StepAndDraw. The name is a guess. */
    DrawRecord *StepAndDraw();

    /* The body shared by slot 1 of the four warship kinds (0x46D920, 0x46DA80, 0x46DC50, 0x46DDA0): the warship's own writer
       Dump (0x46D060, thiscall, the stream), then ' ', 1 (the kind's record version, a guess) and ' '. */
    void SaveKindRecord(msvc6::OStream &stream);
    /* 0x46D060 (thiscall, one argument: the stream; ret 4; virtual slot 1 of the warship kinds' writers): the debug dump. CShip::Write
       (0x4675A0) on this, then ' ' 1 ' ', then ' ' bool ' ' (the byte at +0xC0), ' ' int ' ' (the dword at +0xB4) and ' ' unsigned ' '
       (the dword at +0xB8). Those three fields are not named in this header yet, so they are read at their offsets. */
    void Dump(msvc6::OStream &stream);

    /* 0x46D1B0 (thiscall, one stack argument, the object pointer; ret 4; virtual slot 27 of CWarShip 0x5CB250). When the object
       has the dword +4 equal to 0x11 and +8 equal to 0xD, it calls 0x46D570 (thiscall, the low word and the signed high word of
       the dword +0x10 of the object, not rebuilt); when that returns false it calls 0x46A8F0 (thiscall, the object, not rebuilt).
       The name is a guess. */
    void Slot27(const uint8_t *object);

    /* 0x46D2C0 (thiscall, no arguments; ret 0; virtual slot 36 of CWarShip 0x5CB250): the warship version of the catapult per-tick
       routine. It reads the clock (the dword +0x20 of the object at 0xA32A04) and the threshold +0xA4 plus the constant at 0x5CA4DC.
       When the threshold is below the clock, it calls 0x46D630 (thiscall, no arguments, not rebuilt), then 0x467C70 (the
       FindNearbyMarkedObject, rebuilt) and, when that returns an object, 0x467D00 (AddHealthStep, rebuilt) with it; the threshold
       becomes the clock. It always calls 0x47BC10 on the sub-object at +0xA8 with this, the clock and the flags (not rebuilt).
       The flags are (slot 51 returned zero ? 2 : 0) | (clock below +0x70 ? 1 : 0). The name is a guess. */
    void Slot36();

    /* 0x46D340 (thiscall, no arguments; ret 0; virtual slot 47 of CWarShip 0x5CB250): the record step of the warship, the same
       shape as CCatapult::Slot47 (0x463FE0). It calls ApplyRecord(null) (0x46A3B0). When the byte +0x6C (n) is not zero and the
       24-byte entry n-1 of the table at +0x8C is not null, the entry's kind byte (+4) picks a case (jump table at 0x46D47C, byte
       map at 0x46D494; the words are signed unless said otherwise):
       - 6 (0x46D3B8): the mixin's slot 0 (0x47B350) with (this, position, 0x200000), position = (word +0xC << 16) + word +0xA.
       - 7 (0x46D40F): the same with flag 0x100000 and the words as they are.
       - 8 (0x46D3E7): when the word +0xC or +0xA is negative, first +0xA takes the low word and +0xC the signed high word of the
         dword +0x18 of this; then the same call as 7.
       - 10 (0x46D390): the mixin's slot 0 with (this, the zero-extended word +0x10, 0x600000).
       - 36 (0x46D43E): clears the flag 0x100 of the flags at +0x14, then calls 0x46C350 (thiscall on the table at 0x731EF8, one
         argument: the zero-extended word +8, ret 4, not rebuilt). It returns there: slot 36 does not run.
       - any other kind, or an empty table: the mixin's slot 0 with (this, -1, 0) (0x46D45B).
       Every case except 36 ends with the virtual slot 36 (0x46D2C0) on this. The mixin's slot 0 is the stub 0x47B350 (ret 0xC,
       the object, the position, the flags). The name is a guess. */
    void Slot47();

    /* 0x46CF60 (thiscall, no arguments; ret 0): the warship base body. It stores the vtable 0x5CB250 at +0 and the mixin vtable
       0x5CB238 at +0xA8, then tail-jumps to the ship base destructor 0x467500 (CShip dtor, hooked), which stores its own vtable. */
    void DtorBody();

    /* 0x46CF40 (thiscall, one argument: the flags; ret 4; returns this; virtual slot 2 of CWarShip 0x5CB250): the deleting
       destructor. It calls DtorBody and, when bit 0 of the flags is set, 0x46D170 (cdecl, one argument: the free, see FreeBlock). */
    CWarShip *DeletingDestructor(uint32_t flags);

    /* 0x46D170 (cdecl, one argument: the block; ret 0): the pool free of the table at 0x731EF8. It is util::BlockPool::FreeBlock
       on that pool (the debug unmark when the flag at 0x731F0C is set, then the push onto the free list at 0x731F08). Static;
       the owning class is a guess (only the warship destructor calls it). */
    static void FreeBlock(void *block);

    uint32_t timerA4;      /* +0xA4: the tick of the last search for a marked object */
    CWarShipMixin mixin;   /* +0xA8 */
};
static_assert(offsetof(CWarShip, timerA4) == 0xA4, "timerA4");
static_assert(offsetof(CWarShip, mixin) == 0xA8, "mixin");

}

uint32_t CC_THISCALL S4R_CWarShip_ClassConstant(game::simulation::CWarShip *self);
uint32_t CC_THISCALL S4R_CWarShip_GlobalWord62C50C(game::simulation::CWarShip *self);
game::simulation::DrawRecord *CC_THISCALL S4R_CWarShip_StepAndDraw(game::simulation::CWarShip *self);
void CC_THISCALL S4R_CWarShip_Slot27(game::simulation::CWarShip *self, const uint8_t *object);
void CC_THISCALL S4R_CWarShip_Slot36(game::simulation::CWarShip *self);
void CC_THISCALL S4R_CWarShip_Slot47(game::simulation::CWarShip *self);
void CC_THISCALL S4R_CWarShip_DtorBody(game::simulation::CWarShip *self);
game::simulation::CWarShip *CC_THISCALL S4R_CWarShip_DeletingDestructor(game::simulation::CWarShip *self, uint32_t flags);
void CC_CDECL S4R_CWarShip_FreeBlock_46D170(void *block);   /* 0x46D170 (cdecl, one argument, ret 0) */

void CC_THISCALL S4R_CWarShip_Dump(game::simulation::CWarShip *self, void *stream); /* 0x46D060 (thiscall, ret 4) */

#endif
