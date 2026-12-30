/* game/roles/buildings/CMilitaryBuildingRole.hpp - the military building role (RTTI CMilitaryBuildingRole, vtable 0x5C4B9C).
   The object is 0x1B8 bytes (the factory at 0x424E52 pushes 0x1B8; the base constructor 0x428D10 is the one of IBuildingRole, the
   fields from +0x198 are set by the constructor's argument, see the fields). The base part ends at 0x178.
   Rebuilt here: slot 5 (StepAndDraw) and the small slots: the destructor (slot 2) with its body (0x4253B0), the type and kind (slots 0 and 28) and
   the table entry setter (slot 7) and the dump (slot 1, 0x431F90). Still original: slot 6 (0x432270).
   Slot 4 (0x432F40, the base step override) is rebuilt here too, shared with CCastleRole.
   Also rebuilt, shared with CCastleRole: slots 3, 10, 11, 20, 23, 25, 29 and 31 (the bodies below). Slot 22 is rebuilt too (0x434300; its EH frame is not reproduced). Slot 19 (0x432790) is rebuilt too (its EH frame is not reproduced). */
#ifndef S4R_CMILITARYBUILDINGROLE_HPP
#define S4R_CMILITARYBUILDINGROLE_HPP

#include "game/RingStepTable.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/info/CMilitaryBuildingInfo.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CMilitaryBuildingRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
}

namespace game {
namespace roles {
namespace buildings {

class CMilitaryBuildingRole : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CMilitaryBuildingRole() {}
    /* the factory (0x424AF0): the base constructor 0x428D10, then the fields the factory sets */
    explicit CMilitaryBuildingRole(Created created) : IBuildingRole(created)
    {
        ctorFlag = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 24);
        buffer19C = nullptr;
        buffer19CEnd = 0;
        buffer19CCap = 0;
        ctorFlag2 = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 24);
        idsBegin = nullptr;
        idsEnd = nullptr;
        idsCap = nullptr;
    }
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { Slot3(reinterpret_cast<game::simulation::ObjectBase *>(building)); }
    void BeginRole(game::simulation::ObjectBase *object) override { Slot6(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SetEntry(object); }
    uint8_t VirtualSlot10() override { return Slot10() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return Slot11() ? 1 : 0; }
    uint32_t VirtualSlot13(int32_t value) override { return static_cast<uint32_t>(Slot13(value)); }
    uint32_t VirtualSlot14(int32_t value) override { return static_cast<uint32_t>(Slot14(value)); }
    uint32_t VirtualSlot17(uint32_t value) override { Slot17(static_cast<int32_t>(value)); return 0; }
    uint8_t VirtualSlot19(game::simulation::ObjectBase *object, uint32_t id) override { return Slot19(object, id) ? 1 : 0; }
    void VirtualSlot20(int32_t value) override { Slot20(value); }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { Slot22(object, static_cast<uint8_t>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { return Slot23(object, reinterpret_cast<const int32_t *>(event)); }
    void ReleaseRoleTarget(game::simulation::ObjectBase *object) override { Slot25(static_cast<int32_t>(reinterpret_cast<uintptr_t>(object))); }
    int32_t ScaleCount(int32_t count) override { return Slot27(count); }
    int32_t RoleKind() override { return static_cast<int32_t>(Kind()); }
    void VirtualSlot29(game::simulation::ObjectBase *object) override { Slot29(object); }
    void VirtualSlot31(game::simulation::ObjectBase *object, int32_t value) override { Slot31(object, value); }

    static uint32_t &StatKind() { return GAME_VAR(uint32_t, (reinterpret_cast<uintptr_t>(&::game::info::CMilitaryBuildingInfo::Instance()) + 0x4u)); } /* +4 of the block at 0x794250: the event kind (4) */
    static uint8_t &StatTypeLow() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CMilitaryBuildingInfo::Instance()) + 0x8u)); } /* +8: the type byte */
    static uint8_t &StatRace() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CMilitaryBuildingInfo::Instance()) + 0x9u)); } /* +9: the race */
    static uint8_t &StatByteA() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CMilitaryBuildingInfo::Instance()) + 0xAu)); } /* +0xA: the hasTarget value (guess) */
    static uint8_t &StatByteB() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CMilitaryBuildingInfo::Instance()) + 0xBu)); } /* +0xB: cleared */
    static uint8_t &StatWorking() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CMilitaryBuildingInfo::Instance()) + 0xCu)); } /* +0xC: the object's working flag */
    static uint8_t &StatByteD() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CMilitaryBuildingInfo::Instance()) + 0xDu)); } /* +0xD: cleared */
    static uint8_t &StatCount0() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CMilitaryBuildingInfo::Instance()) + 0xFu)); } /* +0xF: MilitaryTableValue(player, type, 0) */
    static uint8_t &StatCount1() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CMilitaryBuildingInfo::Instance()) + 0x10u)); } /* +0x10: MilitaryTableValue(player, type, 1) */
    static uint16_t &NeighbourWalkLimit() { return GAME_VAR(uint16_t, ::game::RingStepTable::Bytes(0x12u)); } /* the limit (fourth field) of the NeighbourWalk in SeekGarrisonTarget (guess) */
    static uint8_t &DebugTraceFlag() { return game::buildings::CBuildingLists::Instance().chunkRecordsLoading; } /* 0x6E7E4C: non-zero: ApproachSettler only marks the owned area */
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::militaryBuildingRole; } /* the role's type id (slot 0) */
    /* one entry of kGarrisonImages: 5 entries for each race and building type */
    struct GarrisonImage {
        uint32_t id;    /* the resource id, 0 ends the list */
        int32_t  x;
        int32_t  y;
    };
    /* the garrison images, [race][type][5] (0x628E60 of the original) */
    static constexpr GarrisonImage kGarrisonImages[75] = {
        {79, 12, -35}, {79, -20, -91}, {80, 29, -79}, {80, -28, -15}, {81, -5, -59},
        {80, 17, -14}, {80, -51, -45}, {81, 65, -35}, {81, -5, -89}, {82, 43, -70},
        {81, -114, -42}, {81, 109, -33}, {82, -11, 32}, {82, 0, -184}, {83, -54, -49},
        {79, 36, -14}, {79, -1, -61}, {80, -24, -30}, {80, 40, -65}, {81, -10, -81},
        {80, 15, -12}, {80, -49, -71}, {81, 21, -103}, {81, -27, -111}, {82, -2, -146},
        {81, 121, 15}, {81, -105, 51}, {82, -45, -4}, {82, -45, 63}, {83, 62, -94},
        {79, -32, -3}, {79, 27, -15}, {80, -30, -96}, {80, 22, -91}, {81, -7, -61},
        {80, -26, -79}, {80, 17, -85}, {81, -34, -123}, {81, 10, 18}, {82, 29, -162},
        {81, -135, -20}, {81, 121, -5}, {82, -24, 59}, {82, -80, -18}, {83, 55, -100},
        {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
        {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
        {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
        {79, -32, -3}, {79, 27, -15}, {80, -30, -96}, {80, 22, -91}, {81, -7, -61},
        {80, -26, -79}, {80, 17, -85}, {81, -34, -123}, {81, 10, 18}, {82, 29, -162},
        {81, -135, -20}, {81, 121, -5}, {82, -24, 59}, {82, -80, -18}, {83, 55, -100},
    };

    /* 0x432CA0 (thiscall, two arguments: the building and the draw record; ret 8): virtual slot 5. The job 9 counter is
       taken from its sound entry (one more while the object of targetSettlerId lacks flag 0x10000), the step runs, and the image
       is drawn with flags 9. Then: the owner colour; when levelActive is set, the first levelIndex images of the table for the
       race and type; the images of the garrison, one target place each (a zero id and the word garrisonSettlerId leave the place
       empty); and, when hasTarget is set, the image by race, the flag place from the type record and the owner's image. */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;

    /* 0x425390 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor: runs ReleaseBuffers and,
       with bit 0 of the flags, frees the block (0x5AFEF6, cdecl). Returns the object. */
    CMilitaryBuildingRole *ScalarDeleting(unsigned flags);

    /* 0x4253B0 (thiscall, no arguments; ret 0): the body of the destructor. Frees the buffers at +0x1AC and +0x19C, clears their
       fields and sets the vptr back to IBuildingRole (0x5C4244). */
    ~CMilitaryBuildingRole() override;

    /* 0x425380 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x6291E4) */
    int TypeId() override;

    /* 0x425370 (thiscall, no arguments; ret 0): virtual slot 28, the military building's kind number (0xA) */
    int Kind();

    /* 0x431F90 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump (IBuildingRole::Dump, 0x429070),
       then " 3 ", the bytes +0x17C to +0x181, the words +0x182 and +0x184, the dword +0x188 (unsigned), the bool byte +0x190, the
       ints +0x194 and +0x18C, and two vectors of 16-bit values: begin +0x19C with end +0x1A0, and begin +0x1AC with end +0x1B0.
       Each vector prints its count (unsigned, (end - begin) / 2; 0 for a null begin) and then its values. */
    void Dump(io::stream::TextWriter &stream) override;

    /* 0x431D70 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream (0x428D70)
       runs first; then the two 16-bit vectors (+0x198 and +0x1A8) and the vptr, with the state-2 unwind action (both vectors freed,
       then the base vptr store). See the .cpp */
    CMilitaryBuildingRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x432230 (thiscall, one argument: the object; ret 4): virtual slot 7, sets the table entry of the object's type
       (see TypeEntryOf in the .cpp) */
    void SetEntry(game::simulation::ObjectBase *obj);

    /* 0x432270 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup of the military building. The base init
       (0x42A160), the object's flags (low two bits cleared, 0x0203000C or-ed in), the counters and the flags of the role
       cleared, the 16-bit vector at +0x19C emptied, the id list at +0x1AC emptied and then filled with zero ids up to the
       entry's limit (byte +0xDC), the tiling's cell ring at the object's cell (slot 5 of the tiling, with the entry's offsets
       +0x28 and +0x29), slot 22 of the role with (object, 0) when the flag 0x200 is set, 0x433CF0 with (object, 0), and the
       object is registered for the logic update with 0x10. */
    void Slot6(game::simulation::ObjectBase *obj);

    /* 0x432F40 (thiscall, one argument: the building; ret 4): virtual slot 4, shared with CCastleRole (the slot's base is
       IBuildingRole::BaseStep, 0x429E00, called here as a member). Calls the base step, then when ticks (+0x0A) is not 0 and
       levelActive (+0x190) is set, cycle (+0x167) becomes (cycle + 1) % levelPeriod (+0x194), signed, stored as its low byte.
       A zero levelPeriod divides by zero, as the original does. The +0x190 and +0x194 names are this class's; CCastleRole's
       layout at those offsets is not checked. */
    void BaseStep(game::simulation::CBuilding *building) override;

    /* 0x425340 (thiscall, one argument, ret 4): virtual slot 13, shared with CCastleRole. Returns 0; the argument is not read.
       The name is a guess from the slot. */
    int32_t Slot13(int32_t unused);

    /* 0x425350 (thiscall, one argument, ret 4): virtual slot 14, shared with CCastleRole. Returns 0; the argument is not read.
       The name is a guess from the slot. */
    int32_t Slot14(int32_t unused);

    /* 0x425360 (thiscall, one argument, ret 4): virtual slot 17, shared with CCastleRole. Does nothing; the argument is not read.
       The name is a guess from the slot. */
    void Slot17(int32_t unused);

    /* 0x433271 (thiscall, one argument, unused; ret 4): returns the byte at +0x180 (class3Capacity), zero-extended. The argument is not
       read. The name is a guess. */
    uint8_t ReturnField180(int32_t unused);

    /* 0x433260 (thiscall, one argument: the index; ret 4; eax result): index 2 returns the byte at +0x181 (class2Capacity), index 3 returns
       ReturnField180 (0x433271, the same byte at +0x180); any other index returns 0. The name is a guess from the two bytes. */
    uint32_t ReturnFieldByIndex(int32_t index);

    /* 0x432C00 (thiscall, one argument: the object; ret 4): virtual slot 3, shared with CCastleRole. Reads the object's health (slot 10);
       when it is below the byte +0x1F4 of the type entry, and the generator at (0xA32A04) + 0x4C gives a chance below 0x547A0000
       (upper word), the object's slot 6 gets 1 and 0x432AE0 gets the health (read again) and 10. Then 0x4332C0 and 0x4338D0 run on
       the object, the role's slot 22 runs with (object, 1) when the object's flag 0x200 is set, and the object is registered for the
       logic update with 0xF. The 10 is pushed before the slot 10 call (which takes no argument), so it is the second argument. */
    void Slot3(game::simulation::ObjectBase *obj);

    /* 0x434860 (thiscall, one argument: the time; ret 4; not virtual): the shield of the building whose object id is targetSettlerId.
       Nothing when targetSettlerId is 0. Otherwise the object loses the flag 0x10000 (Bit16), then the logic's object at +0x20 (CLogic
       futureEvents) gets the message (1, time, the object's id (+0x08), 0x10000, 0) through its virtual slot 3. Called by
       PriestSpellCast::ShieldMilitaryBuildings. The name is a guess. */
    void StartShield(int32_t time);

    /* 0x432F80 (thiscall, no arguments; ret 0): virtual slot 10, shared with CCastleRole. Returns true unless 0x433290 (the object's
       stdcall check on the object) answers nonzero; then, when the owner player (byte +0x20 >> 4) is the one at 0x7D2080, the
       message 0x9F7 is shown at the object's position (0x4F5E80), and the result is false. */
    bool Slot10();

    /* 0x432FD0 (thiscall, no arguments; ret 0): virtual slot 11, shared with CCastleRole. Updates the territory around the owner's
       object (UpdateTerritory with its x and y) and returns true. */
    bool Slot11();

    /* 0x433340 (thiscall, one argument: an id; ret 4): virtual slot 20, shared with CCastleRole. Returns with nothing when the id is the
       word +0x182. Otherwise 0x434700 gives an index: when it is negative, the owner's slot 16 gets the id (after the class counter of the
       id's object, +0x17E for class 3 or +0x17F for class 2, drops by one when above zero). Else the index's word in the id list
       (+0x1AC) becomes 0, and the byte of the type entry (12 bytes per index, at +0xE9) picks 0x4336F0 (with the counter +0x17C dropped)
       or 0x4337C0 (with +0x17D dropped); then 0x433E60 runs when the id is the word +0x184. */
    void Slot20(int32_t id);

    /* 0x434300 (thiscall, two arguments: the object and the flag, of which only the low byte counts; ret 8): virtual slot 22.
       Sets the record at 0x794250 and the lists at 0x794265 and 0x794279 from the id list (+0x1AC) and the per-index flags of
       typeEntry, then sends the event 0x25C (flag) or 0x25A. The EH frame is not reproduced. See the .cpp */
    void Slot22(game::simulation::ObjectBase *object, uint8_t flag);

    /* 0x432790 (thiscall, two arguments: the object and the id; ret 8; returns bool in al): virtual slot 19. The name is a guess.
       When the owner nibble (Player()) of the object of the id differs from the object's and the word +0x184 is the id, the id is
       released (CMapObjectMgr::ReleaseId), the message "[MM] Settler tried to turn into enemy guard!" is traced and the result is
       false. Otherwise: with byte +0x1D zero and 0x432430 (object, id) true, the id is released and the object's slot 8 gets 10000;
       else with the word +0x184 equal to the id, 0x432710 (1); else 0x42A660 (object, id), a new CTowerSoldier (0x34 bytes) goes to
       the settler of the id (CSettler::AssignFleeRole, owned when the allocation worked), the settler's role gets slot 12 with the
       object's id, the settler takes the object's position, GoalTable::SendOwnGoal runs, the flags lose 0x30000 and 0x20, and the
       per-type byte at 0x72E0B4 picks the list of class 3 (counters +0x17C and +0x17E; the id goes to the free slot of the list
       through 0x4329F0, not rebuilt) or class 2 (counters +0x17D and +0x17F, the slot list with the flag test inverted). */
    bool Slot19(game::simulation::ObjectBase *obj, uint32_t id);

    /* 0x4341C0 (thiscall, two arguments: the object and a record; ret 8): virtual slot 23, shared with CCastleRole. The record's
       dword at +4 selects: 0x12 calls 0x433C00; 0x13 runs the flag branches (signed +0xC of the record, unsigned bytes +0x17C to
       +0x17F). Every path sets bit 31 of the object's flags and returns the new flags in eax. */
    uint32_t Slot23(game::simulation::ObjectBase *obj, const int32_t *rec);

    /* 0x433000 (thiscall, one argument; ret 4): virtual slot 25, shared with CCastleRole. Calls 0x432710 (with 0) when the word
       +0x184 is not zero, then 0x433DA0 with the argument; then, for each word of the id list (+0x1AC .. +0x1B0), a nonzero word
       gets 0x4335C0 (with the argument and the index) and is cleared. */
    void Slot25(int32_t value);

    /* 0x433070 (thiscall, one argument: the object; ret 4): virtual slot 29, shared with CCastleRole. Calls 0x4B9960 on the global at
       0x795938 with the object's owner player, then 0x432710 (with 0, when the word +0x184 is not zero) and 0x433DA0 with the object.
       For each nonzero id of the id list, the object of the id has its virtual slot 12 run (with 0) on the object at +0x64, the
       flag 0x100 of its flags is cleared, and 0x476070 kills it (the id and 0); the list word is then cleared. */
    void Slot29(game::simulation::ObjectBase *obj);

    /* 0x434750 (thiscall, two arguments: the object and an id; ret 8): virtual slot 31, shared with CCastleRole. For the object of the id
       with kind 1: the class 3 counter (+0x17E) or the class 2 counter (+0x17F) drops by one when above zero. When the owner nibbles
       (byte +0x20, the high nibble) of the two objects differ, 0x4347D0 and 0x433E00 run with the object. */
    void Slot31(game::simulation::ObjectBase *obj, int32_t id);

    /* 0x433120 (thiscall, one argument: the count; ret 4): virtual slot 27. Returns the count clamped by 0x4297D0 (0 when it is not
       positive). For a positive count, when the object of ownerId is of kind 8 and the flag 0x4000000 of its field14 is clear, and
       the byte at +0x21 is above the count, 0x432AE0 is called with the difference and the flag 0. The name is a guess. */
    int32_t Slot27(int32_t size);

    /* 0x433C00 (thiscall, no arguments; ret 0): copies the type entry's bytes +0xDE and +0xDD into class3Capacity and class2Capacity */
    void LoadBytesFromEntry();

    /* 0x433290 (stdcall, one argument: the object; ret 4; static): the area check of the object (0x51CDB0, cdecl, with x (the low
       word of the position), y (the high word, signed), 10, 0x3C and the owner's player). Its answer is in al. Called by Slot10. */
    static uint8_t AreaCheckOfObject(game::simulation::ObjectBase *obj);

    /* 0x433E40 (thiscall, no arguments; ret 0): clears the word targetSettlerId, the byte of soundSlots[9] (+0x150), and jobs[9] (+0x94 and
       +0x98), then runs SeekGarrisonTarget (0x433E70; a jump in the original, a call here). Called by Slot20. */
    void ClearField182AndRunState();

    /* 0x433E60 (thiscall, no arguments; ret 0): clears the word garrisonSettlerId, then runs SeekGarrisonTarget (0x433E70; a jump in
       the original, a call here). Called by Slot20. */
    void ClearField184AndRunState();

    /* 0x434700 (thiscall, one argument: the id; ret 4; not virtual): the index of the id in the id vector at +0x1AC (begin +0x1AC,
       end +0x1B0), or -1. An id of zero or less gives -1 at once (a signed test). Called by Slot20. */
    int32_t GarrisonIndexOf(int32_t id);

    /* 0x433DA0 (thiscall, one argument, not read; ret 4): clears the word targetSettlerId and the sound slot 9 / job 9 fields, then the
       object of targetSettlerId loses the flag 0x100, its role gets slot 12 with 0, and the object manager kills the id (0x476070, with 0).
       The name is a guess. */
    void ReleaseField182Target(uintptr_t unused);

    /* 0x433E00 (thiscall, one argument, not read; ret 4): when targetSettlerId is set, the object of targetSettlerId gets the flag 0x10000, the
       sound slot 9 is set active with its job (+0x154) and job 9's counter is zeroed. The name is a guess. */
    void ArmField182Target(uintptr_t unused);

    /* 0x4336F0 (thiscall, no arguments; ret 0): when the reserved byte index (+0xDF of the type entry, signed) is not negative and
       the id list has no id at that index, the id of the highest type (the object's word +0x0C, strictly greater wins, the search
       goes down from the limit byte +0xDC) among the ids whose record flag (+0xE9, 12-byte records) is set moves to that index, its
       old word becomes 0, and 0x4329F0 runs with (object, index, -2, 0). The name is a guess. */
    void FillReservedSlot();

    /* 0x433CF0 (thiscall, two arguments: the building and the flag; ret 8): the building's point48 (+0x48: the low word, zero-extended,
       and the high word, signed) and its owner's player (Player()) go to 0x455420 (thiscall on the settler table at 0x72C450, the answer is a word),
       which becomes targetSettlerId. That object's role gets slot 12 with the owner's id (ownerId). Then, with flag 0, its flags gain
       0x10000 and sound slot 9 is set active with its job (+0x154) and job 9's counter zeroed; otherwise its flags lose 0x30000 and
       the slot 9 / job 9 fields are cleared. The name is a guess. */
    void AssignField182Target(game::simulation::CBuilding *building, uint8_t flag);

    /* 0x4337C0 (thiscall, no arguments; ret 0): walks the id list from index 0 up to its count. For each nonzero id whose object's
       type has class 2 in the table at 0x72E0B4, and while the cursor (a local that starts at 0 and only grows) is below the limit
       byte +0xDC, the first record from the cursor with a zero flag (+0xE9, 12-byte records) takes the id: the id is zeroed in its old
       slot among the first limit words, the new index gets the id, and 0x4329F0 runs with (object, index, -1, 0). The name is a guess. */
    void RefillClassTwoSlots();

    /* 0x432710 (thiscall, one argument: a flag byte; ret 4): the object of garrisonSettlerId gets its virtual slot 14 and 26 (no arguments),
       ObjectBase::UnregisterFromLogicUpdate, GoalTable::SendOwnGoal, its flags lose 0x30000, 0x4329F0 runs with (object, -1, -1, 0), and
       garrisonSettlerId is zeroed. When the flag is nonzero, the owner object (ownerId) goes to AssignField182Target with flag 0. The name is a guess. */
    void ReleaseField184Target(uint8_t flag);

    /* 0x4332C0 (thiscall, one argument: the object; ret 4): returns when AreaCheckOfObject (0x433290) answers nonzero. Else the counters
       class2SlotCounter against class2Capacity (unsigned): when class2SlotCounter is larger, 0x434680 (thiscall, args 0 and 1) gives an index, and that
       index counts as found when it is 0 or more. When it is not found and the count +0x17C is above class3Capacity, 0x434680 (args 1 and 1)
       gives the index. A negative index returns. Else 0x4335C0 runs with (object, index); then, when the first branch found, 0x4337C0
       (RefillClassTwoSlots) runs, otherwise 0x4336F0 (FillReservedSlot). The name is a guess. */
    void ReconcileGarrison(game::simulation::ObjectBase *obj);

    /* 0x4329F0 (thiscall, four arguments: the object, an index, a mode and a flag byte; ret 0x10; returns the eax of the callee).
       The name is a guess. The role of the object (+0x64) gets two floats from the type entry (x87 in the original, here a plain
       int32 to float conversion): with the flag zero, +0x24 and +0x28 are the entry's dwords at +0xE0 and +0xE4 (12 bytes per
       index); else both are zero. The index is idx, or the role's byte +0x2C when the index is negative. The mode is B, or the
       entry's byte +0xE8 when the mode is negative. The object's byte +0x44 becomes B (skipped when the mode is -2 and the role's
       byte +4 is not 0x11). Then the role's 0x45F540 runs (thiscall, three arguments): with the flag (idx, 3, B); without it
       (idx, 0, B) when the entry's byte +0xE9 is zero, else (idx, 1 or 2, B), 1 when idx equals the signed byte +0xDF. */
    int32_t AssignSlot(game::simulation::ObjectBase *obj, int32_t index, int32_t mode, uint8_t flag);

    /* 0x432AE0 (thiscall, two arguments: a value and an unused argument; ret 8). The name is a guess. The value times 100 is
       compared with the level limits of the table for levelIndex (five cases and a default, from the jump table at 0x432BE4):
       below the lower limit, levelIndex goes up; at or above the upper limit, it goes down. The limits are multiplied by the
       entry's byte +0x1F4. When levelActive is zero and levelIndex is not, levelActive is set, levelPeriod gets 0x586810 (resource 0x4F)
       and the level and the cycle are zeroed. At or above 100 times the factor, levelActive and levelIndex are zeroed. */
    void AdjustLevel(int32_t value, int32_t unused);

    /* 0x434680 (thiscall, two arguments: a record flag and a flag that skips garrisonSettlerId; ret 8; returns int32). The name is a guess.
       From the end of the id list down to index 0: the first index whose record flag (+0xE9, 12-byte records) equals the first
       argument and whose id is nonzero, and, when the second argument is nonzero, whose id is not garrisonSettlerId. Else -1. */
    int32_t FindGarrisonSlot(uint8_t recordFlag, uint8_t skipField184);

    /* 0x4338D0 (thiscall, one argument: the object; ret 4). The name is a guess. Updates the four counters class2SlotCounter, class3ClassCounter,
       class2ClassCounter (the class counters) and class3Capacity, class2Capacity (their capacities) and calls the 0x455B50 and 0x4558E0 checks on the
       settler table for the owner. When every counter is zero and the object's player is the local one, 0x4F5E80 shows the
       message 0x99D at the object's position. */
    void UpdateGarrisonCounters(game::simulation::ObjectBase *obj);

    /* 0x433E70 (thiscall, no arguments; ret 0; reached by the jumps of ClearField182AndRunState and ClearField184AndRunState).
       The name is a guess. Finds the garrison slot to refill (garrisonSettlerId, the index, the count), then either finds a settler cell
       near the owner's position (NeighbourWalk) or takes the id of the list, and calls AssignSlot with the free direction. */
    void SeekGarrisonTarget();

    /* 0x4347D0 (thiscall, one argument: the building; ret 4). The name is a guess. Sends the CEntityEvent (event 9, type 0,
       data0 the ownerId, data1 and data2 zero) to each object of the building's id list (+0x5C), clears that list, then zeroes
       class3ClassCounter and class2ClassCounter. The EH frame (FuncInfo 0x60EE68, no try block) is not reproduced: its only unwind action stores the
       event's vtable. Callers: Slot23, Slot31 and SeekGarrisonTarget. */
    void ReleaseBuildingObjects(game::simulation::CBuilding *building);

    /* 0x433180 (thiscall, two arguments: the class (2 or 3) and a flag byte; ret 8; bool in al). The name is a guess. Class 3 uses
       class3Capacity (byte +0xDE of the type entry) and the sum count + class3ClassCounter; class 2 uses class2Capacity (byte +0xDD) and
       class2SlotCounter + class2ClassCounter. When the counter is below its capacity and the sum is below the capacity, a zero flag takes the place (the
       counter and the class counter go up by one); a nonzero flag only tests. Any other class gives false. */
    bool TryReservePlace(int32_t cls, uint8_t testOnly);
    /* 0x433C20 (thiscall, one argument: the class; ret 4; returns bool): TryReservePlace(cls, 0), the test flag clear. The name is a
       guess from the use (the soldier's class check of the building). */
    bool ReserveClassPlace(int32_t cls) { return TryReservePlace(cls, 0); }

    /* 0x4335C0 (thiscall, two arguments: the building and an index into the id list; ret 8; void). The name is a guess. Takes the
       id at the index out of the list (the word is zeroed) and lowers the class counter of the record: count when the record flag
       at +0xE9 is set, else class2SlotCounter. The settler of the id leaves the logic update (slot 26); its flags get the class byte of the
       byte table at 0x72E0B4 (indexed by the settler's type) in the low nibble, and 0x30000. CSettlers::CreateRole (race, type) makes
       its new role, which AssignFleeRole takes. Then CSettlers::Report (id, the x and y of point48), ObjectBase::Reregister (the
       0x526010 registration), the flags become (flags & ~0x8000) | 0x2100, and the AI manager's slot 11 gets (0x15, the settler's
       player, the id, the building's id). The EH frame has no try block and is not reproduced. Callers: Slot25, ReconcileGarrison
       (0x4332C0) and the unnamed function at 0x433590 (the call at 0x4335AB). */
    void ReleaseIdToSettler(game::simulation::CBuilding *building, int32_t index);
    /* 0x433410 (thiscall, one argument: the object; ret 4; void). The name is a guess: the object's id leaves the id list (see the
       .cpp, CMilitaryBuildingRole_ReleaseObjectSlot.cpp). Calls AreaCheckOfObject, CBuilding::CellOfPoint4C, FillReservedSlot,
       RefillClassTwoSlots and ReleaseIdToSettler. */
    void ReleaseObjectSlot(game::simulation::ObjectBase *obj);

    /* 0x432430 (thiscall, two arguments: the building and the id of a settler; ret 8; bool in al). The name is a guess. The settler
       of race 3 (DarkTribe) gives true at once. Otherwise byte +0x1D is set. With the debug flag 0x6E7E4C set, 0x401D60 (cdecl)
       traces x, y, the type and the player of the building, and the result is false. Else ReleaseField182Target runs, and then:
       same owner: the AI manager's slot 11 (10, the owner, the building's id, 0) and the event 0x2BD with the building's id.
       Other owner: 0x476030 (cdecl) with the building's id, the message 0x99E for the local player, the event 0x2BF, RemoveId of the
       building's id on the input processor (local player), 0x4282D0 on the building lists (the building's id and the other owner),
       the cell of the position is cleared, FootprintWalk, UpdateTerritory, MarkFootprint, the cell gets the building's id, 0x4BA2A0 on the
       statistics (other owner, owner, type), and the AI slot 11 (3, the other owner, the building's id, the owner). Both paths end
       with UpdateTerritory and AssignField182Target(building, 0), and the result is false. The EH frame has no try block and is not
       reproduced. Caller: Slot19. */
    bool ApproachSettler(game::simulation::CBuilding *building, uint32_t id);

    /* 0x401CF0 (cdecl, three arguments: the type and two out pointers; ret 0; static): the spiral count and the second value of a
       military type. Type 0x2E gives 0xDAB and 0x25, 0x2F gives 0xF9F and 0x28, 0x30 gives 0x1387 and 0x2C; any other type gives 0
       and 0 (both out values are written on every path). The first out is the count that MarkOwnedSpiral walks. */
    static void RangeOfType(uint32_t type, int32_t *count, int32_t *second);

    /* 0x401D60 (cdecl, four arguments: x, y, type and player; ret 0; static): the spiral marking, called by ApproachSettler
       (0x432430) on its debug path. The count of
       RangeOfType (only when above 0) runs the loop k = 0 .. count INCLUSIVE (count is the last index:
       3499, 3999 or 4999). Each step takes the offset pair at 0x66E6EC + 4k (dx, then dy at +1, signed bytes) and the cell (x + dx, y + dy),
       checked against the width 0x6829A8 with unsigned compares on both coordinates. The cell's word (the pointer 0x9A4124, one word
       per cell) selects the 20-byte record at 0x9040F8 + 20 * word; when the low nibble of its first dword equals the player, the
       flag byte at the pointer 0x681CF0 (index y * width + x) gets 0x80. The second out of RangeOfType is not used. */
    static void MarkOwnedSpiral(int32_t x, int32_t y, uint32_t type, uint32_t player);

    /* 0x401E30 (cdecl, two arguments: x, y; ret 0; static): the territory around (x, y) is worked out again. Every building
       within 100 cells whose role has hasTarget set and whose type has a range (RangeOfType) puts its strength on the cells of its
       range into a 101 x 101 window around (x, y). Then each cell of ring 40 around (x, y) gets the flag 0x80 when a player
       has strength there, and changes to the strongest player's ownership when its owner has none. */
    static void UpdateTerritory(int32_t x, int32_t y);

    /* the fields after the IBuildingRole part (its size is 0x178) */
    void    *typeEntry;      /* +0x178: the building type table entry of the object (set by SetEntry; 0x350 bytes each) */
    uint8_t  count;          /* +0x17C: a counter of the building (its meaning is not known; the dump prints it) */
    /* the garrison counters: a slot counter (+0x17C class 3, +0x17D class 2) and a class counter (+0x17E class 3, +0x17F class 2)
       per building class; the capacities (+0x180 class 3, +0x181 class 2) are copied from the type entry by LoadBytesFromEntry
       and lowered by ReleaseObjectSlot. The evidence is the use in TryReservePlace (0x433180), Slot20, Slot31 and
       ReleaseBuildingObjects (0x4347D0). The names are guesses from that use. */
    uint8_t   class2SlotCounter;      /* +0x17D: the class-2 slot counter, lowered by RefillClassTwoSlots (0x4337C0) */
    uint8_t   class3ClassCounter;      /* +0x17E: the class-3 class counter, lowered by Slot31 and Slot20, zeroed by 0x4347D0 */
    uint8_t   class2ClassCounter;      /* +0x17F: the class-2 class counter, lowered by Slot31 and Slot20, zeroed by 0x4347D0 */
    uint8_t   class3Capacity;      /* +0x180: the class-3 capacity (byte +0xDE of the type entry) */
    uint8_t   class2Capacity;      /* +0x181: the class-2 capacity (byte +0xDD of the type entry) */
    uint16_t  targetSettlerId;      /* +0x182: the id of the settler that the building targets (AssignField182Target, the flag 0x10000) */
    uint16_t  garrisonSettlerId;      /* +0x184: the id of the garrison settler being refilled (SeekGarrisonTarget); a guess from the use */
    char      pad186[2];
    int32_t   field188;      /* +0x188: printed by the dump (unsigned) */
    int32_t   levelIndex;      /* +0x18C: the level index, moved by one per AdjustLevel step (0x432AE0 switches on it minus one) */
    uint8_t   levelActive;      /* +0x190: set when the level index is raised from zero (AdjustLevel), cleared at the top level */
    char      pad191[3];
    int32_t   levelPeriod;      /* +0x194: frames of resource 0x4F (AdjustLevel); the divisor of the cycle in BaseStep */
    uint8_t  ctorFlag;       /* +0x198: the allocator byte of the vector at +0x198 (the stream constructor stores 0; never read) */
    char     pad199[0x19C - 0x199];
    void    *buffer19C;      /* +0x19C: a buffer of the building, freed by ReleaseBuffers (the name is from its use) */
    int32_t  buffer19CEnd;       /* +0x1A0: end of the word vector at buffer19C (the count is (end - begin) / 2 in Dump); cleared by ReleaseBuffers */
    int32_t  buffer19CCap;       /* +0x1A4: capacity of that vector (the third word of the vector at +0x198); cleared by ReleaseBuffers */
    uint8_t  ctorFlag2;      /* +0x1A8: the allocator byte of the id vector (the stream constructor stores 0; never read) */
    char     pad1A9[0x1AC - 0x1A9];
    uint16_t *idsBegin;      /* +0x1AC: the vector of object ids (the garrison, by RangeTally's use), begin; freed first by
                                ReleaseBuffers */
    uint16_t *idsEnd;        /* +0x1B0: end */
    uint16_t *idsCap;        /* +0x1B4: capacity */
};

/* the class adds fields to IBuildingRole, so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CMilitaryBuildingRole, typeEntry) == 0x178, "typeEntry");
static_assert(offsetof(CMilitaryBuildingRole, count) == 0x17C, "count");
static_assert(offsetof(CMilitaryBuildingRole, class2SlotCounter) == 0x17D, "class2SlotCounter");
static_assert(offsetof(CMilitaryBuildingRole, class2Capacity) == 0x181, "class2Capacity");
static_assert(offsetof(CMilitaryBuildingRole, targetSettlerId) == 0x182, "targetSettlerId");
static_assert(offsetof(CMilitaryBuildingRole, garrisonSettlerId) == 0x184, "garrisonSettlerId");
static_assert(offsetof(CMilitaryBuildingRole, field188) == 0x188, "field188");
static_assert(offsetof(CMilitaryBuildingRole, levelIndex) == 0x18C, "levelIndex");
static_assert(offsetof(CMilitaryBuildingRole, levelActive) == 0x190, "levelActive");
static_assert(offsetof(CMilitaryBuildingRole, levelPeriod) == 0x194, "levelPeriod");
static_assert(offsetof(CMilitaryBuildingRole, ctorFlag) == 0x198, "ctorFlag");
static_assert(offsetof(CMilitaryBuildingRole, buffer19C) == 0x19C, "buffer19C");
static_assert(offsetof(CMilitaryBuildingRole, buffer19CEnd) == 0x1A0, "buffer19CEnd");
static_assert(offsetof(CMilitaryBuildingRole, buffer19CCap) == 0x1A4, "buffer19CCap");
static_assert(offsetof(CMilitaryBuildingRole, ctorFlag2) == 0x1A8, "ctorFlag2");
static_assert(offsetof(CMilitaryBuildingRole, idsBegin) == 0x1AC, "idsBegin");
static_assert(offsetof(CMilitaryBuildingRole, idsEnd) == 0x1B0, "idsEnd");
static_assert(offsetof(CMilitaryBuildingRole, idsCap) == 0x1B4, "idsCap");
#pragma clang diagnostic pop
static_assert(sizeof(CMilitaryBuildingRole) == 0x1B8, "the military object is 0x1B8 bytes");

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
game::roles::buildings::CMilitaryBuildingRole *CC_THISCALL S4R_CMilitaryBuildingRole_ScalarDeleting(game::roles::buildings::CMilitaryBuildingRole *self, unsigned flags);
void CC_THISCALL S4R_CMilitaryBuildingRole_ReleaseBuffers(game::roles::buildings::CMilitaryBuildingRole *self);
int CC_THISCALL S4R_CMilitaryBuildingRole_TypeId(game::roles::buildings::CMilitaryBuildingRole *self);
int CC_THISCALL S4R_CMilitaryBuildingRole_Kind(game::roles::buildings::CMilitaryBuildingRole *self);
void CC_THISCALL S4R_CMilitaryBuildingRole_Dump(game::roles::buildings::CMilitaryBuildingRole *self, void *stream);
game::roles::buildings::CMilitaryBuildingRole *CC_THISCALL S4R_CMilitaryBuildingRole_ConstructForLoad(game::roles::buildings::CMilitaryBuildingRole *self, void *stream); /* 0x431D70 (ret 4) */
void CC_THISCALL S4R_CMilitaryBuildingRole_SetEntry(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj);
void CC_THISCALL S4R_CMilitaryBuildingRole_BaseStep(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::CBuilding *building);
int32_t CC_THISCALL S4R_CMilitaryBuildingRole_Slot13(game::roles::buildings::CMilitaryBuildingRole *self, int32_t unused);
int32_t CC_THISCALL S4R_CMilitaryBuildingRole_Slot14(game::roles::buildings::CMilitaryBuildingRole *self, int32_t unused);
int32_t CC_THISCALL S4R_CMilitaryBuildingRole_Slot27(game::roles::buildings::CMilitaryBuildingRole *self, int32_t size); /* 0x433120 */
void CC_THISCALL S4R_CMilitaryBuildingRole_Slot22(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *object, int32_t flag); /* 0x434300 */
uint8_t CC_THISCALL S4R_CMilitaryBuildingRole_Slot19(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj, uint32_t id); /* 0x432790 (ret 8) */
void CC_THISCALL S4R_CMilitaryBuildingRole_Slot17(game::roles::buildings::CMilitaryBuildingRole *self, int32_t unused);
int32_t CC_THISCALL S4R_CMilitaryBuildingRole_ReturnField180(game::roles::buildings::CMilitaryBuildingRole *self, int32_t unused); /* 0x433271 */
uint32_t CC_THISCALL S4R_CMilitaryBuildingRole_ReturnFieldByIndex(game::roles::buildings::CMilitaryBuildingRole *self, int32_t index); /* 0x433260 (ret 4) */
void CC_THISCALL S4R_CMilitaryBuildingRole_Slot3(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x432C00 */
void CC_THISCALL S4R_CMilitaryBuildingRole_StartShield(game::roles::buildings::CMilitaryBuildingRole *self, int32_t time); /* 0x434860 (ret 4) */
uint8_t CC_THISCALL S4R_CMilitaryBuildingRole_Slot10(game::roles::buildings::CMilitaryBuildingRole *self); /* 0x432F80 */
uint8_t CC_THISCALL S4R_CMilitaryBuildingRole_Slot11(game::roles::buildings::CMilitaryBuildingRole *self); /* 0x432FD0 */
void CC_THISCALL S4R_CMilitaryBuildingRole_Slot20(game::roles::buildings::CMilitaryBuildingRole *self, int32_t id); /* 0x433340 */
uint32_t CC_THISCALL S4R_CMilitaryBuildingRole_Slot23(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj, const int32_t *rec); /* 0x4341C0 */
void CC_THISCALL S4R_CMilitaryBuildingRole_Slot25(game::roles::buildings::CMilitaryBuildingRole *self, int32_t value); /* 0x433000 */
void CC_THISCALL S4R_CMilitaryBuildingRole_Slot29(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x433070 */
void CC_THISCALL S4R_CMilitaryBuildingRole_Slot31(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj, int32_t id); /* 0x434750 */
void CC_THISCALL S4R_CMilitaryBuildingRole_Slot6(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x432270 */
void CC_THISCALL S4R_CMilitaryBuildingRole_LoadBytesFromEntry(game::roles::buildings::CMilitaryBuildingRole *self); /* 0x433C00 */
CC_STDCALL uint8_t S4R_CMilitaryBuildingRole_AreaCheckOfObject(game::simulation::ObjectBase *obj); /* 0x433290 (stdcall, ret 4) */
void CC_THISCALL S4R_CMilitaryBuildingRole_ClearField182AndRunState(game::roles::buildings::CMilitaryBuildingRole *self); /* 0x433E40 */
void CC_THISCALL S4R_CMilitaryBuildingRole_ClearField184AndRunState(game::roles::buildings::CMilitaryBuildingRole *self); /* 0x433E60 */
int32_t CC_THISCALL S4R_CMilitaryBuildingRole_GarrisonIndexOf(game::roles::buildings::CMilitaryBuildingRole *self, int32_t id); /* 0x434700 */
void CC_CDECL S4R_CMilitaryBuildingRole_RangeOfType(uint32_t type, int32_t *count, int32_t *second); /* 0x401CF0 (cdecl, ret 0) */
void CC_CDECL S4R_CMilitaryBuildingRole_MarkOwnedSpiral(int32_t x, int32_t y, uint32_t type, uint32_t player); /* 0x401D60 (cdecl, ret 0) */
void CC_CDECL S4R_CMilitaryBuildingRole_UpdateTerritory(int32_t x, int32_t y); /* 0x401E30 (cdecl, ret 0) */

void CC_THISCALL S4R_CMilitaryBuildingRole_StepAndDraw(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record); /* 0x432CA0 */
void CC_THISCALL S4R_CMilitaryBuildingRole_ReleaseField182Target(game::roles::buildings::CMilitaryBuildingRole *self, uintptr_t unused); /* 0x433DA0 (ret 4) */
void CC_THISCALL S4R_CMilitaryBuildingRole_ArmField182Target(game::roles::buildings::CMilitaryBuildingRole *self, uintptr_t unused); /* 0x433E00 (ret 4) */
void CC_THISCALL S4R_CMilitaryBuildingRole_FillReservedSlot(game::roles::buildings::CMilitaryBuildingRole *self); /* 0x4336F0 (ret 0) */
void CC_THISCALL S4R_CMilitaryBuildingRole_AssignField182Target(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::CBuilding *building, uint8_t flag); /* 0x433CF0 (ret 8) */
void CC_THISCALL S4R_CMilitaryBuildingRole_RefillClassTwoSlots(game::roles::buildings::CMilitaryBuildingRole *self); /* 0x4337C0 (ret 0) */
void CC_THISCALL S4R_CMilitaryBuildingRole_ReleaseBuildingObjects(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x4347D0 (ret 4) */
bool CC_THISCALL S4R_CMilitaryBuildingRole_ReserveClassPlace(game::roles::buildings::CMilitaryBuildingRole *self, int32_t cls); /* 0x433C20 (ret 4) */
bool CC_THISCALL S4R_CMilitaryBuildingRole_TryReservePlace(game::roles::buildings::CMilitaryBuildingRole *self, int32_t cls, uint8_t testOnly); /* 0x433180 (ret 8) */
void CC_THISCALL S4R_CMilitaryBuildingRole_ReleaseIdToSettler(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj, int32_t index); /* 0x4335C0 (ret 8) */
void CC_THISCALL S4R_CMilitaryBuildingRole_ReleaseObjectSlot(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x433410 (ret 4) */
bool CC_THISCALL S4R_CMilitaryBuildingRole_ApproachSettler(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj, uint32_t id); /* 0x432430 (ret 8) */
void CC_THISCALL S4R_CMilitaryBuildingRole_ReleaseField184Target(game::roles::buildings::CMilitaryBuildingRole *self, uint8_t flag); /* 0x432710 (ret 4) */
void CC_THISCALL S4R_CMilitaryBuildingRole_ReconcileGarrison(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x4332C0 (ret 4) */
int32_t CC_THISCALL S4R_CMilitaryBuildingRole_AssignSlot(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj, int32_t index, int32_t mode, uint8_t flag); /* 0x4329F0 (ret 0x10) */
void CC_THISCALL S4R_CMilitaryBuildingRole_AdjustLevel(game::roles::buildings::CMilitaryBuildingRole *self, int32_t value, int32_t unused); /* 0x432AE0 (ret 8) */
int32_t CC_THISCALL S4R_CMilitaryBuildingRole_FindGarrisonSlot(game::roles::buildings::CMilitaryBuildingRole *self, uint8_t recordFlag, uint8_t skipField184); /* 0x434680 (ret 8) */
void CC_THISCALL S4R_CMilitaryBuildingRole_UpdateGarrisonCounters(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x4338D0 (ret 4) */
void CC_THISCALL S4R_CMilitaryBuildingRole_SeekGarrisonTarget(game::roles::buildings::CMilitaryBuildingRole *self); /* 0x433E70 (ret 0) */

#endif
