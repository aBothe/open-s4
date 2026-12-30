/* game/objects/CVehicle.hpp - a vehicle of the map (a ship, a catapult or a cart family object): the shared damage slot 8 (0x46AAD0).
   The vehicle is a MovingEntity (RTTI: CVehicle derives from IMovingEntity); its damage is the distance-based amount of the hit (see CVehicle::TakeDamage), taken from
   the health by ObjectBase::SubHealth. The vehicle families have their own vtables (CCatapult 0x5C9D58..., CWarShip 0x5CB250,
   CVehicle 0x5CA9AC); slot 8 of CVehicle 0x5CA9AC is this function. The other vehicle classes are not rebuilt yet. */
#ifndef S4R_CVEHICLE_HPP
#define S4R_CVEHICLE_HPP

#include "game/objects/SelectionMark.hpp"
#include "msvc6.h"
#include "game/objects/DrawRecord.hpp"
#include "msvc6_vector.h"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/objects/ObjectIdList.hpp"
#include "game/objects/VehicleTypeData.hpp"
#include "game/tasks/CEntityTask.hpp"

namespace game::simulation {

class CVehicle : public MovingEntity {
public:
    /* The constructors, 0x468F60 and 0x469300. The class is abstract: only the derived classes run them. */
    CVehicle(int32_t x, int32_t y, uint32_t player, uint32_t id, uint32_t type, int32_t heading, uint32_t finished);
    explicit CVehicle(io::stream::TextReader &stream);
    /* the body of the base destructor, 0x469250 (DestroyBase) */
    ~CVehicle() override;

    /* The virtual table 0x5CA9AC in its slot order. Slots 0, 6, 7, 9 to 15, 17, 18 and 22 stay ObjectBase's. The overrides
       call the members below, which the hooks call as well. */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;       /* 1: 0x469610 */
    void ClearSelectionMarks() override;                          /* 3: 0x469980 */
    void EntitySlot4() override;                                  /* 4: 0x469C70 */
    DrawRecord *UpdateImage() override = 0;                       /* 5 */
    void ApplyDamage(int amount) override;                        /* 8: 0x46AAD0 */
    void EntitySlot16(int value) override;                        /* 16: 0x46AA40 */
    void RegisterCellIfFlagged() override;                        /* 19: 0x4699D0 */
    uint32_t ReceiveEvent(void *event) override;                  /* 20: 0x471130 */
    unsigned EntitySlot21() override;                             /* 21: 0x46AA80 */
    unsigned EntitySlot23(int value) override;                    /* 23: 0x46AA90 */
    unsigned EntitySlot24(int value) override;                    /* 24: 0x46AAB0 */
    void TickLogic() override;                                    /* 25: 0x46A1C0 */
    void ReactToEvent(game::tasks::CEntityEvent *event) override; /* 27: 0x46A8F0 */
    virtual bool VirtualTestKind();                               /* 29: 0x46AA00 */
    virtual void VirtualSlot30(uint32_t first, uint32_t second);  /* 30: 0x469D80 */
    virtual void VirtualSlot31(uint32_t argument);                /* 31: 0x469D90 */
    virtual uint32_t VirtualSlot32(uint32_t argument);            /* 32: 0x469D70 */
    virtual void VirtualSlot33(uint32_t first, uint32_t second);  /* 33: 0x469DA0 */
    virtual void VirtualSlot34(uint32_t first, uint32_t second);  /* 34: 0x469DB0 */
    virtual uint32_t VirtualSlot35(uint32_t first, uint32_t second); /* 35: 0x4674B0 */
    virtual void VirtualStepWalk();                               /* 36: 0x46A950 */
    virtual void VirtualSlot37(uint32_t argument);                /* 37: 0x469220 */
    virtual void VirtualSlot38() = 0;                             /* 38 */
    virtual void VirtualAddByte6B(uint32_t amount);               /* 39: 0x469E50 */
    virtual void VirtualRelinkRoleAndNotify();                    /* 40: 0x469AF0 */
    virtual void VirtualAppendOwnIdNode(uint32_t argument);       /* 41: 0x46AA20 */
    virtual void VirtualNotifyListSlot20(uint32_t argument);      /* 42: 0x46AA60 */
    virtual void VirtualSetField14Bit2000();                      /* 43: 0x4637C0 */
    virtual void VirtualClearField14Bit2000();                    /* 44: 0x4637D0 */
    virtual void VirtualSlot45(uint32_t argument);                /* 45: 0x45FA20 */
    virtual void VirtualDrawSprite();                             /* 46: 0x469DC0 */
    virtual void VirtualApplyCurrentRecord() = 0;                 /* 47 */
    virtual void VirtualSlot48(uint32_t argument);                /* 48: 0x45FA30 */
    virtual void VirtualRegisterCell(uint32_t position) = 0;      /* 49 */
    virtual void VirtualUnregisterCell(uint32_t position) = 0;    /* 50 */
    virtual uint32_t VirtualHasByte6B();                          /* 51: 0x469E20 */
    virtual uint32_t VirtualReadByte6B();                         /* 52: 0x469E30 */
    virtual uint32_t VirtualSlot53();                             /* 53: 0x469E40 */
    virtual void VirtualMove(uint32_t argument) = 0;              /* 54 */

    /* what the constructors do after their base, without the vptr; the hooks of the two base constructors run them too */
    void InitialiseCreated(int32_t x, int32_t y, uint32_t player, uint32_t id, uint32_t type, int32_t heading, uint32_t finished);
    void InitialiseLoaded(io::stream::TextReader &stream);

    /* 0x46AAD0 (thiscall, one argument: the amount of the hit; ret 4): virtual slot 8. A hit with an amount above the
       vehicle's cap (the int at +0x34 of the type data at +0x60) takes half of the excess (at least 1) from the health.
       When the health is then zero, the event 0x5B is sent at the position of the vehicle through the event manager at
       0xA32A28 (its +0x24 object, slot 4; the event's meaning is not named yet). */
    void TakeDamage(int amount);

    /* 0x467D30 (thiscall, no arguments; ret 0): the sprite frame of the vehicle's health. The health (virtual slot 10, the
       health getter) times 7, divided by the dword at +0x30 of the type data (the name is a guess from its use: the maximum
       health); the frame is entry 7 - q of kHealthFrames (0x51 .. 0x58). A type without a
       divisor (no type data or a zero dword) gives 0. A health above the divisor gives q > 7: the original
       reads below the table, the rebuild gives 0. Called by the ferry and transport step slots and by 0x467600 (the ship step). */
    int HealthFrame();

    /* 0x467D00 (thiscall, one stack argument; ret 4): the id that 0x467C70 found, pushed by its callers; not read. When the
       health (virtual slot 10) is below the dword at +0x30 of the type data, the health (+0x21) goes up by the byte at 0x731ED8.
       See CVehicle.cpp for the null type data case. */
    void AddHealthStep(uint32_t foundId);

    /* 0x467C70 (thiscall, no arguments; ret 0): the id of the first object near the vehicle's cell (a table of 593 neighbour
       offsets) that is of kind 8 with word0C 0x1F, or 0. The vehicle's callers push this id to AddHealthStep. See CVehicle.cpp. */
    uint32_t FindNearbyMarkedObject();

    /* 0x4640D0 (thiscall, no arguments; ret 0): the id of a neighbour of the vehicle's cell that the vehicle's owner
       reference matches, or 0. It returns 0 when the low nibble of the byte at +0x20 is 1. Otherwise it walks the 91 pairs of
       the offset table at 0x5F8130 (dx, dy as signed bytes, 4-byte stride), takes the cell word of the grid 0x6829A4 when both
       coordinates are below the width (0x6829A8), and accepts the id when the helper 0x402DB0 returns it (kind 0x10),
       the object's virtual slot 15 equals the dword at [+0x60]+0x50 and its virtual slot 10 returns more than 0. */
    uint32_t FindOwnedNeighbour();

    /* 0x46E6F0 (thiscall, no arguments; ret 0): the id of the first object of a neighbour scan of the vehicle's cell. The scan walks the 465 pairs of the offset table at 0x5F8130 (dx at 4k, dy at 4k + 1, signed bytes), reads the cell word of the grid 0x681E08 (width 0x6829A8) when both coordinates are below the width, calls the cdecl helper 0x402D90 on a non-zero cell word, and returns the first id whose object has word +0x0C equal to 0x17. Else 0. What the value 0x17 means is not established. */
    uint32_t FindNearbyWord0C17();

    /* 0x46A020 (thiscall, no arguments; ret 0): advances the vehicle's motion by the time since the last call (the clock is
       the dword at +0x20 of the object at 0xA32A04, kept at +0x2C of the vehicle). Only the kinds 6, 16 and 17 (the byte at
       +0x67) move: kind 16 keeps the remainder of its step counter at +0x24; kinds 6 and 17 step the position through
       0x479FF0, after the move 0x46A160 has run for a vehicle whose byte at +0x65 is set. The move of
       kinds 6 and 17 depends on the flag 0x40000 of the state dword at +0x14. */
    void AdvanceMotion();

    /* virtual slot dispatch by hook name (see ObjectBase::CallSubHealth): the vehicles' slots 16 NotifyObjectReleased, 31 NoOpSlot31,
       36 StepWalk, 37 NoOpSlot37, 40 RelinkRoleAndNotify, 41 AppendOwnIdNode, 43 and 44 the 14-bit-2000 flag, 46 DrawSprite,
       47 ApplyCurrentRecord (the subclasses' override; CVehicle has none), 51 HasByte6B */
    void CallNotifyObjectReleased(uint32_t id) { reinterpret_cast<void (CC_THISCALL *)(CVehicle *, uint32_t)>(VFUNC(this, 16))(this, id); }
    void CallNoOpSlot31(uint32_t unusedA) { reinterpret_cast<void (CC_THISCALL *)(CVehicle *, uint32_t)>(VFUNC(this, 31))(this, unusedA); }
    void CallStepWalk() { reinterpret_cast<void (CC_THISCALL *)(CVehicle *)>(VFUNC(this, 36))(this); }
    void CallNoOpSlot37(uint32_t unusedA) { reinterpret_cast<void (CC_THISCALL *)(CVehicle *, uint32_t)>(VFUNC(this, 37))(this, unusedA); }
    void CallRelinkRoleAndNotify() { reinterpret_cast<void (CC_THISCALL *)(CVehicle *)>(VFUNC(this, 40))(this); }
    void CallSetField14Bit2000() { reinterpret_cast<void (CC_THISCALL *)(CVehicle *)>(VFUNC(this, 43))(this); }
    void CallClearField14Bit2000() { reinterpret_cast<void (CC_THISCALL *)(CVehicle *)>(VFUNC(this, 44))(this); }
    /* vtable slot 35 (thiscall, two stack arguments (a, b); ret 8; returns the dword in eax). Overridden by CCart, CCatapult
       and CFerryShip, so it is called through the vtable. Named Call<Name> because GetPositionPacked is the base's body. */
    uint32_t CallGetPositionPacked(uint32_t a, uint32_t b) { return reinterpret_cast<uint32_t (CC_THISCALL *)(CVehicle *, uint32_t, uint32_t)>(VFUNC(this, 35))(this, a, b); }
    void CallDrawSprite() { reinterpret_cast<void (CC_THISCALL *)(CVehicle *)>(VFUNC(this, 46))(this); }
    void CallApplyCurrentRecord() { reinterpret_cast<void (CC_THISCALL *)(CVehicle *)>(VFUNC(this, 47))(this); }
    uint32_t CallHasByte6B() { return reinterpret_cast<uint32_t (CC_THISCALL *)(CVehicle *)>(VFUNC(this, 51))(this); }
    /* vtable slot 54 (thiscall, one stack argument, the walk result; ret 4): the kinds' bodies apply it as a move (CCart::ApplyDirection,
       CShip::MoveToNeighbour), the base slot is pure. Overridden, so it is called through the vtable. */
    void CallMoveByWalkResult(uint32_t walkResult) { reinterpret_cast<void (CC_THISCALL *)(CVehicle *, uint32_t)>(VFUNC(this, 54))(this, walkResult); }

    /* 0x469250 (thiscall, no arguments; ret 0): the base destructor body of the vehicles (CVehicle vtable 0x5CA9AC). It
       sets the vtable, erases every node of the list at +0x98 (the erase 0x420500 per node; the sentinel at
       +0x9C, the size at +0xA0), frees the sentinel and the buffer at +0x8C (the free 0x5AFEF6), clears +0x8C..+0x96, and
       then runs the MovingEntity base destructor (0x479CD0). The original's SEH frame is left out: nothing in
       the body throws. */
    void DestroyBase();
    /* 0x468F60 (thiscall, seven stack arguments; ret 0x1C; returns this): the base constructor of a new vehicle (CShip, CWheeler).
       With `finished` (its low byte) not 0 the counters are reset and the object is registered for the logic update; otherwise
       flags of an unfinished vehicle are set. A heading of -1 takes a random one. Not a C++ constructor. */
    /* 0x469300 (thiscall, one argument: the stream; ret 4; returns this): the base load constructor of a vehicle from a save.
       A version of 0 reads nothing more. */

    /* 0x469610 (thiscall, one argument: the stream; ret 4): the save side of the vehicle base, the mirror of 0x469300. It
       writes the MovingEntity part (MovingEntity::Write, 0x479EC0), the list at +0x98 (game::simulation::WriteObjectIds, 0x47A480), then the version 2,
       the bytes +0x64..+0x6D, the dword +0x70, the global bool 0x731EF4, the bytes +0x74..+0x77, the words +0x78..+0x80,
       the float bits at +0x84 (0x460900, io::stream::TextWriter::OutFloatBits), the byte +0x45, the count of the CEntityTask list (+0x8C..+0x90,
       0x18 bytes each, written through the element's virtual slot 1) and the word +0x6E. Every value is written as
       ' ' value ' ' (the two spaces between values are the original's). The float is between the closing space of the
       word at +0x80 and the opening space of the byte at +0x45. */
    void Write(io::stream::TextWriter &stream);

    /* 0x46AA80 (thiscall, no arguments; ret 0): virtual slot 21 of the vehicle. The word at +0x6E (the flags Write writes last). */
    unsigned GetFlags6E();

    /* 0x46AA90 (thiscall, one argument; ret 4): virtual slot 23. ORs the low word of the argument into the word at +0x6E and
       returns the new word. */
    unsigned SetFlags6E(unsigned bits);

    /* 0x46AAB0 (thiscall, one argument; ret 4): virtual slot 24. Clears the low word of the argument from the word at +0x6E
       and returns the new word. */
    unsigned ClearFlags6E(unsigned bits);

    /* 0x46AA00 (thiscall, no arguments; ret 0): virtual slot 29. True when the kind byte (+0x67) is 0x11 or 0 and the bit
       0x2000000 of the state dword (+0x14) is set; the name says only what it tests. */
    bool TestKindAndFlag2000000();

    /* 0x46A250 (thiscall; ret 4): sets the graphics job to the argument's low word (+0x26) and clears the frame (+0x24) and
       the byte +0x68; the byte +0x69 becomes the frame count of the job from GfxFrames30 (0x586100) on the graphics object
       0xA32A1C, with a = the low nibble of the byte +0x20. */
    void SetGfxJob(unsigned job);

    /* 0x4637C0 (thiscall; ret 0; virtual slot 43 of CVehicle, shared by the ship and ferry vtables): sets bit 0x2000 of the
       object's field14 (+0x14). The name is a guess. */
    void SetField14Bit2000();
    /* 0x4637D0 (thiscall; ret 0; virtual slot 44 of CVehicle): clears bit 0x2000 of field14 (+0x14). The name is a guess. */
    void ClearField14Bit2000();

    /* 0x46AA20 (thiscall, one argument; ret 4): virtual slot 41 of CVehicle (CCart shares it). Appends a node to the list at +0x98
       through 0x47A0E0 (not rebuilt, called by address) with the object's id (+0x08) and the argument. The name is a guess. */
    void AppendOwnIdNode(uint32_t arg);
    /* 0x46AA60 (thiscall, one argument; ret 4): virtual slot 42 of CVehicle (CCart shares it). The list at +0x98 gets the
       argument through NotifyObjectIdsSlot20 (0x47A240, rebuilt). The name is a guess. */
    void NotifyListSlot20(uint32_t arg);
    /* 0x469DC0 (thiscall, no arguments; ret 0): the vehicle base's draw routine, virtual slot 46 of CVehicle. Picks the entry
       of the table at 0x5CA870 (20 bytes, by self[+0x66] & 0x7F), takes the job from the type data (+0x1C, or +0x20 + word0 - 1),
       draws through 0x586600 (S4R_GfxGetImage30) and clears 0x732CA4. CCart::DrawSprite is the cart's own version (it also adds
       the work offset). The name is a guess. */
    void DrawSprite();

    /* the steps that the StepAndDraw of the moving classes (ship, cart, wheeler) share */
    void BeginDraw();                                        /* the screen-value recording, then AdvanceMotion */
    void StoreMoverRecord(DrawRecord &record, uint8_t drawKind) const; /* the owner's colour, direction, step, kind, visibility */
    void StoreProgress(DrawRecord &record) const;            /* 0xFFFE minus progressStepPerDelivery times countedDeliveries */
    void MarkSelection(DrawRecord &record, SelectionMark selected, SelectionMark selectedAux) const; /* the second kind byte */
    /* 0x469E30 (thiscall, no arguments; ret 0): virtual slot 52 of CVehicle. Returns the byte at +0x6B (in the pad +0x6A..+0x6D;
       the field has no name yet). The name is a guess. */
    uint32_t ReadByte6B();
    /* 0x469E20 (thiscall, no arguments; ret 0): virtual slot 51 of CVehicle. Returns 1 when the byte at +0x6B is nonzero, else 0.
       The name is a guess. */
    uint32_t HasByte6B();
    /* 0x469E40 (thiscall, no arguments; ret 0): virtual slot 53 of CVehicle. Decrements the byte at +0x6B when it is above zero.
       The name is a guess. */
    void DecrementByte6B();
    /* 0x469E50 (thiscall, one stack argument; ret 4): virtual slot 39 of CVehicle. When the argument is positive, adds it to
       the byte at +0x6B and caps the sum at the dword at +0x54 of the type data (typeData). The name is a guess. */
    void AddByte6B(uint32_t amount);
    /* 0x469220 (thiscall, one stack argument; ret 4): virtual slot 37 of CVehicle. The body is empty: the argument is not read
       and nothing changes. The name only says it is a no-op; the slot's purpose is not known. */
    void NoOpSlot37(uint32_t unusedA);
    /* 0x4674B0 (thiscall; ret 8): virtual slot 35 of CVehicle. Returns the packed map position (+0x18) as a dword.
       The two stack arguments are not read by the body; ret 8 pops them. */
    int GetPositionPacked(uint32_t unusedA, uint32_t unusedB);
    /* 0x469D70 (thiscall, one stack argument; ret 4): virtual slot 32 of CVehicle. The body is empty: the argument is not read
       and nothing changes. The name only says it is a no-op; the slot's purpose is not known. */
    void NoOpSlot32(uint32_t unusedA);
    /* 0x469D60 (thiscall, no arguments; ret 0; eax = 1): an empty stub with no caller in the image, between the no-op slots 32
       (0x469D70) and 30 and 31. The name only says what it returns; the purpose is not known. */
    uint32_t ReturnsOneUnreferenced();
    /* 0x469D80 (thiscall, two stack arguments; ret 8): virtual slot 30 of CVehicle. The body is empty: the arguments are not read
       and nothing changes. The name only says it is a no-op; the slot's purpose is not known. */
    void NoOpSlot30(uint32_t unusedA, uint32_t unusedB);
    /* 0x469D90 (thiscall, one stack argument; ret 4): virtual slot 31 of CVehicle. The body is empty: the argument is not read
       and nothing changes. The name only says it is a no-op; the slot's purpose is not known. */
    void NoOpSlot31(uint32_t unusedA);
    /* 0x469DA0 (thiscall, two stack arguments; ret 8): virtual slot 33 of CVehicle. The body is empty: the arguments are not read
       and nothing changes. The name only says it is a no-op; the slot's purpose is not known. */
    void NoOpSlot33(uint32_t unusedA, uint32_t unusedB);
    /* 0x469DB0 (thiscall, two stack arguments; ret 8): virtual slot 34 of CVehicle. The body is empty: the arguments are not read
       and nothing changes. The name only says it is a no-op; the slot's purpose is not known. */
    void NoOpSlot34(uint32_t unusedA, uint32_t unusedB);
    /* 0x4699D0, slot 19: with bit 25 of field14 the table registration (0x526010) follows; no arguments, ret 0 */
    void RegisterIfFlag25();
    /* 0x469AF0, slot 40 (the name is a guess): moves the vehicle to the other bucket of the table at 0x731EF8 (see
       CVehicle.cpp), re-registers it, calls the virtual slot 47 and counts it; for the human player's vehicles a role
       message follows (0x4F5D40), or the debug report for a kind outside 1..4 (0x4F69B0). No arguments; ret 0. */
    void RelinkRoleAndNotify();
    /* 0x469230, slot 2 (the name is a guess): the deleting destructor. The base destructor (0x469250, not rebuilt) runs
       on this; with bit 0 of the one argument the object is freed (0x5AFEF6). Returns this; ret 4. */
    game::simulation::CVehicle *DeletingDestructor(unsigned flags);
    /* 0x469980, slot 3 (the name is a guess): clears the flag bits 9 and 10 (ObjectBase::ClearFlagBits9And10), sets typeData
       to the 92-byte record at 0x7320C8 + 92 * (word0C + 6 * static_cast<unsigned>(Race())), calls the virtual slot 19 (RegisterIfFlag25),
       and for the kind 2 registers the packed position with CShipSearch::RegisterAndMark (0x526CF0). No arguments; ret 0. */
    void SetTypeRecordAndRegister();
    /* 0x46A1C0, slot 25 (the game's trace calls it LogicUpdate): the motion (AdvanceMotion) runs first. With bit 24 of field14,
       the vehicle is either re-registered for the logic update (0x470C70, with 0x10) while its word +0x78 is below +0x7A, or
       it is complete: the debug report "Vehicle %u is complete done" and the virtual slot 40 (RelinkRoleAndNotify) follow.
       Without bit 24, the bytes +0x64 = 8, +0x65 = 0 and +0x45 = 0 are set, the event is converted (ConvertEventIntoGoal) and
       the virtual slot 47 or slot 36 runs, by the global bool 0x731EF4. No arguments; ret 0. */
    void LogicUpdate();

    /* 0x46A0E0 (thiscall; ret 4): turns the heading (+0x44) toward the argument. A zero difference clears the distance
       (+0x65) and returns 0. Otherwise the heading is set to the low byte of the argument, the turn direction (clockwise
       when the difference is 1..3, or below -3) moves the stepped value of the table at 0x5CA84C by one in the 16-step
       ring, the byte +0x66 gets it (bit 0x80 when clockwise), and the ring distance of that step against the table value
       of the argument is stored at +0x65 and returned. */
    int TurnToHeading(int dir);

    /* the ring step of a heading (0x5CA84C of the original; the values are not named yet) */
    static constexpr int32_t kTurnRing[9] = {0, 2, 6, 8, 10, 14, 0, 0, 1};
    static int32_t TurnRingEntry(int index) { return kTurnRing[index]; }
    /* the sprite of each of the 16 ring steps (0x5CA870 of the original, 20 bytes per step, of which three words are read) */
    struct TurnFrame {
        uint32_t job;
        uint32_t direction;
        uint32_t frame;
    };
    static constexpr TurnFrame kTurnFrames[16] = {
        {0, 0, 0},
        {5, 2, 0},
        {0, 1, 0},
        {6, 2, 0},
        {6, 2, 1},
        {6, 2, 2},
        {0, 2, 0},
        {1, 2, 0},
        {0, 3, 0},
        {2, 2, 0},
        {0, 4, 0},
        {3, 2, 0},
        {3, 2, 1},
        {3, 2, 2},
        {0, 5, 0},
        {4, 2, 0},
    };

    /* the eight health frames (0x62C2D4 of the original; index 0 to 7, the frame of the health step, see HealthFrame).
       An index outside them gives 0 (the original reads its neighbouring data there) */
    static constexpr int32_t kHealthFrames[8] = {81, 82, 83, 84, 85, 86, 87, 88};
    static int32_t HealthFrameAt(uint32_t index) { return index < 8u ? kHealthFrames[index] : 0; }

    /* 0x46A160 (thiscall, one argument: the amount of time; ret 4; a helper of AdvanceMotion, which still calls it by address):
       the part of the amount that the turn distance (+0x65) has, min(amount, distance), is taken from the distance and moves
       the turn ring (+0x66) by the same number of steps: forward when bit 0x80 is set (clockwise), backward otherwise. The
       ring keeps its bit 0x80 and wraps in 16 steps. Returns the amount that is left over. The name is a guess. */
    uint32_t AdvanceTurn(uint32_t amount);

    /* 0x46A280 (thiscall; ret 4): turns toward the object of the id (CObjectList, its packed position at +0x18).
       The direction from this vehicle's packed position to the target's is turned to (TurnToHeading), then the speed
       value of the typeData (+0x48) plus the distance goes to the virtual slot 3 of the object at 0xA32A28 + 0x20 (the
       arguments are 6, the value, this word +0x8, the id and the target position), the value at 0xA32A04 + 0x20 is
       stored by SetField70 (0x469E80), and the virtual slot 53 of this runs last. The meanings of those virtual slots are not decoded. */
    void TurnTowardObject(int id);
    /* 0x469E80 (thiscall, one stack argument; ret 4): this+0x70 becomes the dword at the type data's +0x4C plus the argument.
       The +0x70 field is not declared on CVehicle; the body writes it raw, as the original does. */
    void SetField70(uint32_t value);
    /* 0x469EA0 (thiscall, two stack arguments: targetObjectId is an object id, packedPosition a packed position (x low word, y high word); ret 8; the
       name is a guess): sends the vehicle's event through the sender at +0x24 of the CLogic (see CVehicle_FlaggedEvent.cpp). It is
       the expiry handler's call (CFutureEvents::Record::CallVehicleFlagged469EA0). */
    void FlaggedEvent(uint32_t targetObjectId, uint32_t packedPosition);
    /* 0x469A90 (thiscall, one stack argument: the kind; ret 4): true when the counter of the kind is set. Kind 7 reads the byte +0x75,
       kind 0x14 the byte +0x77; other kinds give false. The name is a guess. */
    bool IsCounterPending(uint32_t kind);
    /* 0x469AC0 (thiscall, one stack argument: the kind; ret 4): for kind 7 the byte +0x75 and for kind 0x14 the byte +0x77 go down by
       one, and the word +0x78 goes up by one. Other kinds change nothing. The name is a guess. */
    void DecrementCounter(uint32_t kind);
    /* 0x4699F0 (thiscall, no arguments; ret 0): clears bit 0x02000000 of the dword +0x14 and sets 0x01000100. Clears the words +0x78 and
       +0x80. Then it takes the counters from the table at 0x7320C8 (92-byte entries, index = the word +0xC plus six times the low nibble
       of the byte +0x20): the bytes +0x74 and +0x75 from entry byte 0, +0x76 and +0x77 from entry byte 4, the word +0x7A = their sum,
       the word +0x7C = 0xFFFE / sum (a signed division; a zero sum faults as in the original), and the word +0x7E = 1. The name is a guess. */
    void ResetCounters();
    /* 0x46A3B0 (thiscall, one argument: the record, or null for the type's default; ret 4): sets the heading (when the
       record's byte +6 is not negative), the flag 0x100 of field14 from the record's byte +0x14, the kind byte from +4 and
       the graphics job (SetGfxJob) from the word +0xE. With null: the flag is set, the kind byte is 0x11, and the job is the
       dword at the type's +0x18. Then flags64 is 8, the turn distance and the step byte are 0. Called from ship and warship code. */
    void ApplyRecord(const tasks::CEntityTask *rec);
    /* 0x46A420 (thiscall, no arguments; ret 0): advances the record index byte +0x6C through the table (first entry at +0x8C,
       end at +0x90, 24-byte entries). While the index is below the record count it goes up by one; otherwise it takes the
       byte +0x6D, and with that 0 the table is cleared (its end is set to its first entry). Then virtual slot 47 runs
       (CShip: ApplyCurrentRecord). The original's copy loop before the clear never runs (its compare is always equal). */
    void StepRecordRing();
    /* 0x46A520 (thiscall, three stack arguments; ret 0xC; returns al): appends walk tasks to `tasks` for the target (x, y).
       Flags bit 0 makes a repeating list (taskLoopStart is where it restarts), bit 1 keeps the present list, bit 4 gives the one
       task of type 0x24, bit 2 gives type 6 instead of 7 and lets a vehicle look for another object near the target (task 0x0A).
       Returns 1 when no task was current before (taskCursor was 0, now 1). The name is a guess. */
    uint8_t QueueWalkTasks(uint32_t x, uint32_t y, uint32_t flags);
    /* 0x46A310 (thiscall, two stack arguments; ret 8): the first argument is the walker's result. It goes to virtual slot 54
       (on a CShip, 0x4678C0, one argument), and it is not the flag. The flag is the second argument (a2, the constant 0 or 1 that the
       callers push): slot 54 has ret 4, so after the call [esp+0x10] is a2, its low byte.
       (The 6240a10 commit had read the flag as the first argument; that was wrong.) With the flag and bits 0x70 of the byte +0x64 both set, StepRecordRing runs and
       the function returns. Otherwise the kind byte becomes 0x11 (kept) or 6, the logic update is registered with the sum of
       the bytes +0x6A and +0x65 (or with 1 when the low nibble of +0x64 is 6 or more), and the graphics job is set to the
       type's default job when the job word differs. */
    void AdvanceWalkResult(uint32_t walkResult, uint32_t flag);
    /* 0x46A950 (thiscall, no arguments; ret 0): for kind 6 the walker's slot 3 gets the position (+0x18) and its result goes to
       AdvanceWalkResult (the original's second argument there is 1). For kind 0x11 the walker's slot 4 gets the position and 0,
       and its result goes to AdvanceWalkResult (second argument 0). Other kinds do nothing. */
    void StepWalk();
    /* 0x46A990 (thiscall, no stack arguments; plain ret): the progress of the walk in percent. It stores the sum of the words
       +0x78 and +0x7A, times 0.01, as a float at +0x84 (1.0 when that is 0), and returns the truncated 100 - (b - a) / (+0x84),
       clamped to 0..100. */
    int UpdateProgress();

    VehicleTypeData *typeData;         /* +0x60: the vehicle type's data */
    uint8_t flags64;                   /* +0x64: low nibble the direction of the last step, 0x08 / 0x40 / 0x70 state bits */
    uint8_t turnDistance;              /* +0x65: the ring distance of the last TurnToHeading (0..8) */
    uint8_t turnState;                 /* +0x66: the turn's new heading in the 16-step ring; bit 0x80 when it turns clockwise */
    uint8_t kindByte;                  /* +0x67: the vehicle's state byte (0x11 and 0 are read by 0x46AA00) */
    uint8_t gfxFrameCounter;                    /* +0x68: cleared by SetGfxJob */
    uint8_t gfxFrameCount;             /* +0x69: the frame count of the graphics job, set by SetGfxJob (the modulus of gfxFrameCounter's cycle) */
    uint8_t stepDivisor6A;             /* +0x6A: divides the elapsed time into the walked distance (guess) */
    uint8_t ammoCount;                 /* +0x6B: taken from a pile up to typeData->ammoCapacity54 (guess) */
    uint8_t taskCursor;                /* +0x6C: 1-based index of the current record of `tasks` (0: none) */
    uint8_t taskLoopStart;             /* +0x6D: where taskCursor restarts after the last record */
    uint16_t flags6E;                  /* +0x6E: the flags word, read by GetFlags6E and written by Write */
    uint32_t readyAtTick;                  /* +0x70: a tick: typeData->delay4C after SetField70 */
    uint8_t kind7CountStart;                    /* +0x74: the start value of count75 (from the type table 0x7320C8) */
    uint8_t count75;                   /* +0x75: counter of kind 7 */
    uint8_t kind14CountStart;                    /* +0x76: the start value of count77 */
    uint8_t count77;                   /* +0x77: counter of kind 0x14 */
    uint16_t countedDeliveries;        /* +0x78: goes up with each counted delivery (DecrementCounter kinds 7 and 0x14); complete at deliveryTarget */
    uint16_t deliveryTarget;           /* +0x7A: kind7CountStart + kind14CountStart (the boards and the ironbars of the type) */
    uint16_t progressStepPerDelivery;  /* +0x7C: 0xFFFE / deliveryTarget; StoreProgress subtracts it once per counted delivery */
    uint16_t word7E;                   /* +0x7E: 1 after ResetCounters (meaning not known) */
    uint16_t word80;                   /* +0x80: cleared by ResetCounters (meaning not known) */
    uint8_t pad82[0x84 - 0x82];
    float progressScale;               /* +0x84: countedDeliveries + deliveryTarget, times 0.01 */
    msvc6::Vector<tasks::CEntityTask> tasks;  /* +0x88: the record list (first +0x8C, last +0x90, end +0x94) */
    ObjectIdList idList;               /* +0x98: (sentinel +0x9C, count +0xA0) */
};

static_assert(offsetof(CVehicle, typeData) == 0x60, "typeData");
static_assert(offsetof(CVehicle, kindByte) == 0x67, "kindByte");
static_assert(offsetof(CVehicle, turnDistance) == 0x65, "turnDistance");
static_assert(offsetof(CVehicle, turnState) == 0x66, "turnState");
static_assert(offsetof(CVehicle, gfxFrameCounter) == 0x68, "gfxFrameCounter");
static_assert(offsetof(CVehicle, gfxFrameCount) == 0x69, "gfxFrameCount");
static_assert(offsetof(CVehicle, flags6E) == 0x6E, "flags6E");
static_assert(offsetof(CVehicle, flags64) == 0x64, "flags64");
static_assert(offsetof(CVehicle, ammoCount) == 0x6B, "ammoCount");
static_assert(offsetof(CVehicle, readyAtTick) == 0x70, "readyAtTick");
static_assert(offsetof(CVehicle, countedDeliveries) == 0x78, "countedDeliveries");
static_assert(offsetof(CVehicle, progressScale) == 0x84, "progressScale");
static_assert(offsetof(CVehicle, tasks) == 0x88, "tasks");
static_assert(offsetof(CVehicle, idList) == 0x98, "idList");
static_assert(sizeof(CVehicle) == 0xA4, "the vehicle part is 0xA4 bytes");

}

/* the hook entry (thiscall; ret 4) */
void CC_THISCALL S4R_CVehicle_TakeDamage(game::simulation::CVehicle *self, int amount);
int CC_THISCALL S4R_CVehicle_HealthFrame(game::simulation::CVehicle *self);
void CC_THISCALL S4R_CVehicle_AddHealthStep(game::simulation::CVehicle *self, unsigned foundId);
uint32_t CC_THISCALL S4R_CVehicle_FindNearbyMarkedObject(game::simulation::CVehicle *self);
uint32_t CC_THISCALL S4R_CVehicle_FindOwnedNeighbour(game::simulation::CVehicle *self);
uint32_t CC_THISCALL S4R_CVehicle_FindNearbyWord0C17(game::simulation::CVehicle *self);
void CC_THISCALL S4R_CVehicle_AdvanceMotion(game::simulation::CVehicle *self);
void CC_THISCALL S4R_CVehicle_DestroyBase(game::simulation::CVehicle *self);
/* 0x45FA80 (thiscall, no arguments; ret 0): a bare jump to CVehicle::DestroyBase (0x469250), the base destructor used by the
   vehicles that derive from CVehicle (CWheeler, the catapults). Its port calls DestroyBase on self. */
void CC_THISCALL S4R_CVehicle_BaseDestructorJump(game::simulation::CVehicle *self);
void CC_THISCALL S4R_CVehicle_Write(game::simulation::CVehicle *self, io::stream::TextWriter *stream);
unsigned CC_THISCALL S4R_CVehicle_GetFlags6E(game::simulation::CVehicle *self);
void CC_THISCALL S4R_CVehicle_SetField14Bit2000(game::simulation::CVehicle *self);
void CC_THISCALL S4R_CVehicle_ClearField14Bit2000(game::simulation::CVehicle *self);
void CC_THISCALL S4R_CVehicle_AppendOwnIdNode(game::simulation::CVehicle *self, uint32_t arg);
void CC_THISCALL S4R_CVehicle_NotifyListSlot20(game::simulation::CVehicle *self, uint32_t arg);
void CC_THISCALL S4R_CVehicle_DrawSprite(game::simulation::CVehicle *self);
uint32_t CC_THISCALL S4R_CVehicle_ReadByte6B(game::simulation::CVehicle *self);
uint32_t CC_THISCALL S4R_CVehicle_HasByte6B(game::simulation::CVehicle *self);
void CC_THISCALL S4R_CVehicle_DecrementByte6B(game::simulation::CVehicle *self);
void CC_THISCALL S4R_CVehicle_AddByte6B(game::simulation::CVehicle *self, uint32_t amount);
void CC_THISCALL S4R_CVehicle_NoOpSlot37(game::simulation::CVehicle *self, uint32_t unusedA);
int CC_THISCALL S4R_CVehicle_GetPositionPacked(game::simulation::CVehicle *self, uint32_t unusedA, uint32_t unusedB);
void CC_THISCALL S4R_CVehicle_NoOpSlot32(game::simulation::CVehicle *self, uint32_t unusedA);
uint32_t CC_THISCALL S4R_CVehicle_ReturnsOneUnreferenced(game::simulation::CVehicle *self); /* 0x469D60 (ret 0; eax = 1) */
void CC_THISCALL S4R_CVehicle_SetField70(game::simulation::CVehicle *self, uint32_t value);
bool CC_THISCALL S4R_CVehicle_IsCounterPending(game::simulation::CVehicle *self, uint32_t kind);
void CC_THISCALL S4R_CVehicle_DecrementCounter(game::simulation::CVehicle *self, uint32_t kind);
void CC_THISCALL S4R_CVehicle_ResetCounters(game::simulation::CVehicle *self);
void CC_THISCALL S4R_CVehicle_NoOpSlot30(game::simulation::CVehicle *self, uint32_t unusedA, uint32_t unusedB);
void CC_THISCALL S4R_CVehicle_NoOpSlot31(game::simulation::CVehicle *self, uint32_t unusedA);
void CC_THISCALL S4R_CVehicle_NoOpSlot33(game::simulation::CVehicle *self, uint32_t unusedA, uint32_t unusedB);
void CC_THISCALL S4R_CVehicle_NoOpSlot34(game::simulation::CVehicle *self, uint32_t unusedA, uint32_t unusedB);
void CC_THISCALL S4R_CVehicle_RegisterIfFlag25(game::simulation::CVehicle *self);
void CC_THISCALL S4R_CVehicle_RelinkRoleAndNotify(game::simulation::CVehicle *self);
game::simulation::CVehicle *CC_THISCALL S4R_CVehicle_DeletingDestructor(game::simulation::CVehicle *self, unsigned flags);
void CC_THISCALL S4R_CVehicle_SetTypeRecordAndRegister(game::simulation::CVehicle *self);
void CC_THISCALL S4R_CVehicle_LogicUpdate(game::simulation::CVehicle *self);
unsigned CC_THISCALL S4R_CVehicle_SetFlags6E(game::simulation::CVehicle *self, unsigned bits);
unsigned CC_THISCALL S4R_CVehicle_ClearFlags6E(game::simulation::CVehicle *self, unsigned bits);
bool CC_THISCALL S4R_CVehicle_TestKindAndFlag2000000(game::simulation::CVehicle *self);
void CC_THISCALL S4R_CVehicle_SetGfxJob(game::simulation::CVehicle *self, unsigned job);
int CC_THISCALL S4R_CVehicle_TurnToHeading(game::simulation::CVehicle *self, int dir);
uint32_t CC_THISCALL S4R_CVehicle_AdvanceTurn(game::simulation::CVehicle *self, uint32_t amount);
void CC_THISCALL S4R_CVehicle_TurnTowardObject(game::simulation::CVehicle *self, int id);
void CC_THISCALL S4R_CVehicle_FlaggedEvent(game::simulation::CVehicle *self, uint32_t targetObjectId, uint32_t packedPosition); /* 0x469EA0 (ret 8) */
void CC_THISCALL S4R_CVehicle_ApplyRecord(game::simulation::CVehicle *self, const game::tasks::CEntityTask *rec);
void CC_THISCALL S4R_CVehicle_StepRecordRing(game::simulation::CVehicle *self);
uint8_t CC_THISCALL S4R_CVehicle_QueueWalkTasks(game::simulation::CVehicle *self, uint32_t x, uint32_t y, uint32_t flags); /* 0x46A520 (ret 0xC) */
game::simulation::CVehicle *CC_THISCALL S4R_CVehicle_LoadBase(game::simulation::CVehicle *self, io::stream::TextReader *stream); /* 0x469300 (ret 4) */
void CC_THISCALL S4R_CVehicle_AdvanceWalkResult(game::simulation::CVehicle *self, uint32_t walkResult, uint32_t flag);
void CC_THISCALL S4R_CVehicle_StepWalk(game::simulation::CVehicle *self);
int CC_THISCALL S4R_CVehicle_UpdateProgress(game::simulation::CVehicle *self);
void CC_THISCALL S4R_CVehicle_StepWalk(game::simulation::CVehicle *self);
game::simulation::CVehicle *CC_THISCALL S4R_CVehicle_ConstructCreated(game::simulation::CVehicle *self, int32_t x, int32_t y, uint32_t player, uint32_t id, uint32_t type, int32_t heading, uint32_t finished); /* 0x468F60 (ret 0x1C) */

#endif
