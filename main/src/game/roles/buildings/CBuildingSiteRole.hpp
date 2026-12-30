/* game/roles/buildings/CBuildingSiteRole.hpp - the building role of a construction site (RTTI CBuildingSiteRole, vtable 0x5C50E0),
   derived from IBuildingRole (game/roles/IBuildingRole.hpp). The role object is at the building's +0x58 like the other building roles.
   The site takes the material of its building from two kinds of pile objects (the pile ids at +0x1B0, +0x1B2, +0x1B4); their
   virtual slot 10 gives the amount the pile holds (the pile classes are another family: BOUNDARY).

   Rebuilt here (vtable slot, index = offset / 4):
     0  0x42A900 TypeId                       2  0x42A930 scalar deleting destructor (calls Destruct 0x42A950)
     5  0x42B2F0 StepAndDraw (no base step; see the .cpp)
     6  0x42B170 Slot6 (the table entry, the needs, the sums; calls 0x585FA0, PlaceCellsAndPiles, 0x470C70, the AI manager's slot 11 by address)
     24 0x42C8F0 SendDeliveries (the delivered material of the three piles, sent in batches of eight; calls 0x41B6F0 by address)
     9  0x42C6D0 Slot9 (toggles claimMode and runs one of two groups of helpers; calls the members OwnerCellRecordWord, ReleaseFlaggedSector, ReleaseSectorByFlagC, ReleaseSectorByFlag9, CheckDeactivateUrgentBuilder; 0x42CAE0, 0x42CBA0, 0x42CCF0, 0x42CC60 by address)
     7  0x42B0F0 SetFrameTable (the type table record; calls 0x42A690, not rebuilt)
     10 0x42A910 returns true                 13 0x42C7C0 Stock (the amount still needed of a material kind)
     14 0x42C8A0 PileIdOf (the pile id of a material kind)
     17 0x42C8E0 no-op                        19 0x42C3A0 returns true
     20 0x42A8E0 no-op (Init)                 23 0x42A920 no-op
     28 0x42A8F0 returns 0
   Also rebuilt: slot 1 0x42ACB0 (the debug dump; its float goes through TextWriter::PutFloatBits), slot 3 0x42B3C0 (the mode
   state machine; jump table 0x42BB30), slot 8 0x42C3F0 (start or stop the site), slot 11 0x42C560 (CrushBuilding), slot 22
   0x42D4F0 (the statistics writer; its event is 0x25C or 0x25A).
   Not rebuilt (still the original code): none of the slots above. The helpers 0x42BD90 (AssignDiggerToSite),
   0x42BE60 (AssignBuilderToSite), 0x42BFD0 (UpdateSectorsOf), 0x42BC70 (ClearFootprintWords), 0x42C200 (MarkBuildingReady),
   0x42CA90 (ClearGridSlot), 0x42CAE0 (ClaimSectorFor7), 0x42CBA0 (ClaimSectorFor32), 0x42CC60 (ClaimSectorByFlagA) and
   0x42CCF0 (ClaimSectorByFlag9) are members now. Helper 0x42C3B0 is not
   rebuilt as a member; 0x42AC60 (OwnerCellRecordWord), 0x42CDA0, 0x42CDE0, 0x42CE10, 0x42CEA0 and 0x42C9E0 (ReleaseOwnerCellSectors)
   are members now; 0x42B2A0 is rebuilt as SetSiteSlotAndSize; 0x42C740 (AnyPileHasAvailable), 0x42CEE0 (PlaceCellsAndPiles) and
   0x42D460 (ProgressPercent) are members too. Still by address: 0x47A1D0, 0x402970. 0x42A690 is not a member of this
   class: it reads the typeRecord of TypedBuildingRole (+0x178) and CBuilding::Refresh calls it on any building role; it stays raw.
   The default constructor 0x42A800 and the stream constructor 0x42A960 are rebuilt (ConstructFromStream).

   Fields from the constructors, the stream loader, the slots above and the dump. The names come from the use; the
   meaning of most of them is a guess (see the field comments). */
#ifndef S4R_CBUILDINGSITEROLE_HPP
#define S4R_CBUILDINGSITEROLE_HPP

#include "game/info/CBuildingSiteInfo.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "msvc6.h"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CBuildingSiteRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
}

namespace game {
namespace roles {
namespace buildings {

class CBuildingSiteRole final : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CBuildingSiteRole() {}
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { Slot3(reinterpret_cast<game::simulation::ObjectBase *>(building)); }
    void BeginRole(game::simulation::ObjectBase *object) override { Slot6(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SetFrameTable(object); }
    void VirtualSlot8() override { Slot8(); }
    void VirtualSlot9() override { Slot9(); }
    uint8_t VirtualSlot10() override { return ReturnTrue() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return CrushBuilding() ? 1 : 0; }
    uint32_t VirtualSlot13(int32_t value) override { return static_cast<uint32_t>(Stock(static_cast<int>(value))); }
    uint32_t VirtualSlot14(int32_t value) override { return static_cast<uint32_t>(PileIdOf(static_cast<int>(value))); }
    uint32_t VirtualSlot17(uint32_t value) override { NoOpSlot17(static_cast<int>(value)); return 0; }
    uint8_t VirtualSlot19(game::simulation::ObjectBase *object, uint32_t id) override { return ReturnTrueSlot19(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(id)) ? 1 : 0; }
    void VirtualSlot20(int32_t value) override { Init(static_cast<int>(value)); }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { Slot22(object, static_cast<uint8_t>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { NoOpSlot23(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(reinterpret_cast<uintptr_t>(event))); return 0; }
    void DeliverForBuilding(game::simulation::CBuilding *building) override { SendDeliveries(reinterpret_cast<game::simulation::ObjectBase *>(building)); }
    int32_t RoleKind() override { return static_cast<int32_t>(ReturnZero()); }

    static const float &ProgressZero() { static const float value = 0x0.0p+0f; /* 0 */ return value; } /* float constant used as the zero operand of ProgressPercent (guess) */
    static const float &ProgressK2() { static const float value = 0x1.47ae140000000p-7f; /* 0.009999999776 */ return value; } /* float constant of ProgressPercent (guess) */
    static const float &ProgressK3() { static const float value = 0x1.9000000000000p+6f; /* 100 */ return value; } /* float constant of ProgressPercent (guess) */
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::buildingSiteRole; } /* the role type id returned by slot 0 */

    /* The statistics block of slot 22 at 0x794AF0 (the event's lParam); the names are guesses from the writes. Its dword +4 is the
       site info record: game::info::CBuildingSiteInfo::Instance().field04. */
    static uint8_t &StatType() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0x8u)); } /* +8: low byte of the object's type word */
    static uint8_t &StatRace() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0x9u)); } /* +9: the object's race */
    static uint8_t &StatFlagB() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0xBu)); } /* +0xB: set to 1 (the eye catcher's AFB is the same byte) */
    static uint8_t &StatOwnerBit12() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0xCu)); } /* +0xC: bit 12 of the owner object's flags (the eye catcher's AFC) */
    static uint8_t &StatEntryPos() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0xDu)); } /* +0xD: 1 when the type entry's dword +0x1EC is above zero */
    static uint8_t &StatCellFlag() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0xEu)); } /* +0xE: the helper 0x42D460 (the site's float test) */
    static uint8_t &StatCount0() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0xFu)); } /* +0xF: CountOf(player, type, 0) */
    static uint8_t &StatCount1() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0x10u)); } /* +0x10: CountOf(player, type, 1) */
    static uint8_t &StatEntry1DE() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0x11u)); } /* +0x11: the entry's signed byte +0x1DE, through 0x49A900 */
    static uint8_t &StatEntry1DF() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0x12u)); } /* +0x12: the entry's signed byte +0x1DF, through 0x49A960 */
    static uint8_t &StatMat7Kind() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0x14u)); } /* +0x14: 7 when the material 7 gap is not zero, else 0 */
    static uint8_t &StatMat7Gap() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0x15u)); } /* +0x15: the material 7 gap */
    static uint8_t &StatMat32Kind() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0x16u)); } /* +0x16: 0x20 when the material 0x20 gap is not zero */
    static uint8_t &StatMat32Gap() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0x17u)); } /* +0x17: the material 0x20 gap */
    static uint8_t &StatMat14Kind() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0x18u)); } /* +0x18: 0xE when the material 0xE gap is not zero */
    static uint8_t &StatMat14Gap() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0x19u)); } /* +0x19: the material 0xE gap */
    static uint8_t &StatPile7Slot15() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0x1Au)); } /* +0x1A: the pile 7's virtual slot 15 */
    static uint8_t &StatPile7Amount() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0x1Bu)); } /* +0x1B: the pile 7's amount (slot 10) */
    static uint8_t &StatPile32Slot15() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0x1Cu)); } /* +0x1C: the pile 0x20's virtual slot 15 */
    static uint8_t &StatPile32Amount() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0x1Du)); } /* +0x1D: the pile 0x20's amount (slot 10) */
    static uint8_t &StatPile14Slot15() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0x1Eu)); } /* +0x1E: the pile 0xE's virtual slot 15 */
    static uint8_t &StatPile14Amount() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0x1Fu)); } /* +0x1F: the pile 0xE's amount (slot 10) */
    static uint8_t &StatFlag1B8() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingSiteInfo::Instance()) + 0x20u)); } /* +0x20: the site's claimMode */
    /* 0x42A800 (thiscall, no arguments; ret 0; returns the object): the default constructor. Calls the base constructor
       0x428D10 (original), stores the vptr 0x5C50E0 and zeroes the fields of the site; gridSlot = -1 and nextItem = 1 */
    explicit CBuildingSiteRole(Created created);

    /* 0x42A960 (thiscall, one argument: the stream; ret 4; returns the object): the stream constructor (the save load).
       Calls the base stream constructor 0x428D70 (IBuildingRole::LoadFromStream, hooked), stores the vptr, reads the version (1), the fields and the
       float token at +0x1C4 */
    CBuildingSiteRole *ConstructFromStream(io::stream::TextReader &stream);


    /* 0x42A930 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2, the scalar deleting destructor.
       Runs Destruct and, with bit 0 of the flags, frees the block (0x5AFEF6, cdecl) */
    CBuildingSiteRole *ScalarDeleting(unsigned flags);

    /* 0x42A900 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x628974) */
    int TypeId() override;

    /* 0x42A910 (thiscall, no arguments; ret 0): virtual slot 10, returns true */
    bool ReturnTrue();

    /* 0x42A8E0 (thiscall, one argument, unused; ret 4): virtual slot 20 (Init of IBuildingRole), no-op for the site */
    void Init(int unused);

    /* 0x42ACB0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. The base dump (0x429070, IBuildingRole::Dump)
       first, then the fields in the original's order, each as ' ' value ' ' (the bytes as int, the words as unsigned short, the flags
       as bool). The float at +0x1C4 is written by TextWriter::PutFloatBits (the NaN and infinity zeroing is there). See the .cpp */
    void Dump(io::stream::TextWriter &stream) override;

    /* 0x42A920 (thiscall, two arguments; ret 8): virtual slot 23, no-op */
    void NoOpSlot23(int a, int b);

    /* 0x42A8F0 (thiscall, no arguments; ret 0): virtual slot 28, returns 0 */
    int ReturnZero();

    /* 0x42C8E0 (thiscall, one argument; ret 4): virtual slot 17, no-op */
    void NoOpSlot17(int unused);

    /* 0x42C3A0 (thiscall, two arguments; ret 8): virtual slot 19, returns true (the arguments are not used) */
    bool ReturnTrueSlot19(int a, int b);

    /* 0x42B3C0 (thiscall, one argument: the object; ret 4): virtual slot 3, the mode state machine of the site (the mode at +0x18C
       selects a case 2..8 through the jump table 0x42BB30). Returns void; the caller discards eax. See the .cpp */
    void Slot3(game::simulation::ObjectBase *obj);

    /* 0x42B2F0 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. See the .cpp */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;

    /* 0x42B0F0 (thiscall, one argument: the object; ret 4): virtual slot 7. See the .cpp */
    void SetFrameTable(game::simulation::ObjectBase *obj);

    /* 0x42B170 (thiscall, one argument: the object; ret 4): virtual slot 6. See the .cpp */
    void Slot6(game::simulation::ObjectBase *obj);

    /* 0x42C3F0 (thiscall, no arguments; ret 0): virtual slot 8. Traces and starts or stops the site (flag 0x1000 of the object).
       The fs:[0] frame is not reproduced (no catch). See the .cpp */
    void Slot8();

    /* 0x42C560 (thiscall, no arguments; ret 0; returns true): virtual slot 11, the crush of the building (grid cells of the site
       are cleared in mode 2). The fs:[0] frame is not reproduced (no catch). See the .cpp */
    bool CrushBuilding();

    /* 0x42D4F0 (thiscall, two arguments: the object and the flag; ret 8): virtual slot 22, the site's statistics writer. Fills the
       statistics block at 0x794AF0 and sends the event 0x25C (flag low byte not zero) or 0x25A. The fs:[0] frame is not reproduced
       (no catch). See the .cpp */
    void Slot22(game::simulation::ObjectBase *obj, uint8_t flag);

    /* 0x42C8F0 (thiscall, one argument: the object; ret 4): virtual slot 24. Sends the delivered material of each pile */
    void SendDeliveries(game::simulation::ObjectBase *obj);

    /* 0x42CA20 (thiscall, one argument: the event pointer; ret 4): posts the event to each pile that is set (boardPile, stonePile,
       goldPile, in that order) through the pile object's CallPostEvent (vtable slot 20). No caller was found by the scans of the call
       sites and the vtables, so the eax the original leaves at the ret is not reproduced. */
    void PostEventToPiles(void *event);

    /* 0x42C6D0 (thiscall, no arguments; ret 0): virtual slot 9. See the .cpp */
    void Slot9();

    /* sends delivered / 2 units of one material kind from the position (x, y), in batches of at most eight (0x41B6F0) */
    void SendBatches(uint32_t x, int32_t y, uint32_t kind, uint32_t delivered);

    /* the type table record of the object (0x68CFB0): sets tableEntry, maxBuilders, boardsNeeded, stoneNeeded and goldNeeded; returns the record */
    const uint8_t *SelectTableEntry(game::simulation::ObjectBase *obj);

    /* 0x42C8A0 (thiscall, one argument: the material kind; ret 4): virtual slot 14. Kind 7 gives the pile id at +0x1B0, kind
       0xE the one at +0x1B4, kind 0x20 the one at +0x1B2; any other kind gives 0 */
    uint16_t PileIdOf(int kind);

    /* 0x42C7C0 (thiscall, one argument: the material kind; ret 4): virtual slot 13. For the kinds 7, 0xE and 0x20: 0 when the
       kind's flag (need) is zero, else need - delivered - the pile's amount (the pile's virtual slot 10). Other kinds give 0 */
    int Stock(int kind);

    /* 0x42B2A0 (thiscall, two arguments: the grid slot and the size; ret 8; not virtual): a helper of the site's slots. A size
       of 1 or less zeroes +0x184 (the size class) and +0x188 (the size) and leaves gridSlot as it is. Otherwise it stores the
       slot at gridSlot (+0x180) and the size at +0x188, and the size class at +0x184 = (size + 16) / 32 + 1, at most 8 */
    void SetSiteSlotAndSize(int slot, int size);

    /* 0x42C740 (thiscall, no arguments; ret 0; not virtual; returns 1 or 0 in eax): true when one of the piles that are set (boardPile,
       stonePile, goldPile, in that order) has an available item: its byte +0x45 is above its byte +0x46 (unsigned). The name is a guess. */
    bool AnyPileHasAvailable();

    /* 0x42BB50 (thiscall, one stack argument: the amount of work; ret 4; not virtual; no result). The work counter (+0x19C)
       gets the amount. While it is at least 200 times the counter at +0x1C0 (signed), one item goes to the first set pile
       (boardPile, stonePile, goldPile, in that order) whose byte +0x45 is above its byte +0x46 (unsigned): that pile's delivered byte
       (+0x194 boardsDelivered, +0x196 stonesDelivered, +0x198 goldDelivered) goes up, +0x1C0 goes up, and CPile::TakeAmount(1) runs.
       Called by CBuilderRole::GetJob. The name is a guess. */
    void AddWork(int32_t amount);

    /* 0x42CEE0 (thiscall, one stack argument: the object; ret 4; not virtual; no result). Called by Slot6 only. The object's type
       word 0x31 or 0x50 takes a short branch (the footprint rows only, mode 6). Otherwise the cells of the footprint are laid out
       (the ground change, the flags, the owner ring that fills six records), the lists at +0x330 and +0x340 follow, the records
       with a value of at least 1 go to 0x40E8D0 (not rebuilt), the three piles are created and given to the object, and the mode
       is 4 or 2 by the record kind. See the .cpp */
    void PlaceCellsAndPiles(game::simulation::ObjectBase *obj);

    /* not in the original (the cheat "!tugurium"): the materials count as delivered and the work as done. With no cells to
       level, the next ticks go the normal way: the settlers leave the footprint, then the building is finished. */
    void SkipConstruction();

    /* 0x42D460 (thiscall, no arguments; ret 0; not virtual; returns the value in eax): the site's progress in percent, 0 to 100.
       The x87 chain is inline asm in the .cpp. The name is a guess. */
    int32_t ProgressPercent();

    /* the fields (the base IBuildingRole ends at 0x178; the fields of the site start at 0x17C) */
    void     *tableEntry;      /* +0x178: the type table record (0x68CFB0, 848-byte records) chosen by slot 7 */
    int32_t   field17C;        /* +0x17C: read by the stream constructor, zeroed by the default one; printed by the dump */
    int32_t   gridSlot;         /* +0x180: the site's slot in CBuildingLists::siteGrids[player] (-1: none) */
    int32_t   maxDiggers;      /* +0x184 (guess): the size class of the site, (size + 16) / 32 + 1 at most 8, set by SetSiteSlotAndSize; the room for diggers is maxDiggers - diggersOnSite; zeroed by the default constructor; read by the stream constructor; printed by the dump */
    int32_t   cellsToLevel;    /* +0x188 (guess): the size of the site set by SetSiteSlotAndSize; LevelSiteCell (CDiggerRole) takes one per cell leveled; zeroed by the default constructor; read by the stream constructor; printed by the dump */
    uint8_t   siteMode;        /* +0x18C: the site's mode (slot 11 tests 2, slot 7 tests 5); read by the stream constructor */
    /* 0x42C3B0 (thiscall, one argument: the object id; ret 4; not virtual): a helper of the site's slots. The object with
       word0C 2 decrements diggersOnSite; word0C 3 decrements buildersOnSite when it is not zero. */
    void DecrementCountersOf(uint32_t id);

    /* 0x42CDA0 (thiscall, one stack argument: the sector id; ret 4; not virtual): when the flags 0x1B9, 0x1BA, 0x1BB and 0x1BC are
       all zero, the toggle claimMode is cleared and the counter at +0x14 of the sector record (the table at 0x7798A4, by id) is
       decremented. Its callers (0x42CE40 and 0x42CEA0's group) read nothing from eax. */
    void ReleaseSectorIfIdle(uint32_t sectorId);

    /* 0x42CDE0 (thiscall, one stack argument: the sector id; ret 4; not virtual): when flag 0x1BB is set, it is cleared, the
       counter at +0x1C of the sector record (the table at 0x7798A4, by id) is decremented, and ReleaseSectorIfIdle runs. */
    void ReleaseFlaggedSector(uint32_t sectorId);

    /* 0x42CEA0 (thiscall, one stack argument: the sector id; ret 4; not virtual): when flag 0x1B9 is set, it is cleared, the word
       at +0x18 of the sector record (table 0x7798A4, by id) gets the negated maxDiggers added, the byte at +0x15 is decremented,
       and ReleaseSectorIfIdle runs on the same object. */
    void ReleaseSectorByFlag9(uint32_t sectorId);

    /* 0x42CE10 (thiscall, one stack argument: the sector id; ret 4; not virtual): when stoneClaim is set, it is cleared, the byte at
       +0x1D of the sector record (the table at 0x7798A4, by id) is decremented, and ReleaseSectorIfIdle runs on the same object. */
    void ReleaseSectorByFlagC(uint32_t sectorId);

    /* 0x42C9E0 (thiscall, one stack argument, not read by the original; ret 4; not virtual): the count n of OwnerCellRecordWord;
       when n is positive, ReleaseFlaggedSector, ReleaseSectorByFlagC and ReleaseSectorByFlag9 run with n, then 0x42CE40 (not
       rebuilt) runs with n. The callers of the original pushed a record that is not read; the port takes no argument. */
    void ReleaseOwnerCellSectors();

    /* 0x42CE40 (thiscall, one stack argument: n, a positive count; ret 4; not virtual): when builderClaim is set, it is cleared after the
       trace "CheckDeactivateUrgentBuilder - DEACTIVATE for building %u" (the ownerId). The sector record n (table 0x7798A4) gets its
       byte +0x16 decremented and its word +0x1A increased by the negated byte +7 of the table entry; then ReleaseSectorIfIdle(n).
       Called by Slot9 and ReleaseOwnerCellSectors. */
    void CheckDeactivateUrgentBuilder(int32_t n);

    /* 0x42AC60 (thiscall, no arguments; ret 0; not virtual): a helper of the site's slots. When the owner's object (ownerId)
       has the kind byte 8, the record word of the owner's cell: the cell index is y * the map width + x of the object's dword
       at +0x4C (unnamed), its id comes from table A (0x9A4124), and the record at 0x9040FC + 20 * id gives its high word;
       0 otherwise. The meaning of the +0x4C dword and of the record is not known. */
    uint32_t OwnerCellRecordWord();

    /* 0x42BC70 (thiscall, one argument: the object; ret 4; not virtual): clears the footprint words of the object's cells (the
       bit rows of the record's list at +0x2D4). No return value (eax is not read by the callers). See the .cpp */
    void ClearFootprintWords(game::simulation::ObjectBase *obj);

    /* 0x42BD90 (thiscall, one argument: the object; ret 4; not virtual): counts a digger on the site (diggersOnSite) when the
       site has room; the material kind 2 goes through 0x49B8F0. See the .cpp */
    void AssignDiggerToSite(game::simulation::ObjectBase *obj);

    /* 0x42BF30 (thiscall, one argument: xy, an int[3]; ret 4; returns al): the next offset of the site. c = buildersOnSite - 1 is stored
       in offsetIndex; the position of the building (the object of ownerId, +0x18: x low word, y high word) plus the type record's
       3-byte entry c (tableEntry, bytes +8 and +9, signed) give xy[0] and xy[1]; xy[2] is the signed byte +10 of the entry. Then
       offsetIndex = c + 1, and the result is c + 1 (the old buildersOnSite). The name is a guess. */
    uint8_t NextOffset(int *xy);

    /* 0x42BE60 (thiscall, one argument: the object; ret 4; not virtual): counts a builder on the site (buildersOnSite), the kind 3
       through 0x49B8F0. Starts with the test 0x42C740 (its result is the gate). See the .cpp */
    void AssignBuilderToSite(game::simulation::ObjectBase *obj);

    /* 0x42BFD0 (thiscall, one argument: the object; ret 4; not virtual): the sector claims and releases of the object's cell
       sector (0x9040FC record) for the piles and the flag 0x1B8. See the .cpp */
    void UpdateSectorsOf(game::simulation::ObjectBase *obj);

    /* 0x42C200 (thiscall, one argument: the object; ret 4; not virtual): traces "Building nr: %u ready", releases the sector
       flags, the pile objects (slot 16 and KillPile), notifies the object list and sets the object's flags. The original's
       fs:[0] frame is not reproduced (no catch). See the .cpp */
    void MarkBuildingReady(game::simulation::ObjectBase *obj);

    /* 0x42CA90 (thiscall, one argument: the player; ret 4; not virtual): mode 4, clears the grid byte of the site's slot and the
       slot (gridSlot = -1), then releases the owner cell's sector (ReleaseSectorByFlag9) when its record word is positive */
    void ClearGridSlot(int32_t player);

    /* 0x42CAE0 (thiscall, one argument: the sector id; ret 4; not virtual): the claim of material 7 (flag 0x1BB, byte +0x1C) */
    void ClaimSectorFor7(int32_t sectorId);

    /* 0x42CBA0 (thiscall, one argument: the sector id; ret 4; not virtual): the claim of material 0x20 (flag 0x1BC, byte +0x1D) */
    void ClaimSectorFor32(int32_t sectorId);

    /* 0x42CC60 (thiscall, one argument: the sector id; ret 4; not virtual): the claim by flag 0x1BA (byte +0x16, word +0x1A) */
    void ClaimSectorByFlagA(int32_t sectorId);

    /* 0x42CCF0 (thiscall, one argument: the sector id; ret 4; not virtual): the claim by flag 0x1B9 (byte +0x15, word +0x18) */
    void ClaimSectorByFlag9(int32_t sectorId);

    /* the sector's byte +0x14 test and increment shared by the four claims (see the .cpp); false when the claim stops here */
    bool CountIdleSector(uint8_t *record);

    uint8_t   diggersOnSite;   /* +0x18D: the diggers on the site (0x42C3B0 decrements it for a digger; CDiggerRole::WalkStep tests it == 1). Read by the stream constructor */
    uint8_t   byte18E;         /* +0x18E: read by the stream constructor; NOT written by the default constructor (as the original) */
    uint8_t   byte18F;         /* +0x18F: read by the stream constructor; zeroed by the default constructor */
    uint8_t   maxBuilders;     /* +0x190: the builder limit (guess): set from the building type table (0x68CFB0, entry byte +7) by slot 6; AssignBuilderToSite stops at buildersOnSite == maxBuilders */
    uint8_t   buildersOnSite;  /* +0x191: the builders on the site (0x42C3B0 decrements it for a builder; 0x42BE60 increments it). Read by the stream constructor */
    /* offsetIndex: the cursor of NextOffset (written and read only there, the last value is c + 1); cleared by the start (0x42C4CF);
       read by the stream constructor. The name is a guess after its use. */
    uint8_t   offsetIndex;
    /* the material of the site: 7 is the board (GoodKind::Board), 0x20 the stone (GoodKind::Stone), 0xE the gold bar (GoodKind::Goldbar) */
    uint8_t   boardsNeeded;    /* +0x193: the amount needed of material 7 (from the type table, entry byte +3) */
    uint8_t   boardsDelivered; /* +0x194: the amount delivered of material 7 (the user's reading: the boards delivered); read by the stream constructor */
    uint8_t   stoneNeeded;     /* +0x195: the amount needed of material 0x20 (from the type table, entry byte +2) */
    uint8_t   stonesDelivered; /* +0x196: the amount delivered of material 0x20; read by the stream constructor */
    uint8_t   goldNeeded;      /* +0x197: the amount needed of material 0xE (from the type table, entry byte +4) */
    uint8_t   goldDelivered;   /* +0x198: the amount delivered of material 0xE; read by the stream constructor */
    int32_t   workDone;        /* +0x19C (guess): the work counter, raised by AddWork; read by the stream constructor; printed by the dump */
    int32_t   workTotal;       /* +0x1A0 (guess): set by slot 6 to 200 times the sum of the three needs (the work of all the items); read by the stream constructor */
    int32_t   drawStep;        /* +0x1A4 (guess): set by slot 6 to 0x1FFFE divided by workTotal; the step of the drawing in StepAndDraw */
    /* settlerFrameCount: the frame count of the settler job 0x35 for the owner's race (GfxSettlerFrames 0x585FA0, set by slot 6;
       CSettler and CEffects use the same helper with a job). Only stored, dumped and read by the stream constructor: the name is a guess. */
    int32_t   settlerFrameCount;        /* +0x1A8 */
    int32_t   drawProgress;    /* +0x1AC (guess): the progress of the drawing; read by the stream constructor; used and written by slot 5 */
    uint16_t  boardPile;       /* +0x1B0: the pile id of the boards (0 = none); slot 14 and slot 13 */
    uint16_t  stonePile;       /* +0x1B2: the pile id of the stone (0 = none) */
    uint16_t  goldPile;        /* +0x1B4: the pile id of the gold bars (0 = none) */
    uint16_t  word1B6;         /* +0x1B6: read by the stream constructor; zeroed by the default constructor */
    /* claimMode: set to 1 by slot 9 after the claim group (ClaimSectorFor7, ClaimSectorFor32, ClaimSectorByFlag9, ClaimSectorByFlagA) ran,
       cleared by the release group; UpdateSectorsOf claims when it is set, and CEcoSectorManager counts the claim in flagClaimCount. */
    uint8_t   claimMode;         /* +0x1B8 */
    uint8_t   diggerClaim;     /* +0x1B9 (guess): the site's claim on its sector for the diggers (ClaimSectorByFlag9 adds maxDiggers to the sector's word +0x18); read by the stream constructor */
    uint8_t   builderClaim;    /* +0x1BA (guess): the site's claim on its sector for the builders (ClaimSectorByFlagA adds maxBuilders); read by the stream constructor */
    uint8_t   boardClaim;      /* +0x1BB: the claim of the boards (ClaimSectorFor7 sets it and the sector's byte +0x1C); read by the stream constructor */
    uint8_t   stoneClaim;      /* +0x1BC: the claim of the stone (ClaimSectorFor32 sets it and the sector's byte +0x1D); read by the stream constructor */
    uint8_t   flag1BD;         /* +0x1BD: read by the stream constructor */
    int32_t   nextItem;        /* +0x1C0 (guess): the number of the next item: 1 after the default constructor; AddWork gives an item at 200 * nextItem and then increments it */
    float     amount1C4;       /* +0x1C4: the float read as a text token by the stream constructor (atof); 0 after the default one */

    static void SetCellKindAndTile(int32_t x, int32_t y, int32_t kind); /* 0x401C90 */
    static int32_t CanPlaceAt(int32_t x, int32_t y);                    /* 0x402970; name is a guess */
};

static_assert(offsetof(CBuildingSiteRole, field17C) == 0x17C, "field17C");
static_assert(offsetof(CBuildingSiteRole, gridSlot) == 0x180, "gridSlot");
static_assert(offsetof(CBuildingSiteRole, maxDiggers) == 0x184, "maxDiggers");
static_assert(offsetof(CBuildingSiteRole, cellsToLevel) == 0x188, "cellsToLevel");
static_assert(offsetof(CBuildingSiteRole, tableEntry) == 0x178, "tableEntry");
static_assert(offsetof(CBuildingSiteRole, siteMode) == 0x18C, "siteMode");
static_assert(offsetof(CBuildingSiteRole, diggersOnSite) == 0x18D, "diggersOnSite");
static_assert(offsetof(CBuildingSiteRole, byte18E) == 0x18E, "byte18E");
static_assert(offsetof(CBuildingSiteRole, byte18F) == 0x18F, "byte18F");
static_assert(offsetof(CBuildingSiteRole, maxBuilders) == 0x190, "maxBuilders");
static_assert(offsetof(CBuildingSiteRole, buildersOnSite) == 0x191, "buildersOnSite");
static_assert(offsetof(CBuildingSiteRole, offsetIndex) == 0x192, "offsetIndex");
static_assert(offsetof(CBuildingSiteRole, boardsNeeded) == 0x193, "boardsNeeded");
static_assert(offsetof(CBuildingSiteRole, boardsDelivered) == 0x194, "boardsDelivered");
static_assert(offsetof(CBuildingSiteRole, stoneNeeded) == 0x195, "stoneNeeded");
static_assert(offsetof(CBuildingSiteRole, stonesDelivered) == 0x196, "stonesDelivered");
static_assert(offsetof(CBuildingSiteRole, goldNeeded) == 0x197, "goldNeeded");
static_assert(offsetof(CBuildingSiteRole, goldDelivered) == 0x198, "goldDelivered");
static_assert(offsetof(CBuildingSiteRole, workDone) == 0x19C, "workDone");
static_assert(offsetof(CBuildingSiteRole, workTotal) == 0x1A0, "workTotal");
static_assert(offsetof(CBuildingSiteRole, drawStep) == 0x1A4, "drawStep");
static_assert(offsetof(CBuildingSiteRole, settlerFrameCount) == 0x1A8, "settlerFrameCount");
static_assert(offsetof(CBuildingSiteRole, drawProgress) == 0x1AC, "drawProgress");
static_assert(offsetof(CBuildingSiteRole, boardPile) == 0x1B0, "boardPile");
static_assert(offsetof(CBuildingSiteRole, stonePile) == 0x1B2, "stonePile");
static_assert(offsetof(CBuildingSiteRole, goldPile) == 0x1B4, "goldPile");
static_assert(offsetof(CBuildingSiteRole, word1B6) == 0x1B6, "word1B6");
static_assert(offsetof(CBuildingSiteRole, claimMode) == 0x1B8, "claimMode");
static_assert(offsetof(CBuildingSiteRole, flag1BD) == 0x1BD, "flag1BD");
static_assert(offsetof(CBuildingSiteRole, nextItem) == 0x1C0, "nextItem");
static_assert(offsetof(CBuildingSiteRole, amount1C4) == 0x1C4, "amount1C4");

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
game::roles::buildings::CBuildingSiteRole *CC_THISCALL S4R_CBuildingSiteRole_Construct(game::roles::buildings::CBuildingSiteRole *self);
game::roles::buildings::CBuildingSiteRole *CC_THISCALL S4R_CBuildingSiteRole_ConstructFromStream(game::roles::buildings::CBuildingSiteRole *self, void *stream);
void CC_THISCALL S4R_CBuildingSiteRole_Destruct(game::roles::buildings::CBuildingSiteRole *self);
game::roles::buildings::CBuildingSiteRole *CC_THISCALL S4R_CBuildingSiteRole_ScalarDeleting(game::roles::buildings::CBuildingSiteRole *self, unsigned flags);
int CC_THISCALL S4R_CBuildingSiteRole_TypeId(game::roles::buildings::CBuildingSiteRole *self);
uint8_t CC_THISCALL S4R_CBuildingSiteRole_ReturnTrue(game::roles::buildings::CBuildingSiteRole *self);
void CC_THISCALL S4R_CBuildingSiteRole_StepAndDraw(game::roles::buildings::CBuildingSiteRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record); /* 0x42B2F0 */
void CC_THISCALL S4R_CBuildingSiteRole_Slot6(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj); /* 0x42B170 */
void CC_THISCALL S4R_CBuildingSiteRole_SendDeliveries(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj); /* 0x42C8F0 */
void CC_THISCALL S4R_CBuildingSiteRole_PostEventToPiles(game::roles::buildings::CBuildingSiteRole *self, void *event); /* 0x42CA20 (ret 4) */
void CC_THISCALL S4R_CBuildingSiteRole_Slot8(game::roles::buildings::CBuildingSiteRole *self); /* 0x42C3F0 */
uint8_t CC_THISCALL S4R_CBuildingSiteRole_CrushBuilding(game::roles::buildings::CBuildingSiteRole *self); /* 0x42C560 (ret 0) */
void CC_THISCALL S4R_CBuildingSiteRole_Slot22(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj, uint8_t flag); /* 0x42D4F0 (ret 8) */
void CC_THISCALL S4R_CBuildingSiteRole_Slot9(game::roles::buildings::CBuildingSiteRole *self); /* 0x42C6D0 */
void CC_THISCALL S4R_CBuildingSiteRole_SetFrameTable(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj); /* 0x42B0F0 */
void CC_THISCALL S4R_CBuildingSiteRole_Init(game::roles::buildings::CBuildingSiteRole *self, int unused);
void CC_THISCALL S4R_CBuildingSiteRole_NoOpSlot23(game::roles::buildings::CBuildingSiteRole *self, int a, int b);
int CC_THISCALL S4R_CBuildingSiteRole_ReturnZero(game::roles::buildings::CBuildingSiteRole *self);
void CC_THISCALL S4R_CBuildingSiteRole_NoOpSlot17(game::roles::buildings::CBuildingSiteRole *self, int unused);
uint8_t CC_THISCALL S4R_CBuildingSiteRole_ReturnTrueSlot19(game::roles::buildings::CBuildingSiteRole *self, int a, int b);
uint16_t CC_THISCALL S4R_CBuildingSiteRole_PileIdOf(game::roles::buildings::CBuildingSiteRole *self, int kind);
int CC_THISCALL S4R_CBuildingSiteRole_Stock(game::roles::buildings::CBuildingSiteRole *self, int kind);
void CC_THISCALL S4R_CBuildingSiteRole_SetSiteSlotAndSize(game::roles::buildings::CBuildingSiteRole *self, int slot, int size);
void CC_THISCALL S4R_CBuildingSiteRole_DecrementCountersOf(game::roles::buildings::CBuildingSiteRole *self, uint32_t id);
void CC_THISCALL S4R_CBuildingSiteRole_ReleaseSectorIfIdle(game::roles::buildings::CBuildingSiteRole *self, uint32_t sectorId); /* 0x42CDA0 */
void CC_THISCALL S4R_CBuildingSiteRole_ReleaseFlaggedSector(game::roles::buildings::CBuildingSiteRole *self, uint32_t sectorId); /* 0x42CDE0 */
void CC_THISCALL S4R_CBuildingSiteRole_ReleaseSectorByFlag9(game::roles::buildings::CBuildingSiteRole *self, uint32_t sectorId); /* 0x42CEA0 */
void CC_THISCALL S4R_CBuildingSiteRole_ReleaseSectorByFlagC(game::roles::buildings::CBuildingSiteRole *self, uint32_t sectorId); /* 0x42CE10 */
void CC_THISCALL S4R_CBuildingSiteRole_ReleaseOwnerCellSectors(game::roles::buildings::CBuildingSiteRole *self, const void *record); /* 0x42C9E0 (ret 4; record unused) */
void CC_THISCALL S4R_CBuildingSiteRole_CheckDeactivateUrgentBuilder(game::roles::buildings::CBuildingSiteRole *self, int32_t n); /* 0x42CE40 (ret 4) */
uint32_t CC_THISCALL S4R_CBuildingSiteRole_OwnerCellRecordWord(game::roles::buildings::CBuildingSiteRole *self); /* 0x42AC60 */
void CC_THISCALL S4R_CBuildingSiteRole_Slot3(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj); /* 0x42B3C0 (ret 4) */
void CC_THISCALL S4R_CBuildingSiteRole_Dump(game::roles::buildings::CBuildingSiteRole *self, io::stream::TextWriter *stream); /* 0x42ACB0 (ret 4) */
void CC_THISCALL S4R_CBuildingSiteRole_ClearFootprintWords(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj); /* 0x42BC70 (ret 4) */
void CC_THISCALL S4R_CBuildingSiteRole_AssignDiggerToSite(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj); /* 0x42BD90 (ret 4) */
void CC_THISCALL S4R_CBuildingSiteRole_AssignBuilderToSite(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj); /* 0x42BE60 (ret 4) */
void CC_THISCALL S4R_CBuildingSiteRole_UpdateSectorsOf(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj); /* 0x42BFD0 (ret 4) */
void CC_THISCALL S4R_CBuildingSiteRole_MarkBuildingReady(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj); /* 0x42C200 (ret 4) */
void CC_THISCALL S4R_CBuildingSiteRole_ClearGridSlot(game::roles::buildings::CBuildingSiteRole *self, int32_t player); /* 0x42CA90 (ret 4) */
void CC_THISCALL S4R_CBuildingSiteRole_ClaimSectorFor7(game::roles::buildings::CBuildingSiteRole *self, int32_t sectorId); /* 0x42CAE0 (ret 4) */
void CC_THISCALL S4R_CBuildingSiteRole_ClaimSectorFor32(game::roles::buildings::CBuildingSiteRole *self, int32_t sectorId); /* 0x42CBA0 (ret 4) */
void CC_THISCALL S4R_CBuildingSiteRole_ClaimSectorByFlagA(game::roles::buildings::CBuildingSiteRole *self, int32_t sectorId); /* 0x42CC60 (ret 4) */
void CC_THISCALL S4R_CBuildingSiteRole_ClaimSectorByFlag9(game::roles::buildings::CBuildingSiteRole *self, int32_t sectorId); /* 0x42CCF0 (ret 4) */
uint8_t CC_THISCALL S4R_CBuildingSiteRole_NextOffset(game::roles::buildings::CBuildingSiteRole *self, int *xy); /* 0x42BF30 (ret 4) */
uint32_t CC_THISCALL S4R_CBuildingSiteRole_AnyPileHasAvailable(game::roles::buildings::CBuildingSiteRole *self); /* 0x42C740 (ret 0) */
void CC_THISCALL S4R_CBuildingSiteRole_AddWork(game::roles::buildings::CBuildingSiteRole *self, int32_t amount); /* 0x42BB50, ret 4 */
void CC_THISCALL S4R_CBuildingSiteRole_PlaceCellsAndPiles(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj); /* 0x42CEE0 (ret 4) */
int32_t CC_THISCALL S4R_CBuildingSiteRole_ProgressPercent(game::roles::buildings::CBuildingSiteRole *self); /* 0x42D460 (ret 0) */

CC_CDECL void S4R_CBuildingSiteRole_SetCellKindAndTile(int32_t x, int32_t y, int32_t kind); /* 0x401C90 */
CC_CDECL int32_t S4R_CBuildingSiteRole_CanPlaceAt(int32_t x, int32_t y);                    /* 0x402970 */

#endif
