/* game/roles/piles/CTradePileRole.hpp - the trade pile role (RTTI CTradePileRole, vtable 0x5C4098), see IPileRole.
   The object is 0x14 bytes (the factory case at 0x41B3AB allocates 0x14 and calls the constructor 0x41C480): the IPileRole
   part (the vtable, the word at +0x04), two padding bytes, then the fields below.
   The state (+0x08) and the counter (+0x0C) are read and set by the helpers State (0x41CB60), Counter (0x41CB80) and
   SetCounter (0x41CB70); their meaning is not known, the names come from their use (the state is compared with 1, 2 and 3).
   Rebuilt: the constructor (0x41C480), TypeId (slot 0, 0x41C4A0), slot 4 (0x41C8D0), slot 5 (0x41CC90), slot 6 (0x41CCD0),
   slot 7 (0x41CD10), slot 8 (0x41CD20), slot 9 (0x41C630, the attach, which does not call the interface attach), slot 12
   (0x41CB90), slot 13 (0x41CBE0), slot 16 (0x41C9B0), slot 17 (0x41CA00), the scalar deleting destructor (slot 19, 0x41C4B0)
   slots 2 (0x41C780), 3 (0x41C830), 10 (0x41C660), 14 (0x41CC50), 15 (0x41C950) and 18 (0x41CA50), and the three helpers.
   Also rebuilt: the debug dump (slot 1, 0x41C5A0, Dump). Also rebuilt: the load constructor (0x41C4E0). Slot 11 is the shared base step of the piles
   (0x4193C0). */
#ifndef S4R_CTRADEPILEROLE_HPP
#define S4R_CTRADEPILEROLE_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IPileRole.hpp"

/* CTradePileRole.cpp */

namespace game {
namespace simulation {
class CPile;
}
namespace roles {
namespace piles {

class CTradePileRole : public IPileRole {
public:
    static int &GlobalTypeId() { return GAME_VAR(int, EXE_ADDRESS(0x00627AD8)); } /* the role's type id (slot 0) */
    /* the vtable of the class (RTTI CTradePileRole); the constructor 0x41C480 stores it */
    static inline const uintptr_t kVtable = EXE_ADDRESS(0x005C4098);

    /* 0x41C480 (thiscall, no arguments; ret 0): the constructor. The word at +0x04 and the dwords at +0x08, +0x0C and +0x10 are
       cleared, then the vtable is stored (the factory allocates 0x14 bytes and calls it) */
    void Construct();

    /* 0x41C4A0 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x627AD8) */
    int TypeId();

    /* 0x41C8D0 (thiscall, one argument: the pile, read from the stack; ret 4): virtual slot 4. Replaces the base step: when
       the counter is 0 and the pile's byte at +0x47 is 0, the pile's flag50 is cleared (with pile->0x41A6F0(0, 0) when it was
       set), the state becomes 0, the pile's pileKind (+0x44) becomes 0, and for a positive pile word at +0x52 whose object
       (CObjectList) has the kind word 0x22, the object of the sector list (0x7798A4) gets the call 0x49AB10 */
    void Slot4(game::simulation::CPile *pile);

    /* 0x41CC90 (thiscall, one argument: the pile; ret 4): virtual slot 5. In state 2, when the pile's GetHealth equals its byte at
       +0x46 and flag50 is set: pile->0x41A6F0(0, 0) and flag50 = 0 */
    void Slot5(game::simulation::CPile *pile);

    /* 0x41CCD0 (thiscall, one argument: the pile; ret 4): virtual slot 6. In state 2, when GetHealth equals claimedItemCount and flag50 is
       clear: pile->0x41A690(0, 0) and flag50 = 1 */
    void Slot6(game::simulation::CPile *pile);

    /* 0x41CD10 (thiscall, one argument, not read; ret 4): virtual slot 7. The counter goes down by one when it is positive */
    void Slot7(void *unused);

    /* 0x41CD20 (thiscall, one argument: the pile; ret 4): virtual slot 8. The counter goes up by one when it is below
       8 - reservedRoomCount - GetHealth of the pile */
    void Slot8(game::simulation::CPile *pile);

    /* 0x41C630 (thiscall, one argument: the pile; ret 4): virtual slot 9, the attach. The word at +0x04 becomes the pile's id;
       the pile's roleType becomes 4, its words at +0x28 and +0x2A and its flag50 are cleared, and the state becomes 0. The
       interface attach is not called (unlike the other pile roles). */
    void Attach(game::simulation::CPile *pile);

    /* 0x41CB90 (thiscall, two arguments: the pile, the value; ret 8): virtual slot 12. In state 1, when GetHealth is above claimedItemCount
       and flag50 is clear: pile->0x41A690(GetHealth - claimedItemCount, value) and flag50 = 1 */
    void Slot12(game::simulation::CPile *pile, int value);

    /* 0x41CBE0 (thiscall, two arguments: the pile, the value; ret 8): virtual slot 13. In state 1, with GetHealth equal to claimedItemCount and
       flag50 set: pile->0x41A6F0(0, 0) and flag50 = 0. In state 2: pile->0x41A6F0(GetHealth, value) and flag50 = 0. Returns false. */
    uint8_t Slot13(game::simulation::CPile *pile, int value);

    /* 0x41C9B0 (thiscall, one argument: the pile; ret 4): virtual slot 16. pile->0x41A790(); in state 1, with a positive GetHealth
       and flag50 clear: pile->0x41A690(GetHealth, 0) and flag50 = 1 */
    void Slot16(game::simulation::CPile *pile);

    /* 0x41CA00 (thiscall, one argument: the pile; ret 4): virtual slot 17. pile->0x41A790(); in state 1 with flag50 set:
       pile->0x41A6F0(GetHealth, 0) and flag50 = 0; then pile->RegisterForLogicUpdate(1) */
    void Slot17(game::simulation::CPile *pile);

    /* 0x41C780 (thiscall, two arguments: the pile, the value; ret 8): virtual slot 2. In state 1 or 3 the entry of the pile's
       word +0x52 (CObjectList) gets 0x420300 with the pile's slot 15 result. In state 2 the entry's type word is read, the
       pile's slot 15 result is taken, and when the script manager's word +0x4A0 is positive the event 0x11 fires with
       (type word, slot 15 result, 1); then, when GetHealth - value equals claimedItemCount and flag50 is clear: pile->0x41A690(1, 0)
       and flag50 = 1 */
    void Slot2(game::simulation::CPile *pile, uint32_t value);

    /* 0x41C830 (thiscall, two arguments: the pile and an argument that is not read; ret 8): virtual slot 3. In state 1 the
       entry's object gets 0x43C490 with the slot 15 result; then, with GetHealth 0, Counter 0 and reservedRoomCount 0, flag50 is cleared
       (with pile->0x41A6F0(0, 0) when it was set), the state and the pileKind become 0. In state 4 with GetHealth not above 0,
       amountTaken, the state and the pileKind become 0. */
    void Slot3(game::simulation::CPile *pile, uint32_t ignored);

    /* 0x41C660 (thiscall, one argument: the pile; ret 4): virtual slot 10. In state 1 or 3 with flag50 clear, when the
       counter is not 0 the pile's sector object gets 0x49C6E0 (index, slot 15 result) when the entry's flag word has 0x1000;
       then the pile is registered for the logic update (0x1F). In state 2 the pile's sector object gets 0x49D980 when the
       entry qualifies and GetHealth - claimedItemCount is at least 1; then the registration. */
    void Slot10(game::simulation::CPile *pile);

    /* 0x41CC50 (thiscall, three arguments: the pile, cellA, cellB; ret 0xC): virtual slot 14. IPileRole::ReseatInCellList,
       then, when the entry of the pile's word +0x52 has type 0x22, its object gets 0x43A8D0 (pile, cellA, cellB). The
       original's eax at the return is not kept (void). */
    void Slot14(game::simulation::CPile *pile, uint32_t cellA, uint32_t cellB);

    /* 0x41C950 (thiscall, two arguments: the pile, the object id; ret 8): virtual slot 15. For a positive id whose entry has
       type 0x22, the entry's object gets 0x43B040 with the pile's id; in flag50 1 with a positive GetHealth: pile->0x41A6F0(
       GetHealth, 0) and flag50 = 0; then pile->0x41A320(3). The eax of 0x41A320 is the result (the original's tail is the
       call, so the result is returned, as IPileRole::Slot15 does). */
    uint32_t Slot15(game::simulation::CPile *pile, uint32_t id);

    /* 0x41CA50 (thiscall, two arguments: the pile, the value; ret 8, returns a byte): virtual slot 18. 0x41C050 with the pile
       and the value (the low byte of its result is returned); then the entry of the pile's word +0x52 gets 0x43AFD0 when its
       type is 0x22, or 0x43C3E0 when it is 0x21 (the pile's id, the slot 15 result, the value). */
    uint8_t Slot18(game::simulation::CPile *pile, uint32_t value);

    /* 0x41C4B0 (thiscall, one argument: the flags; ret 4): virtual slot 19, the scalar deleting destructor. The vtable becomes the
       interface's (0x41C4D0 stores 0x5C3708), then with bit 0 of the flags the block is freed through 0x5AFEF6. */
    CTradePileRole *ScalarDeleting(uint8_t flags);

    /* 0x41CB60 (thiscall, no arguments; ret 0): the state */
    uint32_t State();

    /* 0x41CB80 (thiscall, no arguments; ret 0): the counter */
    uint32_t Counter();

    /* 0x41CB70 (thiscall, one argument: the value; ret 4): sets the counter */
    void SetCounter(uint32_t value);

    /* 0x41CD50 (thiscall, three stack arguments: count, index, pile; ret 0xC; returns the amount taken). The index is not read. A null
       pile returns count. Else the amount is the pile's slot 10 value minus amountTaken; a nonpositive amount returns 0; amountTaken takes the
       amount (or the count when it is smaller) and that is returned. */
    int32_t TakeAmountFromPile(int32_t count, int32_t index, game::simulation::ObjectBase *pile);

    /* 0x41CAC0 (thiscall, one argument: the new state; ret 4): sets the state (+0x08). Leaving state 4 is not special, but entering
       it clears amountTaken first when the old state was 4. In state 1 or 3 the pile of the id at +0x04 (the sub-record of the object
       table) with flag50 set and an amount (slot 10) above its byte +0x46 gets pile->0x41A6F0(amount, 0) and flag50 = 0. In state 2
       the pile gets pile->0x41A690(1, 0) and flag50 = 1 when its amount is not 0 and flag50 is clear. The eax of the original at its
       ret is not reproduced (void). */
    void SetState(uint32_t value);

    /* 0x41CDA0 (thiscall, no arguments; ret 0): the field at +0x10 (amountTaken, cleared by the constructor) */
    uint32_t Field10();

    /* 0x41C5A0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. IPileRole::Dump, then ' ' 2 ' ', then
       state, counter and amountTaken as int, each between spaces */
    void Dump(msvc6::OStream &os);
    /* 0x41C4E0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IPileRole::LoadBase (0x41BE40) runs
       first; its unwind action is IPileRole::SetVtableOnly (0x4193D0). Then amountTaken is zeroed, the vptr is stored, and the version
       is read (0 throws; else the state and the counter are read as ints, and a version of 2 or more reads amountTaken too). */
    CTradePileRole *ConstructForLoad(msvc6::IStream &stream);

    /* the bytes after the IPileRole part (its 6 bytes) */
    char     pad6[2];
    uint32_t state;      /* +0x08: the trade state (State); 0 after the constructor and the attach, 1 to 4 in use */
    uint32_t counter;    /* +0x0C: the counter (Counter, SetCounter, slots 7 and 8, slot 4 requires 0) */
    uint32_t amountTaken;    /* +0x10: cleared by the constructor; read by Field10 (0x41CDA0) */
};

/* the class adds fields to IPileRole (which has fields), so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CTradePileRole, pad6) == 0x06, "pad6");
static_assert(offsetof(CTradePileRole, state) == 0x08, "state");
static_assert(offsetof(CTradePileRole, counter) == 0x0C, "counter");
static_assert(offsetof(CTradePileRole, amountTaken) == 0x10, "amountTaken");
#pragma clang diagnostic pop
static_assert(sizeof(CTradePileRole) == 0x14, "the trade role object is 0x14 bytes");

}
}
}

/* the hook entries (thiscall; the pile of the slots that take one is the stack argument, not this) */
void CC_THISCALL S4R_CTradePileRole_Construct(game::roles::piles::CTradePileRole *self);
int CC_THISCALL S4R_CTradePileRole_TypeId(game::roles::piles::CTradePileRole *self);
void CC_THISCALL S4R_CTradePileRole_Slot4(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CTradePileRole_Slot5(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CTradePileRole_Slot6(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CTradePileRole_Slot7(game::roles::piles::CTradePileRole *self, void *unused);
void CC_THISCALL S4R_CTradePileRole_Slot8(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CTradePileRole_Attach(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CTradePileRole_Slot12(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile, int value);
uint8_t CC_THISCALL S4R_CTradePileRole_Slot13(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile, int value);
void CC_THISCALL S4R_CTradePileRole_Slot16(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CTradePileRole_Slot17(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CTradePileRole_Slot2(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile, uint32_t value); /* 0x41C780 */
void CC_THISCALL S4R_CTradePileRole_Slot3(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile, uint32_t ignored); /* 0x41C830 */
void CC_THISCALL S4R_CTradePileRole_Slot10(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile); /* 0x41C660 */
void CC_THISCALL S4R_CTradePileRole_Slot14(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile, uint32_t cellA, uint32_t cellB); /* 0x41CC50 */
uint32_t CC_THISCALL S4R_CTradePileRole_Slot15(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile, uint32_t id); /* 0x41C950, ret 8 */
uint8_t CC_THISCALL S4R_CTradePileRole_Slot18(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile, uint32_t value); /* 0x41CA50 */
game::roles::piles::CTradePileRole *CC_THISCALL S4R_CTradePileRole_ScalarDeleting(game::roles::piles::CTradePileRole *self, uint8_t flags);
uint32_t CC_THISCALL S4R_CTradePileRole_State(game::roles::piles::CTradePileRole *self);
uint32_t CC_THISCALL S4R_CTradePileRole_Counter(game::roles::piles::CTradePileRole *self);
void CC_THISCALL S4R_CTradePileRole_SetCounter(game::roles::piles::CTradePileRole *self, uint32_t value);
int32_t CC_THISCALL S4R_CTradePileRole_TakeAmountFromPile(game::roles::piles::CTradePileRole *self, int32_t count, int32_t index, game::simulation::ObjectBase *pile); /* 0x41CD50, ret 0xC */
void CC_THISCALL S4R_CTradePileRole_SetState(game::roles::piles::CTradePileRole *self, uint32_t value); /* 0x41CAC0, ret 4 */
uint32_t CC_THISCALL S4R_CTradePileRole_Field10(game::roles::piles::CTradePileRole *self); /* 0x41CDA0 */
void CC_THISCALL S4R_CTradePileRole_Dump(game::roles::piles::CTradePileRole *self, void *stream); /* 0x41C5A0 */
game::roles::piles::CTradePileRole *CC_THISCALL S4R_CTradePileRole_ConstructForLoad(game::roles::piles::CTradePileRole *self, void *stream); /* 0x41C4E0 (ret 4; returns this) */

#endif
