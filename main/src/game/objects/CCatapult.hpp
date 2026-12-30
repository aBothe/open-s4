/* game/objects/CCatapult.hpp - the catapult base (RTTI CCatapult, primary vtable 0x5C9D58, derived from CVehicle; the mixin
   sub-object at +0xB0 is CCatapultMixin, vtable 0x5C9D40). The target index is the dword at +0xCC (the mixin reads it as
   mixin+0x1C). PARTIAL: the virtual slots 2, 3, 5, 27, 31, 33, 34, 35, 36, 47, 56 and 57 are rebuilt here; slot 1 (the debug dump, 0x463940) and the
   rest of the class are not. */
#ifndef S4R_CCATAPULT_HPP
#define S4R_CCATAPULT_HPP

#include "msvc6.h"
#include "game/objects/DrawRecord.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/objects/CWheeler.hpp"
#include "game/objects/CCatapultMixin.hpp"

namespace io::stream { class TextReader; class TextWriter; }

namespace game::simulation {

class CCatapult : public CWheeler {
public:
    /* The constructors, 0x463700 and 0x463850; the destructor body (0x463830) is only the vehicle's. */
    CCatapult(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished);
    explicit CCatapult(io::stream::TextReader &stream);

    /* The virtual table 0x5C9D58: what it changes of CWheeler's, then slot 57. */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;        /* 1: 0x463940 */
    void ClearSelectionMarks() override;                           /* 3: 0x463910 */
    DrawRecord *UpdateImage() override;                            /* 5: 0x463B00 */
    void ReactToEvent(game::tasks::CEntityEvent *event) override; /* 27: 0x463E20 */
    void VirtualSlot31(uint32_t argument) override;                /* 31: 0x463DD0 */
    void VirtualSlot33(uint32_t first, uint32_t second) override;  /* 33: 0x463DF0 */
    void VirtualSlot34(uint32_t first, uint32_t second) override;  /* 34: 0x463DE0 */
    uint32_t VirtualSlot35(uint32_t first, uint32_t second) override; /* 35: 0x4643B0 */
    void VirtualStepWalk() override;                               /* 36: 0x463F60 */
    void VirtualApplyCurrentRecord() override;                     /* 47: 0x463FE0 */
    void VirtualHandleObjectReached(uint32_t objectId) override;   /* 56: 0x464460 */
    virtual int VirtualConstantFour();                             /* 57: 0x463800 */

    /* 0x463700 (thiscall, seven stack arguments; ret 0x1C; returns this): the constructor of the catapult. Calls the base
       constructor 0x46DEA0 (thiscall, seven arguments, ret 0x1C; this is the CWheeler constructor, which stores the CWheeler vtable 0x5CB800 at +0; so the binary
       treats a catapult as a CWheeler. CWheeler adds no fields to CVehicle, so the layout is the same; the C++ base is still CVehicle. It calls
       0x468F60, another seven-argument ret 0x1C function, not identified) with the same seven arguments. Then:
       the mixin at +0xB0 is built by its constructor 0x47B320 (CWarriorBehavior::Construct, hooked, called by address);
       the bytes +0xC8 = 1, the dwords +0xCC = 0 and +0xD0 = 0; the vtable 0x5C9D58 at +0 and the mixin vtable 0x5C9D40 at
       +0xB0; the mixin's init 0x47B350 (CWarriorBehavior::Init, hooked; thiscall, three arguments: the object, -1, 0;
       ret 0xC); and when the low byte of the seventh argument is zero, Slot47 (0x463FE0). Argument names are guesses: the
       first is an id (-1 takes the base's other path, see 0x46DEA0), the others are only forwarded. The base's own
       exception cleanup (the unwind action 0x5B3DC0 = 0x45FA80, i.e. CVehicle::DestroyBase on this) is not reproduced,
       like the other constructors (C++ EH is left out). */

    /* 0x463DD0 (thiscall, one argument, not read; ret 4). Virtual slot 31 of CCatapult 0x5C9D58: clears the target index at +0xCC. */
    void ClearIndex(uint32_t unusedA);

    /* 0x463DE0 (thiscall, two arguments, not read; ret 8). Virtual slot 34 of CCatapult 0x5C9D58: clears the target index at
       +0xCC. The two arguments are not read. */
    void ClearIndexWithArgs(uint32_t unusedA, uint32_t unusedB);

    /* 0x463800 (thiscall, no arguments; ret 0; returns 4). Virtual slot 57 of CCatapult 0x5C9D58: the constant 4. Slot 33
       (0x463DF0, not rebuilt) reads it through the vtable at +0xE4 and uses the value in its arithmetic. The meaning of the
       constant is not known. */
    int ConstantFour();
    /* virtual slot 57 (ConstantFour) by hook name: the constant the catapult's ring searches and scales are built from */
    int CallConstantFour() { return reinterpret_cast<int (CC_THISCALL *)(CCatapult *)>(VFUNC(this, 57))(this); }

    /* 0x463810 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2 of CCatapult 0x5C9D58, the deleting
       destructor. The base body (0x463830, called in the original) stores the catapult vtable 0x5C9D58 at +0x00 and the mixin
       vtable 0x5C9D40 at +0xB0, then jumps to CVehicle::DestroyBase (0x469250). Then bit 0 of the flags frees the object. */
    CCatapult *DeletingDestructor(uint32_t flags);
    /* 0x463830 (thiscall, no arguments; ret 0): the base body of the destructor. Stores the vtable 0x5C9D58 at +0x00 and the mixin
       vtable 0x5C9D40 at +0xB0, then CVehicle::DestroyBase (the original jumps there). */
    void DtorBody();

    /* 0x463B30 (thiscall, no arguments; ret 0): takes a load from the neighbour pile found by FindOwnedNeighbour (0x4640D0).
       Does nothing when the byte at +0xC8 is zero or the byte at +0x6B is not below the dword at [+0x60]+0x54. Otherwise the
       pile's free count (its amount byte at +0x45 less the byte at +0x46) times the class constant (virtual slot 57) is divided by
       that constant; when that exceeds the room (the dword at [+0x60]+0x54 less the byte at +0x6B), the room is divided instead.
       The result is taken from the pile by CPile::TakeAmount (0x41A560), and the byte at +0x6B grows by the constant times the
       result (its low byte). The name is a guess from the take. */
    void LoadFromNeighbourPile();

    /* 0x463BF0 (thiscall, no arguments; ret 0; not a virtual slot; the net command dispatch calls it, see CNetInputProcessor).
       Does nothing when the target index at +0xCC is not zero, or when the byte at +0x6B (ammoCount) is not below the dword at
       the record's +0x54 (ammoCapacity54, unsigned compare). Otherwise the target index becomes the result of 0x463C20
       (thiscall, no arguments, ret 0, not rebuilt: the target search, called by address). The name is a guess. */
    void AcquireTarget();

    /* 0x463C20 (thiscall, no arguments; ret 0; returns eax: the id of the target, or 0). The target search of AcquireTarget. The
       warrior record (typeData, +0x60) gives the owner reference (+0x50) for 0x4A1BA0 (CEcoSectorManager::FindNearestPile) with the player and this position;
       the found object's value (virtual slot 10) times this class constant (slot 57) is compared with the room (ammoCapacity54 less
       the byte at +0x6B) and the smaller is taken, then 0x4BBCB0 (not rebuilt, cdecl) gives a record with the output word, which is
       scaled by slot 57 and taken as a limit when smaller. A record of kind type 1 gets CPile::AddEntry (1, 2) on the found object and
       slot 41 with its id; then event 0xB goes to the record through slot 20 (data0 the limit divided by slot 57, data1 the found id,
       data2 this id). Returns the record's id. The name is a guess. */
    uint32_t FindTargetInRange();

    /* 0x4643B0 (thiscall, two arguments, not read; ret 8): virtual slot 35 of CCatapult 0x5C9D58. Walks six cells of the
       ring 0x66E6EC (signed x and y offsets, indexed from the byte at +0x44 modulo 6) around the position at +0x18 and returns
       the packed position (y << 16) + x of the first cell that is empty or holds an object whose kind byte is not zero; 0
       when the walk finds none. The grid is the one at 0x681E08, with the width at 0x6829A8. */
    uint32_t FindNeighbourCell(uint32_t unusedA, uint32_t unusedB);

    /* 0x463910 (thiscall, no arguments; ret 0). Virtual slot 3 of CCatapult 0x5C9D58. Calls virtual slot 0 of the mixin at +0xB0
       (ecx = the mixin; arguments: this, the dword at +0xBC, the dword at +0xC0), then CVehicle::SetTypeRecordAndRegister
       (0x469980) on this. The name is a guess: the first call is the mixin's shared slot 0, the second the vehicle's slot 3. */
    void Slot3();

    /* 0x463FE0 (thiscall, no arguments; ret 0). Virtual slot 47 of CCatapult 0x5C9D58. Calls ApplyRecord(null) (0x46A3B0). Then,
       when the byte at +0x6C is not zero and the 24-byte entry before (+0x8C, index count-1) is not null, the entry's kind byte
       (+4) picks: 6 -> the mixin's slot 0 with (this, position, 0x200000); 7 -> (this, position, 0x100000); 8 -> first the
       entry's words +0xA and +0xC are set from the dword at +0x18 when either is negative, then the same call with 0x100000;
       otherwise the mixin's slot 0 with (this, -1, 0). Position = (word +0xC << 16) + word +0xA (signed). Finally the virtual
       slot 36 (0x463F60, not rebuilt) runs on this. */
    void Slot47();

    /* 0x463AA0 (thiscall, no arguments; ret 0; not a virtual slot). Returns 0 when the record at +0x60 is null or its dword at
       +0x30 is zero. Else q = (7 * slot 10 of this) / (dword +0x30) (unsigned); the result is the dword at 0x62C1F0 + 4 * (7 - q)
       when q <= 7, else the entry 0. The name is a guess: it is a table lookup by a ratio. */
    uint32_t RatioTableEntry();

    /* 0x4639F0 (thiscall, no arguments; ret 0; not a virtual slot). Returns 0 when the record at +0x60 is null. With the low
       nibble of the byte at +0x20 equal to 1: n = dword 0x5D78AC->+8 (1 when not positive), w = the high nibble, c = 40 * n,
       r = 0x4B72F0(w) clamped to c; q = (4 * r) / c. Else q = (4 * byte +0x6B) / (dword record +0x54). Both: the entry at
       0x62C1DC + 4 * (4 - q) when q <= 4, else entry 0. The name is a guess. */
    uint32_t LevelTableEntry();

    /* 0x4642F0 (thiscall, two stack arguments x and y; ret 8; returns al 1 on a hit, else 0). The ring scan of the warship's
       0x46D570 with the mixin at +0xB0: walks the ring table 0x66E6EC for entries 0 to the word 0x66E5C6 inclusive around (x, y);
       a cell in the grid with a non-zero word gives a table entry (0x738A4C) that the mixin's test 0x47D3B0 (not rebuilt) takes,
       then the mixin's slot 0 runs with (this, the cell word, 0x700000). Its only caller is ConvertEventIntoGoal. */
    uint8_t ScanRingCells(uint32_t x, int32_t y);

    /* 0x463B00 (thiscall, no arguments; ret 0). Virtual slot 5 of CCatapult 0x5C9D58. Calls CWheeler::StepAndDraw (0x46E5E0, the
       address of the rebuilt function) on this. When the bit 0x200 of the dword at +0x14 is set, stores the low byte of
       RatioTableEntry() at 0x732CAC and of LevelTableEntry() at 0x732CAD. Returns the address 0x732C98. */
    DrawRecord *StepAndDraw();

    /* 0x46E780 (thiscall, one argument not read; ret 4; not a virtual slot). Calls the virtual slot 10 of this; when its result is
       below the dword at +0x30 of the record at +0x60, adds the byte at 0x732BB0 to the byte at +0x21. The name is a guess. */
    void AccumulateStep(uint32_t unusedA);

    /* 0x463F60 (thiscall, no arguments; ret 0; virtual slot 36, the per-tick routine called by Slot47). It reads the counter
       object at the global 0xA32A04 (dword +0x20, edi) and the global 0x5CB7F8. When the dword at +0xD0 plus the global is
       below edi, it calls LoadFromNeighbourPile, then FindNearbyWord0C17, and when that id is non-zero AccumulateStep(id);
       then it stores edi at +0xD0. Afterwards it calls the virtual slot 51 and computes flags: 0 or 2 by its result, plus 1
       when edi is below the dword at +0x70. When the bit 0x8000 of +0x14 is clear, it calls 0x47BC10 on the mixin (+0xB0)
       with (this, edi, flags). The name is a guess. */
    void Slot36();

    /* 0x463DF0 (thiscall, two stack arguments; ret 8; virtual slot 33). It takes the class constant (virtual slot 57, 4) and
       multiplies its low byte by the low byte of the second argument; the first argument is not read. It clears the dword at
       +0xCC and adds the product to the byte at +0x6B. The name is a guess. */
    void Slot33(uint32_t unusedA, uint32_t factor);

    /* 0x463E20 (thiscall, one argument: the entity event; ret 4). Virtual slot 27 of CCatapult 0x5C9D58, the class's
       ConvertEventIntoGoal (the name of slot 27 in game/tasks/CEntityEvent.hpp). Only an event 0x11 with type 0xD is handled: its
       position (data1, x in the low word, y in the high word) goes to ScanRingCells (0x4642F0, rebuilt; a position test). When that returns false and the target index at +0xCC is above zero, the object in the table
       CObjectList at that index with kind 1 gets: 0x449050 (CDonkeyRole::SetTargetPos, ecx = the pointer at its +0x64, the packed
       position) when its word +0xC is 0x3C; and when its word +0xC is 1, the event {vtable 0x5C2524, event 9, type 0, data0 = the
       word at +8 of this, data1 = the high word of the dword at 0x9040FC + 20 * cell, data2 = 0} through its virtual slot 20, then
       the target index is cleared. Last, the base handler 0x46E230 (thiscall, one argument: the event; ret 4; the CVehicle part,
       see CCart::HandleEvent) runs with the event, unless the position test returned true. The names are guesses from the uses. */
    void ConvertEventIntoGoal(game::tasks::CEntityEvent *entityEvent);

    /* 0x464460 (thiscall, one argument: the object id; ret 4). Virtual slot 56 of CCatapult 0x5C9D58. Calls CCart::HandleObjectReached
       (0x46E100, the CCart vtable slot 56, called by address with the id). Then, when the dword at +0xA8 and the target index at
       +0xCC are both above zero and the object at that index (CObjectList) has kind 1: the cell of the position at +0x18 (cell
       table 0x681DFC, width 0x6829A8) gives the entry at 0x9040FC + 20 * cell; its high word is data1 of the event {vtable 0x5C2524,
       event 9, type 0, data0 = the word at +8 of this, data1, data2 = 0}, which goes to the object's virtual slot 20. Last, the
       target index at +0xCC is cleared. The name is a guess. The meaning of the dword at +0xA8 is not known. */
    void Slot56(uint32_t objectId);
    /* 0x463940 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The wheeler record (CWheeler::Write,
       0x46E030, called on this), then ' ' 1 ' ', then the mixin's byte at +0xC8 (bool), the target index at +0xCC and the dword
       at +0xD0 (ints), each as ' ' value ' '. */
    void Dump(io::stream::TextWriter &os);

    /* 0x463850 (thiscall, one argument: the stream; ret 4; returns this): the load constructor, the partner of Dump. The base
       load CWheeler::ConstructForLoad (0x46DF80) runs first; then the mixin's constructor 0x47B320, the vtables 0x5C9D58 at +0 and
       0x5C9D40 at +0xB0, a version dword that must be 1 (else ThrowInvalidEntityVersion), the bool at +0xC8, the int at +0xCC and
       the int at +0xD0. The unwind action after the base load is CVehicle::DestroyBase (0x5B3DE0 -> 0x45FA80), kept with an
       UnwindGuard. */

    CCatapultMixin mixin;      /* +0xB0 */
    uint32_t lastTickD0;       /* +0xD0: the tick Slot36 last loaded at */
};
static_assert(offsetof(CCatapult, objectIdA8) == 0xA8, "objectIdA8");
static_assert(offsetof(CCatapult, mixin) == 0xB0, "mixin");
static_assert(offsetof(CCatapult, lastTickD0) == 0xD0, "lastTickD0");
static_assert(sizeof(CCatapult) == 0xD4, "the catapult object is 0xD4 bytes");

}

game::simulation::CCatapult *CC_THISCALL S4R_CCatapult_Construct(game::simulation::CCatapult *self, int32_t x, uint32_t y, uint32_t player,
                                                                 uint32_t id, uint32_t type, uint32_t heading, uint32_t finished);
void CC_THISCALL S4R_CCatapult_ClearIndex(game::simulation::CCatapult *self, uint32_t unusedA);
void CC_THISCALL S4R_CCatapult_ClearIndexWithArgs(game::simulation::CCatapult *self, uint32_t unusedA, uint32_t unusedB);
int CC_THISCALL S4R_CCatapult_ConstantFour(game::simulation::CCatapult *self);
game::simulation::CCatapult *CC_THISCALL S4R_CCatapult_DeletingDestructor(game::simulation::CCatapult *self, uint32_t flags);
void CC_THISCALL S4R_CCatapult_DtorBody(game::simulation::CCatapult *self); /* 0x463830 (thiscall, ret 0) */
void CC_THISCALL S4R_CCatapult_LoadFromNeighbourPile(game::simulation::CCatapult *self);
void CC_THISCALL S4R_CCatapult_AcquireTarget(game::simulation::CCatapult *self); /* 0x463BF0 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CCatapult_FindTargetInRange(game::simulation::CCatapult *self); /* 0x463C20 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CCatapult_FindNeighbourCell(game::simulation::CCatapult *self, uint32_t unusedA, uint32_t unusedB);
void CC_THISCALL S4R_CCatapult_Slot3(game::simulation::CCatapult *self);
void CC_THISCALL S4R_CCatapult_Slot47(game::simulation::CCatapult *self);
uint32_t CC_THISCALL S4R_CCatapult_RatioTableEntry(game::simulation::CCatapult *self);
uint32_t CC_THISCALL S4R_CCatapult_LevelTableEntry(game::simulation::CCatapult *self);
game::simulation::DrawRecord *CC_THISCALL S4R_CCatapult_StepAndDraw(game::simulation::CCatapult *self);
void CC_THISCALL S4R_CCatapult_AccumulateStep(game::simulation::CCatapult *self, uint32_t unusedA);
void CC_THISCALL S4R_CCatapult_Slot36(game::simulation::CCatapult *self);
void CC_THISCALL S4R_CCatapult_Slot33(game::simulation::CCatapult *self, uint32_t unusedA, uint32_t factor);
void CC_THISCALL S4R_CCatapult_ConvertEventIntoGoal(game::simulation::CCatapult *self, game::tasks::CEntityEvent *entityEvent);
void CC_THISCALL S4R_CCatapult_Slot56(game::simulation::CCatapult *self, uint32_t objectId);
uint8_t CC_THISCALL S4R_CCatapult_ScanRingCells(game::simulation::CCatapult *self, uint32_t x, int32_t y); /* 0x4642F0 (ret 8) */

void CC_THISCALL S4R_CCatapult_Dump(game::simulation::CCatapult *self, void *stream); /* 0x463940 (thiscall, ret 4) */
game::simulation::CCatapult *CC_THISCALL S4R_CCatapult_ConstructForLoad(game::simulation::CCatapult *self, io::stream::TextReader *stream); /* 0x463850 (ret 4) */

#endif
