/* game/objects/CWarShip.hpp - the warship (RTTI CWarShip, primary vtable 0x5CB250, derived from CVehicle; the mixin sub-object
   at +0xA8 is CWarShipMixin, see CWarShipMixin.hpp). PARTIAL: only the virtual slot 55 is rebuilt here; the rest of the class,
   including the constructor, is not. */
#ifndef S4R_CWARSHIP_HPP
#define S4R_CWARSHIP_HPP

#include "msvc6.h"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/CShip.hpp"
#include "game/objects/CWarShipMixin.hpp"

namespace io::stream { class TextReader; class TextWriter; }

namespace game::simulation {

class CWarShip : public CShip {
public:
    /* The constructors, 0x46CE80 and 0x46CF80; the destructor body (0x46CF60) is only the ship's. */
    CWarShip(int32_t x, int32_t y, uint32_t player, uint32_t id, uint32_t type, int32_t heading, uint32_t finished);
    explicit CWarShip(io::stream::TextReader &stream);
    static void operator delete(void *block); /* 0x46D170: the pool */

    /* The virtual table 0x5CB250: what it changes of CShip's, then slot 55. */
    int SaveClassId() override;                                   /* 0: 0x46CF20 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;        /* 1: 0x46D060 */
    DrawRecord *UpdateImage() override;                            /* 5: 0x46D290 */
    void ReactToEvent(game::tasks::CEntityEvent *event) override; /* 27: 0x46D1B0 */
    void VirtualStepWalk() override;                               /* 36: 0x46D2C0 */
    void VirtualApplyCurrentRecord() override;                     /* 47: 0x46D340 */
    virtual uint32_t VirtualClassConstant();                       /* 55: 0x46CF30 */

    /* 0x46CE80 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct, the warship constructor (the Maya, Roman,
       Trojan and Viking kinds call it first). The ship constructor CShip::Construct (0x467400) runs on this with the seven
       arguments; then the mixin at +0xA8 is built (0x47B320, CWarriorBehavior::Construct on it), the byte at +0xC0 is 1, the vtable
       0x5CB250 goes to +0 and 0x5CB238 to +0xA8, and the mixin's init (0x47B350, CWarriorBehavior::Init: the object, -1, 0) runs.
       The argument names follow CShip::Construct. The original's EH frame is left out. */

    /* 0x46CF30 (thiscall, no arguments; ret 0; virtual slot 55 of CWarShip 0x5CB250): returns 4, the same class constant as
       CCatapult::ConstantFour (virtual slot 57 of the catapult). */
    uint32_t ClassConstant();
    /* the same slot 55 called through the vtable: the warship kinds (CMayaWarShip returns 8) override it, so it is not direct */
    uint32_t CallClassConstant() { return reinterpret_cast<uint32_t (CC_THISCALL *)(CWarShip *)>(VFUNC(this, 55))(this); }

    /* 0x46CF20 (thiscall, no arguments; ret 0; virtual slot 0 of CWarShip 0x5CB250): returns the dword at the global 0x62C50C.
       Nothing else in the rebuild reads that global yet. The name is a guess. */
    uint32_t GlobalWord62C50C();

    /* 0x46D290 (thiscall, no arguments; ret 0; virtual slot 5 of CWarShip 0x5CB250): calls 0x467600 on this; when the bit 0x200 of
       +0x14 is set, stores the byte results of 0x467D30 (not rebuilt) and LevelTableEntry (0x46D1F0, rebuilt) at 0x732CAC and 0x732CAD.
       Returns 0x732C98. The same shape as CCatapult::StepAndDraw. The name is a guess. */
    DrawRecord *StepAndDraw();

    /* The body shared by slot 1 of the four warship kinds (0x46D920, 0x46DA80, 0x46DC50, 0x46DDA0): the warship's own writer
       Dump (0x46D060, thiscall, the stream), then ' ', 1 (the kind's record version, a guess) and ' '. */
    void SaveKindRecord(io::stream::TextWriter &stream);
    /* 0x46D060 (thiscall, one argument: the stream; ret 4; virtual slot 1 of the warship kinds' writers): the debug dump. CShip::Write
       (0x4675A0) on this, then ' ' 1 ' ', then ' ' bool ' ' (the byte at +0xC0), ' ' int ' ' (the dword at +0xB4) and ' ' unsigned ' '
       (the dword at +0xB8). Those three fields are not named in this header yet, so they are read at their offsets. */
    void Dump(io::stream::TextWriter &stream);

    /* 0x46D1B0 (thiscall, one stack argument, the object pointer; ret 4; virtual slot 27 of CWarShip 0x5CB250). When the object
       has the dword +4 equal to 0x11 and +8 equal to 0xD, it calls ScanRingCells (0x46D570, rebuilt; the low word and the signed high word of
       the dword +0x10 of the object); when that returns false it calls 0x46A8F0 (thiscall, the object, not rebuilt).
       The name is a guess. */
    void Slot27(const uint8_t *object);

    /* 0x46D2C0 (thiscall, no arguments; ret 0; virtual slot 36 of CWarShip 0x5CB250): the warship version of the catapult per-tick
       routine. It reads the clock (the dword +0x20 of the object at 0xA32A04) and the threshold +0xA4 plus the constant at 0x5CA4DC.
       When the threshold is below the clock, it calls LoadFromNearbyPile (0x46D630, rebuilt), then 0x467C70 (the
       FindNearbyMarkedObject, rebuilt) and, when that returns an object, 0x467D00 (AddHealthStep, rebuilt) with it; the threshold
       becomes the clock. It always calls 0x47BC10 on the sub-object at +0xA8 with this, the clock and the flags (not rebuilt).
       The flags are (slot 51 returned zero ? 2 : 0) | (clock below +0x70 ? 1 : 0). The name is a guess. */
    void Slot36();

    /* 0x46D1F0 (thiscall, no arguments; ret 0; returns eax, the caller keeps the low byte): the level table entry of the warship.
       The same code as CCatapult::LevelTableEntry (0x4639F0) with the table at 0x62C4F8 instead of 0x62C1DC. Its clamp differs
       from the catapult's pick only in the original's signed test: the index is 4 - q, a negative value becomes 0, above 4 becomes 4.
       When the byte at +0x20 has the low nibble 1, the mana (0x4B72F0) of the high nibble clamps the cap 40 * n (n = the
       dword at [0x5D78AC] + 8, 1 when not positive); a zero cap returns 0. Not a virtual slot. */
    uint32_t LevelTableEntry();

    /* 0x46D570 (thiscall, two stack arguments x (the low word) and y (signed); ret 8; returns 1 in al on a hit, else 0). Walks the
       ring table at 0x66E6EC (signed dx and dy per 4-byte entry) for entries 0 to word 0x66E5C6 inclusive, around (x, y). A cell
       inside the grid (width at 0x6829A8, cells at 0x681E08) with a non-zero word gives an entry of the table at 0x738A4C; the
       mixin at +0xA8 (0x47D3B0, thiscall on the mixin, arguments this and that entry; not rebuilt) decides. On a hit the mixin's
       slot 0 runs with (this, the cell word, 0x700000) and the result is 1. The same code as CCatapult::ScanRingCells (0x4642F0),
       which uses the mixin at +0xB0. */
    uint8_t ScanRingCells(uint32_t x, int32_t y);

    /* 0x46D630 (thiscall, no arguments; ret 0; no result: the caller 0x46D2C0 does not read eax). When the byte at +0xC0 is set and
       the byte at +0x6B is below the dword at the record's +0x54: the nearest object from NearestRival (0x46D6C0; returns
       an id) is a pile; the take is (the virtual slot 55 times (the pile's byte +0x45 less its byte +0x46)) and the room (record
       +0x54 less the byte +0x6B) takes the smaller one as a signed value; the pile gives that many items (CPile::TakeAmount,
       0x41A560) divided by the slot 55 value again, and the byte at +0x6B grows by the low byte of the smaller value. The name is
       a guess. */
    void LoadFromNearbyPile();

    /* 0x46D6C0 (thiscall, no arguments; ret 0; returns eax: the id of the nearest rival pile, or 0). Gives 0 for race 1. It walks the
       objects of the iterator 0x51C730 / 0x51C780 (buffer of 0xF8 bytes; radius 0x14 around this position); an object of type 0x1F
       with the same race whose raw field at +0x58 casts (0x5B03B0) to the class 0x627AE0 and whose virtual slot 15 accepts the
       owner reference (typeData +0x50) gives an id through virtual slot 14. A pile of kind 0x10 with a positive amount (amountByte
       less claimedItemCount) is measured by game::map::HexDistance from this position; the smallest distance (below 0x4000) wins. The name
       is a guess. */
    uint32_t NearestRival();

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

    /* the load part of the four warship kinds' stream constructors (0x46D890 Roman, 0x46D9F0 Viking, 0x46DBC0 Maya, 0x46DD10 Trojan).
       EH state 0 starts after the base load; its unwind action is DtorBody (0x46CF60). The base is the
       warship's stream constructor 0x46CF80 (ConstructForLoad, called on this with the stream). Then the kind's vtable goes to
       +0 and the mixin's to +0xA8, and the version dword (must be 1; else the invalid-map exception) is read. Returns this. */

    /* 0x46CF80 (thiscall, one argument: the stream; ret 4; returns this): the warship's own load constructor, called by LoadKindRecord.
       The base load CShip::ConstructForLoad (0x467510) runs first, then the unwind guard (action S4R_CShip_Dtor) is set. Then the mixin is
       built (CWarriorBehavior::Construct, 0x47B320), the vtables 0x5CB250 and 0x5CB238 are stored, the version (must be 1; else the
       invalid-map exception), the bool at +0xC0, two ints a and b, and the mixin's Init (0x47B350) with (this, a, b). */

    /* 0x46CF40 (thiscall, one argument: the flags; ret 4; returns this; virtual slot 2 of CWarShip 0x5CB250): the deleting
       destructor. It calls DtorBody and, when bit 0 of the flags is set, 0x46D170 (cdecl, one argument: the free, see FreeBlock). */
    CWarShip *DeletingDestructor(uint32_t flags);

    /* 0x46D170 (cdecl, one argument: the block; ret 0): the pool free of the table at 0x731EF8. It is util::BlockPool::FreeBlock
       on that pool (the debug unmark when the flag at 0x731F0C is set, then the push onto the free list at 0x731F08). Static;
       the owning class is a guess (only the warship destructor calls it). */
    static void FreeBlock(void *block);

    CWarShipMixin mixin;   /* +0xA8 */
};
static_assert(offsetof(CWarShip, mixin) == 0xA8, "mixin");
static_assert(sizeof(CWarShip) == 0xC4, "the warship object is 0xC4 bytes");

}

uint32_t CC_THISCALL S4R_CWarShip_ClassConstant(game::simulation::CWarShip *self);
uint32_t CC_THISCALL S4R_CWarShip_GlobalWord62C50C(game::simulation::CWarShip *self);
game::simulation::DrawRecord *CC_THISCALL S4R_CWarShip_StepAndDraw(game::simulation::CWarShip *self);
void CC_THISCALL S4R_CWarShip_Slot27(game::simulation::CWarShip *self, const uint8_t *object);
uint32_t CC_THISCALL S4R_CWarShip_LevelTableEntry(game::simulation::CWarShip *self); /* 0x46D1F0 (thiscall, ret 0) */
uint8_t CC_THISCALL S4R_CWarShip_ScanRingCells(game::simulation::CWarShip *self, uint32_t x, int32_t y); /* 0x46D570 (ret 8) */
void CC_THISCALL S4R_CWarShip_LoadFromNearbyPile(game::simulation::CWarShip *self); /* 0x46D630 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CWarShip_NearestRival(game::simulation::CWarShip *self); /* 0x46D6C0 (thiscall, ret 0) */
void CC_THISCALL S4R_CWarShip_Slot36(game::simulation::CWarShip *self);
void CC_THISCALL S4R_CWarShip_Slot47(game::simulation::CWarShip *self);
void CC_THISCALL S4R_CWarShip_DtorBody(game::simulation::CWarShip *self);
game::simulation::CWarShip *CC_THISCALL S4R_CWarShip_ConstructForLoad(game::simulation::CWarShip *self, void *stream); /* 0x46CF80 (ret 4; returns this) */
game::simulation::CWarShip *CC_THISCALL S4R_CWarShip_DeletingDestructor(game::simulation::CWarShip *self, uint32_t flags);
void CC_CDECL S4R_CWarShip_FreeBlock_46D170(void *block);   /* 0x46D170 (cdecl, one argument, ret 0) */

void CC_THISCALL S4R_CWarShip_Dump(game::simulation::CWarShip *self, void *stream); /* 0x46D060 (thiscall, ret 4) */

game::simulation::CWarShip *CC_THISCALL S4R_CWarShip_Construct(game::simulation::CWarShip *self, int32_t x, int32_t y, uint32_t player,
                                                               uint32_t id, uint32_t type, int32_t heading, uint32_t finished); /* 0x46CE80 (thiscall, ret 0x1C) */

#endif
