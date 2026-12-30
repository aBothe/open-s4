/* game/roles/buildings/CTradingBuildingRole.hpp - the trading building's role (RTTI CTradingBuildingRole, vtable 0x5C639C),
   derived from IBuildingRole (game/roles/IBuildingRole.hpp). The object is built by the original code; its size is not
   confirmed (the fields used by the original reach +0x2B0).
   Rebuilt here: slot 0 (type id), slot 2 (scalar deleting destructor), slot 5, slot 7 (footprint), slot 8, slot 10, slot 11,
   slot 13, slot 14, slot 17, slot 19 (SetTarget), slot 23, slot 28 (kind).
   Also rebuilt: the dump (slot 1, 0x43BB40).
   Also rebuilt: slot 22 (0x43D800; its EH frame is not reproduced).
   Also rebuilt: the two list notifications called by the net command dispatch (0x43D500 and 0x441750, not virtual).
   Also rebuilt (not virtual): the entry sweeps 0x43EE50 and 0x43F000, the probe 0x43F190, the icon links 0x43CD30 and the
   table1D6 clear 0x442190, the ship target clear 0x43FBB0, the cart route 0x440DF0 and the donkey target clear 0x4405A0.
   Also rebuilt (not virtual): the target word 0x43CD10, the kind shortfall 0x43C510, the building sweep 0x43ED70, the link clear
   0x441960 and the destructor body 0x43B3F0 (ReleaseOwnedBlocks; its EH frame is not reproduced).
   Also rebuilt (not virtual): the secondaryTargetId setter 0x4419E0 (SetWord17EIfZero), the shortfall update 0x441EA0 (UpdateShortfallForIndex)
   and the donkey cell test 0x440140 (CellHoldsDonkey).
   Also rebuilt (not virtual): the dispatch test 0x43EA00 (IsDispatchDue), the counter sum 0x43E230 (SumCountersForIndex), the owner's
   action choice 0x441690 (ChooseOwnerAction) and the trade amount sum 0x441430 (SumTradeAmounts).
   Still original: the shared slots of the interface, and the callees of these functions that are not rebuilt.

   Fields after the interface's 0x178 bytes (only the ones used by the rebuilt slots are named):
     +0x178 footprint: the record of the footprint table (0x68CFB0, 0x350-byte records) chosen by slot 7
     +0x17C primaryTargetId: the event data word of slot 23 (compared with the event's data0; cleared when it matches)
     +0x180 table180, +0x1AB table1AB, +0x201 table201, +0x22C table22C: 43 bytes each, one per index 0..42 (slot 17 counts
            table180 and table201 down; the offsets are the ones the original's slot 6 and slot 17 use)
     +0x1D6 table1D6: 43 signed bytes, read by 0x4421B0 (the masked bit test of the index)
     +0x257 run257: nine bytes, meaning not known
     +0x264 pileIds: the ids of the trade piles, from pileIds to pileEnd
     +0x268 pileEnd: the end of the trade pile ids
     +0x2AC list2AC: the block that slot 7 passes to 0x4B16F0 and slot 11 to 0x4B1720 (its dword +4 gets the owner player) */
#ifndef S4R_CTRADINGBUILDINGROLE_HPP
#define S4R_CTRADINGBUILDINGROLE_HPP

#include "game/info/CPortInfo.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "msvc6.h"
#include "game/roles/IBuildingRole.hpp"
#include "game/buildings/BuildingFootprint.hpp"

/* CTradingBuildingRole.cpp */

namespace io::stream { class TextReader; }

namespace game {
namespace simulation {
class CBuilding;
class CPile;
class ObjectBase;
}
namespace tasks {
class CEntityEvent;
}
namespace info {
class CInfoExchange;
}
}

namespace game {
namespace roles {
namespace buildings {

class CTradingBuildingRole final : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CTradingBuildingRole() {}
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { Slot3(building); }
    void BeginRole(game::simulation::ObjectBase *object) override { Slot6(reinterpret_cast<game::simulation::CBuilding *>(object)); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { Slot7(reinterpret_cast<game::simulation::CBuilding *>(object)); }
    void VirtualSlot8() override { Slot8(); }
    uint8_t VirtualSlot10() override { return ReturnTrueSlot10() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return Slot11() ? 1 : 0; }
    void VirtualSlot12() override { Slot12(); }
    uint32_t VirtualSlot13(int32_t value) override { return static_cast<uint32_t>(ReturnZeroSlot13(static_cast<int>(value))); }
    uint32_t VirtualSlot14(int32_t value) override { return Slot14(static_cast<int>(value)); }
    uint32_t VirtualSlot17(uint32_t value) override { return static_cast<uint32_t>(Slot17(static_cast<int>(value))); }
    uint8_t VirtualSlot19(game::simulation::ObjectBase *object, uint32_t id) override { SetTarget(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<uint16_t>(id)); return 0; }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { Slot22(object, static_cast<uint8_t>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { Slot23(object, event); return 0; }
    int32_t RoleKind() override { return static_cast<int32_t>(KindSlot28()); }

    static uint32_t &StatKind() { return GAME_VAR(uint32_t, (reinterpret_cast<uintptr_t>(&::game::info::CPortInfo::Instance()) + 0x4u)); } /* +4 of the block at 0x794660: the event kind (5) */
    static uint8_t &StatTypeLow() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CPortInfo::Instance()) + 0x8u)); } /* +8: the type byte */
    static uint8_t &StatRace() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CPortInfo::Instance()) + 0x9u)); } /* +9: the race */
    static uint8_t &StatByteA() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CPortInfo::Instance()) + 0xAu)); } /* +0xA: the hasTarget value (guess) */
    static uint8_t &StatByteB() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CPortInfo::Instance()) + 0xBu)); } /* +0xB: set to 1 */
    static uint8_t &StatWorking() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CPortInfo::Instance()) + 0xCu)); } /* +0xC: the object's working flag */
    static uint8_t &StatByteD() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CPortInfo::Instance()) + 0xDu)); } /* +0xD: cleared */
    static uint8_t &StatCount0() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CPortInfo::Instance()) + 0xFu)); } /* +0xF: BuildingTableValue(player, type, 0) */
    static uint8_t &StatCount1() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CPortInfo::Instance()) + 0x10u)); } /* +0x10: BuildingTableValue(player, type, 1) */
    static uint8_t &StatFootprint() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CPortInfo::Instance()) + 0x11u)); } /* +0x11: the footprint byte 0x1DE, or 0 */
    static uint32_t &IconLinkX() { static uint32_t value{}; return value; } /* 0x72C3B0 */ /* the x of the icon line drawn by DrawIconLinkTo (guess) */
    static int32_t &IconLinkY() { static int32_t value{}; return value; }   /* 0x72C3B4 */ /* the y of the icon line drawn by DrawIconLinkTo (guess) */
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::tradingBuildingRole; } /* the role's type id (slot 0) */
    /* one 12-byte entry of the list at +0x2A0 (the dump prints the two dwords and the bool) */
    struct Entry2A0 {
        int32_t id;        /* +0x00 */
        int32_t kind;        /* +0x04 */
        uint8_t flag8;         /* +0x08 */
        uint8_t pad9[3];
    };

    /* 0x43B240 (thiscall, no arguments; ret 0; returns this): the constructor. The base constructor (0x428D10), the vptr 0x5C639C, the
       pile-id vector and the entry vector emptied (their allocator bytes at +0x260 and +0x29C stored as 0: the original stores an
       uninitialised stack byte, MSVC6's empty allocator), the words at +0x17C and +0x17E, the fields +0x270 to +0x298 zeroed, the trader
       (12 bytes, 0x4B1340; null when the allocation gives null) at +0x2AC and +0x2B0 = 0. The only unwind action is the trader's block
       (the operator delete 0x5AFEF6 when its construction throws); the vectors hold nothing to free. */
    explicit CTradingBuildingRole(Created created);

    /* 0x43B4A0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream runs
       first, then the two vectors are made empty, the vptr 0x5C639C is set and the international trader is allocated. A version of 0
       throws the entity-version error. Version 1 reads the word +0x17C up to the entries; 2 adds secondaryTargetId, 3 table201 and table22C,
       4 the int +0x2B0. A version above 4 is not refused: only the parts of 2 and later are read. */
    CTradingBuildingRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x43B3D0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. The body 0x43B3F0
       (ReleaseOwnedBlocks) runs first; with flag 1 the block is freed (0x5AFEF6, cdecl). Returns this. */
    IBuildingRole *ScalarDeleting(unsigned flags);

    /* 0x43B3B0 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x6293E4) */
    int TypeId() override;

    /* 0x43CA70 (thiscall, two arguments: the building, the out block; ret 8): virtual slot 5. RunBaseStep (the role's slot 4) on
       the building, StoreBuildingImage with the building's type as the job, StoreBaseImages with its owner player, then for each
       trade pile of pileIds whose object is a pile (kind 0x10) with byte +0x49 = 1, CPile::WriteImageRecord runs on the out block
       (16 bytes further each time, from out + 0x218). */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;

    /* 0x43C0B0 (thiscall, one argument: the building; ret 4): virtual slot 7. Chooses the footprint record of the building's race
       and type (848 * (83 * race + type) + 0x68CFB0), then 0x4B16F0 runs on list2AC with the building when list2AC is not null */
    void Slot7(game::simulation::CBuilding *building);

    /* 0x43C100 (thiscall, no arguments; ret 0): virtual slot 8. Runs the base slot 8 (0x4295A0), then, unless the owner's flag
       0x1000 is set, 0x43EE50 and 0x43F000 run on the role; then the owner's cell cleanup (CleanUpOwnerNeed). */
    void Slot8();

    /* 0x4415A0 (thiscall, no arguments; ret 0): virtual slot 11, returns true. Runs 0x441D30, 0x43EE50, 0x43F000, 0x43F190 on the
       role; when list2AC is not null, 0x4B1720 runs with the owner (or null); then 0x441960; then the owner's cell cleanup. */
    bool Slot11();

    /* 0x43C2B0 (thiscall, one argument: the key; ret 4): virtual slot 14. A key outside 0..42 gives 0. Otherwise the owner's player
       gives a dword of 0x7D19B4; CellRecordMap::Find(key, dword) is the value of the trade piles. For each trade pile (footprint
       tradePileCount of them) whose object is a pile (kind 0x10), its virtual slot 15 must equal the value and the role's Counter
       must be nonzero: the pile id is returned. Else 0. */
    uint32_t Slot14(int key);

    /* 0x4421B0 (thiscall, two arguments: the index and the mask; ret 8; not virtual): 1 when table1D6[index] (signed byte) and the mask
       have a common bit, else 0. The listing's neg, sbb, neg gives the 0/1 result. */
    int32_t TestTable1D6(int32_t index, int32_t mask);

    /* 0x43D720 (thiscall, two stack arguments: the info record and the flag; ret 8; void; the sub-object forward 0x426930 reaches it):
       the record gets 0x0E as its kind dword (+4), the 43 bytes from +8 are table1AB[i] where TestTable1D6(i, 2) holds (else 0). The event
       is 0x25E when the flag is nonzero, else 0x25F, with the record as its lParam. (CTradingBuildingRole_SendSideBarInfo.cpp) */
    void SendSideBarInfo(game::info::CInfoExchange *info, uint8_t flag);

    /* 0x43D5E0 (thiscall, two stack arguments: the info record and the flag; ret 8; void): the record gets 0x0D as its kind dword (+4);
       the owner (the object of ownerId) must be a building and list2AC must be set; the record's bytes +8, +0xC and +0x10 are cleared, then
       +8+i (i = 1..the player count) get 4B16B0 (the owner's player, i), and +0x11+i (i = 0..42) get 4B17C0 (the owner's player, the owner, i);
       the event 0x25E (flag nonzero) or 0x25F, with the record as its lParam, is sent when the event engine exists (CTradingBuildingRole_FillSideBarRecord0D.cpp). */
    void FillSideBarRecord0D(game::info::CInfoExchange *info, uint8_t flag);

    /* 0x442190 (thiscall, two arguments: the index and the mask; ret 8; not virtual): table1D6[index] loses the bits of the mask
       (the low byte of the mask). eax is the index at the ret, so it is returned. The name is a guess. */
    int32_t ClearTable1D6Bits(int32_t index, int32_t mask);

    /* 0x442160 (thiscall, two arguments: the index and the mask; ret 8; not virtual): table1D6[index] gets the bits of the mask (its
       low byte) when the index is 0..0x2B (0x2B is one past the table, as the original). eax is the index at the ret, so it is
       returned. */
    int32_t SetTable1D6Bits(int32_t index, int32_t mask);

    /* 0x4413A0 (thiscall, one argument: the index; ret 4; not virtual): the number of trade piles whose role has State 1 or 3 and
       whose virtual slot 15 value is the index. The name is a guess. */
    int32_t CountBusyPilesForIndex(int32_t index);

    /* 0x43DA60 (thiscall, two arguments: the building (never read), the index; ret 8; not virtual; answers al). The amount
       table180[index] still has to be covered (less SumCountersForIndex and CountPilesForIndex, flag 0) is given first to the piles
       of State 2 with the index, then added to the piles of State 1 or 3 with room, then to the idle piles of the sector. The name
       is a guess. */
    bool AssignPilesForTable180(game::simulation::CBuilding *building, int32_t index);

    /* 0x43C440 (thiscall, one argument: the index; ret 4): virtual slot 17. When 0x4421B0 with mask 2 holds and table180[index]
       is positive and not 100, it is counted down; when 0x4421B0 with mask 8 holds, table201[index] is counted down. Returns the
       result of the second test (0 or 1). */
    int Slot17(int index);

    /* 0x43C610 (thiscall, two arguments, the first unused; ret 8): virtual slot 19. Sets the target id (+0x08) to the second
       argument and byte +0x1D to 1. */
    void SetTarget(int unused, uint16_t target);

    /* 0x43B3C0 (thiscall, no arguments; ret 0): virtual slot 10, returns true */
    bool ReturnTrueSlot10();

    /* 0x43B390 (thiscall, one argument; ret 4): virtual slot 13, returns 0 */
    int ReturnZeroSlot13(int unused);

    /* 0x441E90 (thiscall, no arguments; ret 0; not virtual): the shortfall limit, 16 */
    int32_t ShortfallLimit();

    /* 0x4421D0 (stdcall, one argument; ret 4; static): the byte sign-extended, with its low two bits cleared */
    static int32_t ClearLowTwoBits(int8_t value);

    /* 0x441640 (thiscall, two arguments: the object, then the event; ret 8): virtual slot 23. When the event's number is 9 and its
       data0 equals primaryTargetId, primaryTargetId is cleared and 0x43EE50 and 0x441D30 run on the role. Then the object's logic update is
       registered with 0x0E (ObjectBase::RegisterForLogicUpdate). */
    void Slot23(game::simulation::ObjectBase *obj, game::tasks::CEntityEvent *ev);

    /* 0x43B3A0 (thiscall, no arguments; ret 0): virtual slot 28, the kind number of the trading building (0xD) */
    int KindSlot28();

    /* 0x43C180 (thiscall, no arguments; ret 0): virtual slot 12. When the owner has the Selected flag (0x200), the role sets its
       icon flag (+0x270) once and runs 0x43CD30 on the first call; otherwise, when the icon flag is set, the icon layer is
       switched off, the chains of the icon map are freed (all but the last node of each) and the flag is cleared. */
    void Slot12();

    /* 0x43C6F0 (thiscall, one argument: the building; ret 4): virtual slot 6 */
    void Slot6(game::simulation::CBuilding *building);

    /* 0x43C8C0 (thiscall, one argument: the building; ret 4): virtual slot 3 */
    void Slot3(game::simulation::CBuilding *building);

    /* 0x43D800 (thiscall, two arguments: the object and the flag, of which only the low byte counts; ret 8): virtual slot 22.
       Sets the struct at 0x794660 (cleared by 0x4A95A0 first) and the pairs at 0x794674 from the trade piles, then sends the
       event 0x25C (flag) or 0x25A. See the .cpp */
    void Slot22(game::simulation::ObjectBase *object, uint8_t flag);

    /* 0x43D500 (thiscall, one argument: the value; ret 4; not virtual). When list2AC is set and the owner (the object of ownerId) is a
       building, 0x4B1680 runs on list2AC with (the owner's player, the value). Else nothing runs. The list's meaning is not known. */
    void NotifyOwnerList(uint32_t value);

    /* 0x441750 (thiscall, two arguments: a, b; ret 8; not virtual). With list2AC set and a building owner: 0x4B1660 runs on list2AC with
       (the owner's player, a, b); when 0x4B16D0 (list2AC, the player) answers false, 0x441D30 runs on the role; then the owner gets
       RegisterForLogicUpdate(1). */
    void NotifyOwnerListPair(uint32_t a, uint32_t b);

    /* 0x441D30 (thiscall, no arguments; ret 0; not virtual): the trade piles' refresh, run by slot 11, slot 23 and
       NotifyOwnerListPair. Nothing runs while secondaryTargetId is zero. See the .cpp for the steps. The name is a guess. */
    void RefreshTradePiles();

    /* 0x43EE50 (thiscall, no arguments; ret 0; not virtual): sweep of the 12-byte entries at +0x2A0 by their kind (dword +4): kind 1
       (0x43EF70), kind 2 (0x43EF03) and kind 3 (0x43EEB6) act on the object of the entry's id; the entry is removed with
       KeyPairRemove (0x43D230) in the cases the original removes it. The name is a guess. See the .cpp for the steps. */
    void SweepEntriesA();

    /* 0x43F000 (thiscall, no arguments; ret 0; not virtual): the same sweep as SweepEntriesA for the other side of the entries (kind 1
       at 0x43F117, kind 2 at 0x43F0D6, kind 3 at 0x43F06E). The name is a guess. */
    void SweepEntriesB();
    /* removes the record i of the entries; used by the two sweeps for a ship that is gone */
    void DropEntry(uint32_t i);

    /* 0x43F190 (thiscall, no arguments; ret 0; not virtual): probes the object of primaryTargetId (its flags 0x3000000 block the branches),
       then the flags 0x27C, 0x294 and 0x288 of the role call one of the object routines (see the .cpp). The name is a guess. */
    void ProbeTradeTargets();

    /* 0x43CD30 (thiscall, no arguments; ret 0; not virtual): DrawIconLinkTo for primaryTargetId, then for secondaryTargetId, each only when the word is
       nonzero. Called by slot 3 and slot 12 (when the owner is selected) and by RefreshTradePiles. */
    void DrawIconLinks();

    /* 0x43FBB0 (thiscall, no arguments; ret 0; not virtual): the ship of shipTargetId (kind 2 or 4, else null) gets the value 1 at +0xB8
       (SetDwordB8) and the owner's id goes to it (0x468A90, then 0x4689F0), after KeyPairAdd(building role, shipTargetId, 1, byte +0xBD)
       for the building of the word that 0x43CD10 picks with that byte. Only when that building is of kind 8; then shipTargetId and hasShipTarget
       are cleared. The name is a guess. */
    void ClearShipTarget();

    /* 0x440DF0 (thiscall, no arguments; ret 0; not virtual): the cart of cartTargetId (kind 2 or 4, else null) and the building of primaryTargetId
       (kind 8, else null). FindPath (result of 0x58 bytes, flags 2) from the cart's position to the building's +0x4C point: when a path
       is found, KeyPairAdd(building role, cartTargetId, 3, the cart's byte +0x13D), SetPending138(1), ApplyObjectA and
       RegisterForLogicUpdate(1) run on the cart. Else, for each goods kind 0 to 0x2A with a count (CountGoods) and no KindShortfall (0x43C510) for
       the kind, the count goes to the pile manager around the building's point in chunks of up to eight (DepositNear) and is removed
       from the cart (RemoveGoods); then RefreshSectorLink runs on the cart. Both paths clear cartTargetId and hasCartTarget. The name is a
       guess. */
    void RouteCartGoods();

    /* 0x4405A0 (thiscall, no arguments; ret 0; not virtual): the object of donkeyTargetId (kind 1, else null) has its task at +0x64; the
       task gets SetPtrAt34 with the word 0x43CD10 picks with the task's byte +0x68, its +0x38 gets the owner's id (0x448EA0), then
       SetOwnerValue(1) and 0x448640 run on it. Then donkeyTargetId and hasDonkeyTarget are cleared. The name is a guess. */
    void ClearDonkeyTarget();

    /* 0x43F290 (thiscall, one argument: the kind; ret 4; returns eax; not virtual): the room for the kind at the target (the ship of
       shipTargetId with hasShipTarget: RoomForKey; else the donkey of donkeyTargetId with hasDonkeyTarget: KindFreeCapacity; else the cart of cartTargetId with
       hasCartTarget: CountRoomFor; else 0). Defined in CTradingBuildingRole_TargetCapacity.cpp. The name is a guess. */
    int32_t TargetRoomForKind(int32_t kind);
    /* 0x43F380 (thiscall, no arguments; ret 0; returns eax; not virtual): the free capacity of the same target (FreeSlotCapacity,
       EmptyRecordCapacity or EmptyGoodsCapacity; else 0). Defined in CTradingBuildingRole_TargetCapacity.cpp. The name is a guess. */
    int32_t TargetFreeCapacity();

    /* 0x43BB40 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. The base dump (IBuildingRole::Dump), then
       the fields in the order of the original's dump (see the .cpp): the word at +0x17C, the tables at +0x180, +0x1AB, +0x1D6,
       +0x201 and +0x22C (43 signed bytes each), the run at +0x257, the pile ids, the ints and bools up to +0x298, the 12-byte
       entries from +0x2A0 to +0x2A4, the word at +0x17E, the tables, the int at +0x2B0. */
    void Dump(io::stream::TextWriter &os) override;

    /* 0x43CD10 (thiscall, one argument: the flag, its low byte; ret 4; not virtual): secondaryTargetId when the flag is nonzero, else primaryTargetId. */
    uint16_t PickTargetWord(uint8_t flag);

    /* 0x43C510 (thiscall, one argument: the kind; ret 4; not virtual). The kind must be 0..0x2A, else 0. For each trade pile
       (pileIds, footprint tradePileCount of them) whose object is a pile (kind 0x10) and whose slot 15 value equals
       CellRecordMap::Find(kind, the owner player's dword), the sum takes 8 - Counter(), minus the pile's slot 10 value and minus its
       byte +0x47. Then 8 is added for each pile whose State is 0 or 5. The sum is returned. The name is a guess. */
    int32_t KindShortfall(int32_t kind);

    /* 0x43DF80 (thiscall, one argument: the index; ret 4; not virtual). The sum of the slot 10 values of the trade piles (pileIds,
       footprint tradePileCount of them) whose object is a pile (kind 0x10), whose slot 15 value passes TestTable1D6 (mask 8) and
       whose State is 3, and whose slot 15 value equals the index. 0 when the index is outside 0..0x2A. The name is a guess. Its
       near sibling SumCountersForIndex (0x43E230) takes Counter() and the state by the flag. The original reads a missing pile's
       role and vtable at address 0 (a fault), kept as it is. */
    int32_t SumAmountsForIndex(int32_t index);

    /* 0x43E030 (thiscall, one argument: the index; ret 4; not virtual): SumAmountsForIndex with the State 4 test in place of State 3. */
    int32_t SumAmountsForIndexState4(int32_t index);

    /* 0x441150 (thiscall, three stack arguments: the key, the count, the flag (a byte); ret 0xC; not virtual). Places up to count goods of
       the key on the trade piles and returns the count LEFT (see the .cpp). The name is a guess. */
    int32_t PlaceKeyOnPiles(int32_t key, int32_t count, uint32_t flag);

    /* 0x440F30 (thiscall, no arguments; ret 0; not virtual): the carrier of carrierId (kind 2 or 4) hands its goods to the trade piles or to
       the building's pile manager (see the .cpp). Run by RunFlagActions when carrierHandOverPending is set. The name is a guess. */
    void ServeCarrierGoods();

    /* 0x4417C0 (thiscall, one argument: the id; ret 4; not virtual): the donkey of the id becomes the donkey target (donkeyTargetId, hasDonkeyTarget)
       and its task gets the owner's id and the key pair (see the .cpp). The name is a guess. */
    void SetDonkeyTarget(uint32_t id);

    /* 0x43F440 (thiscall, no arguments; ret 0; not virtual; answers al): true when requestCount is positive. */
    bool HasShipAssigned();

    /* 0x43E710 (static, two arguments: the word and the index; ret 8; the ecx of the original is not read). The object of the word
       (object table 0x738A4C) is the target when it is of kind 8; its role gets KindShortfall (index). A word of 0 answers 0. A
       missing target or one that is not a building reads the role at address 0x58, a fault kept as in the original. The name is a
       guess. */
    static int32_t TargetKindShortfall(uint32_t word, int32_t index);

    /* 0x43ED70 (thiscall, one argument: the building; ret 4; not virtual). Runs only when the building's flags have 0x1000 and
       (the building's role hasTarget is nonzero or the building's type is 0x21). For each index 0..0x2A with table1D6[index] nonzero:
       0x43DA60 and 0x441F00 run on (building, index); when primaryTargetId is nonzero and 0x43DEE0 (index) or 0x43E160 (index, 0) is
       positive, the object of primaryTargetId (flag 0x1000 required) gets 0x43E750 (building, 0) unless 0x43E870 (building, 0) answers
       nonzero. Then 0x43E9C0 runs; when 0x43EA00 answers nonzero, 0x43ECF0 runs; then 0x43E370, 0x43ED30 and 0x43E3D0 run.
       The eax at the ret is the one left by 0x43E3D0, or the building's flags or role on the early exits; the callers pass it on.
       The name is a guess. */
    uint32_t SweepTargetsForBuilding(game::simulation::CBuilding *building);

    /* 0x441960 (thiscall, no arguments; ret 0; not virtual). When secondaryTargetId names an object of kind 8, its role gets 0x4419C0 with the
       owner's id (the owner must be of kind 8; a null owner reads address 0x08, as the original does). Then primaryTargetId is cleared. The
       eax at the ret is not reproduced: its only caller (slot 11) sets its own result. The name is a guess. */
    void ClearTargetLinks();

    /* 0x4419C0 (thiscall, one argument: the id; ret 4; not virtual). When secondaryTargetId equals the id, secondaryTargetId is cleared. The eax left at
       the ret (the old secondaryTargetId) is not reproduced: its only caller, ClearTargetLinks, does not read it. The name is a guess. */
    void ClearWord17EIfEquals(uint32_t id);

    /* 0x4419E0 (thiscall, one argument: the id; ret 4; not virtual). When secondaryTargetId is zero it takes the id (the low word). Then, when
       the owner (ownerId) is a building (kind 8) with the Selected flag (0x200), DrawIconLinks runs. The eax left at the ret is not
       reproduced (void): the callers do not read it. The name is a guess. */
    void SetWord17EIfZero(uint32_t id);

    /* 0x441EA0 (thiscall, one argument: the index; ret 4; not virtual; void). With s = SumAmountsForIndex(index) + the signed
       table22C[index]: when s is below 16 (0x441E90 gives 16), table201[index] becomes 16 - s, table1D6 gets the bit 8 at the index
       (0x442160), and table22C[index] grows by 16 - s. The name is a guess. */
    void UpdateShortfallForIndex(uint32_t index);

    /* 0x440140 (static; one stack argument: the building; ret 4; ecx unused; answers al; not virtual). True when the cell of the
       building's second point (+0x4C: x low word, y high word; the cell index is y * W + x, W at 0x6829A8, the cell words at 0x681E08)
       holds an object of kind 1 and type 0x3C. The eax of the listing is not used by its callers. The name is a guess. */
    static bool CellHoldsDonkey(game::simulation::CBuilding *building);

    /* 0x43E9C0 (thiscall, no arguments; ret 0; not virtual). ChooseOwnerAction (0x441690) picks the action: 1 runs 0x43F860,
       2 runs 0x440280, 3 runs 0x440C60, else nothing. The name is a guess. */
    void RunOwnerRoleAction();

    /* 0x43ECF0 (thiscall, no arguments; ret 0; not virtual). ChooseOwnerAction (0x441690) picks the action: 1 runs ClearShipTarget, 2 runs
       ClearDonkeyTarget, 3 runs RouteCartGoods, else nothing. The name is a guess. */
    void RunDispatchAction();

    /* 0x43ED30 (thiscall, no arguments; ret 0; not virtual). Byte +0x27D runs 0x43FC80 (raw), byte +0x289 runs 0x440620 (raw), byte
       +0x295 runs 0x440F30 (raw); each callee gets this in ecx. The name is a guess. */
    void RunFlagActions();

    /* 0x43FC80 (thiscall, no arguments; ret 0; not virtual): the ship of preferredShipId (kind 2 or 4): its counts are handed over and taken off,
       and the flags and the ship's target are cleared when nothing is left. Run by RunFlagActions when shipSweepPending is set. The name is a guess;
       see the .cpp. */
    void SweepShipTarget();

    /* 0x43F860 (thiscall, no arguments; ret 0; not virtual): choice 1 of RunOwnerRoleAction. Serves the trade piles to the ship of
       shipTargetId (kind 2 or 4) when hasShipTarget is set; the tables table1AB or table22C lose the amounts. The name is a guess; see the .cpp. */
    void ServeShipPiles();

    /* 0x440280 (thiscall, no arguments; ret 0; not virtual): choice 2 of RunOwnerRoleAction. The donkey of donkeyTargetId (its task) serves the
       trade piles when hasDonkeyTarget is set; the same shape as ServeShipPiles. The name is a guess; see the .cpp. */
    void ServeDonkeyPiles();

    /* 0x440C60 (thiscall, no arguments; ret 0; not virtual): choice 3 of RunOwnerRoleAction. The cart of cartTargetId (kind 2 or 4) serves the
       trade piles while hasCartTarget is set; hasCartTarget is cleared when the cart is not of those kinds. The name is a guess; see the .cpp. */
    void ServeCartPiles();

    /* 0x440620 (thiscall, no arguments; ret 0; not virtual): run by RunFlagActions when donkeySweepPending is set. The donkey of secondDonkeyTargetId (its task)
       hands its carried counts over and is woken, or the owner's targets are swept. The name is a guess; see the .cpp. */
    void SweepDonkeyTarget();

    /* 0x43E370 (thiscall, no arguments; ret 0; not virtual). When secondaryTargetId is nonzero, 0x4B17F0 (ownerId, secondaryTargetId) and 0x4B0F70
       (ownerId, secondaryTargetId), both stdcall, are run; RefreshTradePiles (0x441D30) runs when the second answers al 0 or the first
       answers bl 0. The name is a guess. */
    void RefreshIfUnmatched();

    /* 0x43E160 (thiscall, two arguments: the index, the flag (a byte); ret 8; not virtual). Returns the sum of the byte +0x47 of the
       trade piles whose State is 1 (flag 0) or 3 (flag nonzero) and whose slot 15 value is the index; 0 when the index is outside
       0..0x2A or both table180 and table201 are zero at it. The name is a guess. */
    int32_t CountPilesForIndex(int32_t index, uint8_t flag);

    /* 0x43E230 (thiscall, two arguments: the index, the flag (a byte); ret 8; not virtual). The sum of Counter() (0x41CB80) of the trade piles
       whose State is 1 (flag 0) or 3 (flag nonzero) and whose slot 15 value is the index; 0 when the index is outside 0..0x2A. Both callers
       (0x43DA60, AssignPilesForTable180, and 0x441F00) subtract the result. The name is a guess. */
    int32_t SumCountersForIndex(int32_t index, uint8_t flag);

    /* 0x441F00 (thiscall, two stack arguments: the building (never read by the original), the index; ret 8; answers al). The
       shortfall of the index (table201[index] less SumCountersForIndex and CountPilesForIndex, both with flag 1) is taken by the
       idle trade piles (State 0) whose cell's sector has a nonzero KindLink for the index: the pile's kind byte (+0x44) becomes the
       index, its State 3, its Counter grows by the room (8 - reservedRoomCount - slot 10 - Counter, at most the shortfall left), and it is
       registered for the logic update. True when a pile was taken. The name is a guess. */
    bool AssignIdlePilesForIndex(game::simulation::CBuilding *building, int32_t index);

    /* 0x43EA00 (thiscall, no arguments; ret 0; not virtual; answers al). True when the dispatch action may run (the only caller, the sweep
       0x43ED70, runs 0x43ECF0 on it): the carrier of the trade (the ship of shipTargetId, the donkey of donkeyTargetId or the cart of cartTargetId) is
       ready, or no trade pile is served. The name is a guess. See the .cpp for the steps. */
    bool IsDispatchDue();

    /* 0x441430 (thiscall, one argument: the flag, its low byte; ret 4; not virtual). The sum over the 43 indices of the table1AB value (flag 0)
       or 0x43DF80 (flag nonzero) when it is positive; with the object of primaryTargetId (kind 8) as a target, the index counts only when the target
       role's KindShortfall is nonzero and TestTable1D6 (mask 2, or 8 with the flag) holds, and then the table1AB value is added. The name is
       a guess. */
    int32_t SumTradeAmounts(uint8_t flag);

    /* 0x4414E0 (thiscall, one stack argument that the original never reads; ret 4; returns eax): the sum over the 43 indices of the
       signed byte table180[i] minus the signed byte table1AB[i]. The name is a guess (no caller was found). */
    int32_t SumTable180MinusTable1AB();

    /* 0x441690 (thiscall, no arguments; ret 0; not virtual). The owner's action: 0 when primaryTargetId and secondaryTargetId are both zero or the owner (ownerId)
       is not of kind 8; 3 when PendingOrCellIdFour (0x440B30) of the owner is nonzero; 2 when CellObjectIdOf (0x4401A0) is; else 1 when the
       object of primaryTargetId has the type 0x20, or the object of secondaryTargetId does (primaryTargetId first); else 0. The name is a guess. */
    uint32_t ChooseOwnerAction();

    /* 0x43E3D0 (thiscall, no arguments; ret 0; not virtual). Returns eax as the original leaves it: 0 when the owner (ownerId) is null,
       the owner's pointer when its kind is not 8, the owner's pointer with its low byte replaced by the footprint's pile count when
       that count is not positive, else the eax of the last pile's last call (0, the pile's slot 15 value, the role's State, or the
       pile's LogicUpdateSlot after RegisterForLogicUpdate). The piles' states are changed on the way. The name is a guess. */
    uint32_t UpdatePileStates();

    /* 0x43E870 (thiscall, two arguments: the building, the flag; ret 8; answers al; not virtual). The target is the object of primaryTargetId
       (flag 0) or secondaryTargetId (flag nonzero) when it is of kind 8. A target of type 0x20 with a building of type 0x20 answers
       KeyPairCount(1, flag) != 0; else, when one of the two types is 0x21, KeyPairCount(3, flag) or KeyPairCount(2, flag) answers
       nonzero. The name is a guess. */
    uint8_t HasTradeTarget(game::simulation::CBuilding *building, uint32_t flag);

    /* 0x43F450 (thiscall, three stack arguments: the building, the target, the flag; ret 0xC; answers al; not virtual). Assigns a
       ship to a trade for a building of type 0x20 (see the .cpp). The name is a guess. */
    uint8_t AssignShipToTrade(game::simulation::CBuilding *building, game::simulation::ObjectBase *target, uint32_t flag);

    /* 0x43FF90 (thiscall, three stack arguments: the building, the target, the flag; ret 0xC; answers al; not virtual). The donkey
       counterpart of AssignShipToTrade: a donkey (kind 1, found near the building's cell or by its cell object) gets the building
       and the target ids and the target's position, and the event 10 goes to it through its virtual slot 20. Returns 1 when the
       key-pair count (0x43D330, value 2, flag) is nonzero or the donkey is assigned; 0 when no object is found. */
    uint8_t AssignDonkeyToTrade(game::simulation::CBuilding *building, game::simulation::ObjectBase *target, uint32_t flag);

    /* 0x43E4E0 (thiscall, one stack argument: the target's id; ret 4; not virtual; no result). The carriers of the trade get the id:
       the 12-byte entries at +0x2A0 by their kind (dword +4): kind 1 (a ship of kind 2 or 4 with byte +0xBD zero and GetDwordB8 2)
       gets SetIdA8; kind 2 (a settler's donkey role with entries[1].byte08 zero and field40 2) gets SetPtrAt34; kind 3 (a cart of kind
       2 or 4 with GetPending138 2) gets SetObjectIdA, and a non-cart entry is removed from the key-pair list (KeyPairList_Remove, 3).
       Then shipTargetId (a ship) gets SetIdA8 when hasShipTarget is set; else cartTargetId (a cart) gets SetObjectIdA when hasCartTarget is set; else
       the donkey of donkeyTargetId gets SetPtrAt34 when hasDonkeyTarget is set. Null objects are passed on as the original does. */
    void NotifyCarriersOfTarget(uint32_t targetId);

    /* 0x43E750 (thiscall, two arguments: the building, the flag; ret 8; not virtual). Void: the original's al is not read by its
       callers (a failed path leaves a stack byte the callers never test). See the .cpp for the steps. The name is a guess. */
    void TryTradeTarget(game::simulation::CBuilding *building, uint32_t flag);

    /* 0x43B3F0 (thiscall, no arguments; ret 0; not virtual): the body of the destructor (the scalar deleting destructor runs it first).
       The destructor: when list2AC is set, CInternationalTrader::SetVtableOnly runs on it, it is freed (0x5AFEF6) and cleared;
       the entries at +0x2A0 and the pile ids at +0x264 are freed and their fields cleared, with the pad dwords at +0x26C and +0x2A8;
       the vptr becomes the base's 0x5C4244. The EH frame of the original is not reproduced: it keeps no local object, and the
       callees do not throw. The name is a guess. */
    ~CTradingBuildingRole() override;

    /* 0x43C490 (thiscall, one argument; ret 4; not virtual): the original is a bare `ret 4` (C2 04 00): nothing runs. Called by
       CTradePileRole::Slot3 with the slot 15 result. The class is taken from the code around it (0x43C4A0 is this class), not from a vtable. */
    void NoOpStub(uint32_t value);

    /* 0x43C3E0 (thiscall, three stack arguments: the pile's id, the index, a value that is not read; ret 0xC; not virtual). For an index
       other than 0: the pile (kind 0x10 object of the id, else null) gives its role's Counter (0x41CB80); when it is nonzero, table180[index]
       gets the low byte of the counter added and the counter is set to 0 (SetCounter). */
    void AddCounterToTable180(uint32_t pileId, uint32_t index, uint32_t unused);

    /* 0x43AFD0 (thiscall, three stack arguments: the pile's id, the index, a value that is not read; ret 0xC; not virtual). For an index
       other than 0: the owner (ownerId, kind 8, else null) gives its sector (0x4202D0); the sector object gets 0x49B010 (ownerId, id, index)
       and, when table180[index] is nonzero, 0x49ADA0 (ownerId, id, index). */
    void PileIndexStep(uint32_t pileId, uint32_t oldGood, uint32_t newGood);

    /* 0x43A8D0 (thiscall, three stack arguments: the pile, cellA, cellB; ret 0xC; not virtual). cellA and cellB index the sector objects
       (0x7798A4) directly. Does nothing when they are equal. Else the pile's slot 15 value and its role's state decide the calls on the
       two sectors (see the .cpp); then for each index 1..42 with table180[index] nonzero, 0x49B2D0 runs on sector A and 0x49B0D0 on sector B.
       The eax left by the original is not reproduced (void); CTradePileRole::Slot14 returns straight after it. */
    void MovePileCells(game::simulation::CPile *pile, uint32_t cellA, uint32_t cellB);

    /* 0x441AC0 (thiscall, one stack argument: the count, signed; ret 4; not virtual). For each pile id of pileIds (footprint tradePileCount of
       them) while the count is positive: a pile of kind 0x10 whose role has State 0 gets SetState(5) and the count goes down by 8. */
    void SetPileStatesFive(int32_t count);

    /* 0x441A20 (thiscall, three stack arguments: an argument that is not read, the index, the count; ret 0xC; not virtual). For each pile of
       pileIds: when its role's State is 3, the count is positive and the pile's slot 10 value is positive, the role gets SetState(4) and
       0x41CD50 (count, index, pile) on the role; the count goes down by the result. */
    void TakeFromPiles(uint32_t unused, int32_t index, int32_t count);

    /* 0x4418C0 (thiscall, one stack argument: the ship's id; ret 4; not virtual). shipTargetId gets the id and hasShipTarget is set. The ship is the object
       of the id when its kind is 2 or 4 (else null). When GetDwordB8 of the ship is zero: SetIdA8 (0x4688B0 of the ship), SetIdAC (the owner's
       id), SetDwordB8 (2), KeyPairAdd(this, the ship's id, 1, signedCountMode) and 0x468E50 (1, raw). The eax left by the original at its ret is not
       reproduced (void); its caller SweepShipTarget returns straight after the call. */
    void SetShipField278(uint32_t shipId);

    /* 0x43CC40 (thiscall, one stack argument: the new primaryTargetId; ret 4; not virtual). When primaryTargetId is nonzero, the object of it gets virtual
       slot 16 with the owner's id. If the owner's id equals the argument, primaryTargetId is cleared, SweepEntriesA runs and 0x43E4E0 runs with primaryTargetId re-read (normally 0). Else
       primaryTargetId takes the argument, 0x43E4E0 runs with it, the object of primaryTargetId gets virtual slot 29 with the owner's id, and when the owner
       is a building with flag 0x200 DrawIconLinks runs. */
    void SetWord17C(uint32_t value);

    /* 0x43D3A0 (thiscall, two stack arguments: the index, the delta (signed); ret 8; not virtual). Delta 0: table1D6 loses bit 2 (0x442190),
       table180[index] and table1AB[index] become 0, and 0x43CEE0 (index) runs unless the owner's flag 0x1000 is set. Delta 100: table1D6 gets
       bit 2 (0x442160) and both tables become 100. Delta above 0 and below 100: table1D6 gets bit 2, then table180 gets the delta when the sum
       is at most 100 (else both tables become 100), and table1AB gets the delta. Delta below 0: when table180 plus delta is negative, the same
       as delta 0 with the sum's clear; else table180 takes the sum, table1AB takes its delta, and 0x43CEE0 runs when the owner has no flag
       0x1000 and the new table1AB value is 0. */
    void AddToTable180(uint32_t index, int32_t delta);

    /* 0x43CEE0 (thiscall, one stack argument: the index; ret 4; not virtual). For each trade pile of the footprint (pileIds, up to the
       signed tradePileCount) whose role has a nonzero counter, the counter becomes 0 when table1AB[index] is 0. The original's eax at the
       ret (the footprint) is not reproduced: every caller ignores it. */
    void ClearPileCounters(int32_t index);

    /* 0x43F720 (one stack argument: the building; ret 4; ecx unused; static): true when the ship of the block of the building's point50
       has the type 3 (the block's head must be a ship of kind 2 or 4; a null head faults, as in the original). */
    static bool BlockShipInState3(game::simulation::CBuilding *building);

    /* 0x43F680 (thiscall, one stack argument: the building; ret 4; bool in al): true when preferredShipId or shipTargetId is nonzero; else false when
       the block has no entries; else the ship's type is 1, 2 or 3 (through 0x43F7A0). */
    bool BlockShipActive(game::simulation::CBuilding *building);

    /* 0x43F5E0 (thiscall, one stack argument: the building; ret 4; returns eax): the head id of the block when its ship is active (see
       BlockShipActive); else preferredShipId when nonzero, else shipTargetId. */
    uint32_t BlockShipId(game::simulation::CBuilding *building);

    /* 0x43D540 (thiscall, one stack argument: the index; ret 4; not virtual). v = table1D6[index] (signed) with its low two bits cleared
       (0x4421D0). table1D6 loses the bits of v (0x442190). When v >= 8, table1D6 becomes 0; otherwise mask 4 (v 0) or 8 (v nonzero) is ORed
       in (0x442160). Then, when the owner is a building (kind 8), 0x4B1750 runs with (owner's high nibble of +0x20, owner, index, the masked
       table1D6 value). Finally, when v is nonzero, 0x4420A0 (index, v) runs. */
    void RefreshTable1D6Entry(uint32_t index);

    /* 0x43F7A0 (one stack argument: the ship type; ret 4; ecx unused; static): al = 1 for the types 1, 2 and 3, else 0. */
    static uint8_t IsActiveShipType(uint32_t shipType);

    /* 0x4420A0 (thiscall, two arguments: the index and the kind; ret 8; not virtual). For each id of pileIds (the count is the footprint's
       tradePileCount, re-read at every step) whose object is a pile (kind 0x10, else null: the role read faults, as the original does):
       kind 8 with State 3 and slot 15 equal to the index runs ReleaseTaskLists on the pile, SetState(2), table22C[index] = 0,
       table201[index] = 0 and SetCounter(0). Kind 4 only reads the State. Returns the loop count (the eax at the ret: the count when it
       is positive, else 0). The name is a guess. */
    int32_t ApplyIndexKind(uint32_t index, uint32_t kind);

    /* 0x441BA0 (thiscall, one argument: the building, may be null; ret 4; returns the signed sum in eax). 0 for a null building or when
       list2AC is null. Else 0x4B0CB0 collects the slots of the building into a block; for each 8-byte entry (its first dword is not
       read), each id word of the BUILDING's role pileIds (the count comes from this footprint: the original mixes the two, kept)
       whose object is a pile (kind 0x10) with slot 15 equal to the entry's second dword adds its slot 10 value. The block is freed. */
    int32_t SumMatchedPileSlot10(game::simulation::ObjectBase *building);

    /* 0x43C370 (thiscall, no arguments; ret 0; returns eax): the id of the first trade pile whose role State is 0, else 0.
       The name is a guess. Defined in CTradingBuildingRole_PileScan.cpp. */
    uint32_t FirstPileIdWithoutState();

    /* 0x43E0E0 (thiscall, one argument: the pile kind; ret 4; returns eax): the sum of GetAmountByte over the trade piles whose
       GetPileKind is the argument; 0 without a loop when the argument is below 0 or 0x2B and up. The name is a guess. */
    uint32_t SumAmountOfPilesOfKind(int32_t pileKind);

    /* 0x43E2E0 (thiscall, one argument: the pile kind; ret 4; returns eax): as SumAmountOfPilesOfKind, but the sum is of the
       Counter of each matching pile's role (the same range check). The name is a guess. */
    uint32_t SumCounterOfPilesOfKind(int32_t pileKind);

    /* 0x441B30 (thiscall, no arguments; ret 0; returns eax): the sum of GetAmountByte over the trade piles whose role State is 3. */
    uint32_t SumAmountOfPilesInState3();

    /* 0x441510 (thiscall, no arguments; ret 0; returns eax): the id (the word at +8) of the first trade pile whose role State is 1 and
       whose GetAmountByte plus role Counter is not zero; else 0. The name is a guess. */
    uint32_t IdOfFirstPileWithStateOneAndStock();

    /* 0x43E930 (thiscall, one argument: an object; ret 4; returns al): true when the building of primaryTargetId is of kind 8 and the types
       (+0x0C) of the building and the object fit: both 0x20 and BlockShipActive, or 0x21 on either side and CellHoldsDonkey or
       HasPendingOrCellIdFour of the object. The name is a guess. Defined in CTradingBuildingRole_TradeChecks.cpp. */
    bool AcceptsTradeObject(game::simulation::ObjectBase *object);

    /* 0x43C4A0 (thiscall, two stack arguments: the pile id (dword), the kind byte; ret 8; eax is not zero-defined): for each pile id
       of the footprint's pile count that equals the id, the pile's pileKind becomes the byte and its role gets SetState(1). The loop
       leaves eax as the original does: the count when it ran, else the footprint pointer; the thunk returns that value. The name is a guess. */
    uint32_t SetPileKindAndStateById(uint32_t pileId, uint8_t pileKind);

    /* fields after the interface's 0x178 bytes; only those used by rebuilt code are named */
    game::buildings::BuildingFootprint *footprint; /* +0x178 */
    uint16_t  primaryTargetId;                             /* +0x17C */
    uint16_t  secondaryTargetId;                             /* +0x17E: zeroed by slot 6 */
    uint8_t   table180[0x2B];                      /* +0x180 */
    uint8_t   table1AB[0x2B];                      /* +0x1AB */
    int8_t    table1D6[0x2B];                      /* +0x1D6: signed, read by 0x4421B0 */
    uint8_t   table201[0x2B];                      /* +0x201 */
    uint8_t   table22C[0x2B];                      /* +0x22C */
    uint8_t   run257[9];                           /* +0x257: nine bytes, meaning not known */
    uint8_t   pileIdsAlloc;                        /* +0x260: the allocator byte of the pile id vector (util::SUShortVector) */
    uint8_t   pad261[0x264 - 0x261];
    uint16_t *pileIds; /* +0x264: the ids of the trade piles, from here to pileEnd */
    uint16_t *pileEnd; /* +0x268: the end of the trade pile ids */
    uint16_t *pileCapacity;    /* +0x26C: the end of the capacity of the pile id vector */
    uint8_t   iconLayerFlag;                       /* +0x270: set by slot 12 while the owner is selected, see Slot12 */
    uint8_t   pad271[0x274 - 0x271];
    int32_t   field274;        /* +0x274: printed by the dump as an int (meaning not known) */
    int32_t   shipTargetId;        /* +0x278: printed by the dump as an int */
    uint8_t   hasShipTarget;         /* +0x27C: printed by the dump as a bool */
    uint8_t   shipSweepPending;         /* +0x27D: printed by the dump as a bool */
    uint8_t   pad27E[0x280 - 0x27E];
    int32_t   preferredShipId;        /* +0x280: printed by the dump as an int */
    int32_t   donkeyTargetId;        /* +0x284: printed by the dump as an int */
    uint8_t   hasDonkeyTarget;         /* +0x288: printed by the dump as a bool */
    uint8_t   donkeySweepPending;         /* +0x289: printed by the dump as a bool */
    uint8_t   pad28A[0x28C - 0x28A];
    int32_t   secondDonkeyTargetId;        /* +0x28C: printed by the dump as an int */
    int32_t   cartTargetId;        /* +0x290: printed by the dump as an int */
    uint8_t   hasCartTarget;         /* +0x294: printed by the dump as a bool */
    uint8_t   carrierHandOverPending;         /* +0x295: printed by the dump as a bool */
    uint8_t   pad296[0x298 - 0x296];
    int32_t   carrierId;        /* +0x298: printed by the dump as an int */
    uint8_t   entriesAlloc;    /* +0x29C: the allocator byte of the entry vector */
    uint8_t   pad29D[0x2A0 - 0x29D];
    Entry2A0 *entries2A0;      /* +0x2A0: begin of the 12-byte entries, printed by the dump */
    Entry2A0 *entries2A4;      /* +0x2A4: end of the entries */
    Entry2A0 *entriesCapacity; /* +0x2A8: the end of the capacity of the entry vector */
    void     *list2AC; /* +0x2AC: passed to 0x4B16F0 by slot 7 and to 0x4B1720 by slot 11 */
    int32_t   requestCount;        /* +0x2B0: printed by the dump as an int; incremented where 0x468E50 runs with the flag, and positive gates 0x43F440 (the name is a guess) */

private:
    /* the tail of slots 8 and 11: the owner's cell (0x420290 of the owner, when it is a building), the word of the table at 0x681DFC,
       and the cleanup of ownerId in the sector of the record at 0x9040FC (0x49C8A0) */
    void CleanUpOwnerNeed();

    /* one of the two blocks of 0x43CD30, for the object id `word` (primaryTargetId or secondaryTargetId): the link lines of the owner and the object
       (0x4029C0 and 0x519F80), then the icon layer is switched on. */
    void DrawIconLinkTo(uint16_t word);
};

/* IBuildingRole has fields, so the class is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CTradingBuildingRole, footprint) == 0x178, "footprint");
static_assert(offsetof(CTradingBuildingRole, primaryTargetId) == 0x17C, "primaryTargetId");
static_assert(offsetof(CTradingBuildingRole, table180) == 0x180, "table180");
static_assert(offsetof(CTradingBuildingRole, table1AB) == 0x1AB, "table1AB");
static_assert(offsetof(CTradingBuildingRole, table1D6) == 0x1D6, "table1D6");
static_assert(offsetof(CTradingBuildingRole, table201) == 0x201, "table201");
static_assert(offsetof(CTradingBuildingRole, table22C) == 0x22C, "table22C");
static_assert(offsetof(CTradingBuildingRole, pileIdsAlloc) == 0x260, "pileIdsAlloc");
static_assert(offsetof(CTradingBuildingRole, pileIds) == 0x264, "pileIds");
static_assert(offsetof(CTradingBuildingRole, pileCapacity) == 0x26C, "pileCapacity");
static_assert(offsetof(CTradingBuildingRole, run257) == 0x257, "run257");
static_assert(offsetof(CTradingBuildingRole, entriesAlloc) == 0x29C, "entriesAlloc");
static_assert(offsetof(CTradingBuildingRole, entriesCapacity) == 0x2A8, "entriesCapacity");
static_assert(sizeof(CTradingBuildingRole) == 0x2B4, "the load factory allocates 0x2B4 bytes");
static_assert(offsetof(CTradingBuildingRole, pileEnd) == 0x268, "pileEnd");
static_assert(offsetof(CTradingBuildingRole, field274) == 0x274, "field274");
static_assert(offsetof(CTradingBuildingRole, shipTargetId) == 0x278, "shipTargetId");
static_assert(offsetof(CTradingBuildingRole, hasShipTarget) == 0x27C, "hasShipTarget");
static_assert(offsetof(CTradingBuildingRole, shipSweepPending) == 0x27D, "shipSweepPending");
static_assert(offsetof(CTradingBuildingRole, preferredShipId) == 0x280, "preferredShipId");
static_assert(offsetof(CTradingBuildingRole, donkeyTargetId) == 0x284, "donkeyTargetId");
static_assert(offsetof(CTradingBuildingRole, hasDonkeyTarget) == 0x288, "hasDonkeyTarget");
static_assert(offsetof(CTradingBuildingRole, donkeySweepPending) == 0x289, "donkeySweepPending");
static_assert(offsetof(CTradingBuildingRole, secondDonkeyTargetId) == 0x28C, "secondDonkeyTargetId");
static_assert(offsetof(CTradingBuildingRole, cartTargetId) == 0x290, "cartTargetId");
static_assert(offsetof(CTradingBuildingRole, hasCartTarget) == 0x294, "hasCartTarget");
static_assert(offsetof(CTradingBuildingRole, carrierHandOverPending) == 0x295, "carrierHandOverPending");
static_assert(offsetof(CTradingBuildingRole, carrierId) == 0x298, "carrierId");
static_assert(offsetof(CTradingBuildingRole, entries2A0) == 0x2A0, "entries2A0");
static_assert(offsetof(CTradingBuildingRole, entries2A4) == 0x2A4, "entries2A4");
static_assert(offsetof(CTradingBuildingRole, list2AC) == 0x2AC, "list2AC");
static_assert(offsetof(CTradingBuildingRole, requestCount) == 0x2B0, "requestCount");
static_assert(sizeof(CTradingBuildingRole::Entry2A0) == 0x0C, "Entry2A0 is 12 bytes");
#pragma clang diagnostic pop

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
game::roles::buildings::CTradingBuildingRole *CC_THISCALL S4R_CTradingBuildingRole_ConstructForLoad(game::roles::buildings::CTradingBuildingRole *self, io::stream::TextReader *stream); /* 0x43B4A0 (ret 4) */
game::roles::buildings::CTradingBuildingRole *CC_THISCALL S4R_CTradingBuildingRole_Construct(game::roles::buildings::CTradingBuildingRole *self); /* 0x43B240 (ret 0) */
uint32_t CC_THISCALL S4R_CTradingBuildingRole_FirstPileIdWithoutState(game::roles::buildings::CTradingBuildingRole *self); /* 0x43C370 (ret 0) */
uint32_t CC_THISCALL S4R_CTradingBuildingRole_SumAmountOfPilesOfKind(game::roles::buildings::CTradingBuildingRole *self, int32_t pileKind); /* 0x43E0E0 (ret 4) */
uint32_t CC_THISCALL S4R_CTradingBuildingRole_SumCounterOfPilesOfKind(game::roles::buildings::CTradingBuildingRole *self, int32_t pileKind); /* 0x43E2E0 (ret 4) */
uint32_t CC_THISCALL S4R_CTradingBuildingRole_SumAmountOfPilesInState3(game::roles::buildings::CTradingBuildingRole *self); /* 0x441B30 (ret 0) */
uint32_t CC_THISCALL S4R_CTradingBuildingRole_IdOfFirstPileWithStateOneAndStock(game::roles::buildings::CTradingBuildingRole *self); /* 0x441510 (ret 0) */
uint8_t CC_THISCALL S4R_CTradingBuildingRole_AcceptsTradeObject(game::roles::buildings::CTradingBuildingRole *self, game::simulation::ObjectBase *object); /* 0x43E930 (ret 4) */
uint32_t CC_THISCALL S4R_CTradingBuildingRole_SetPileKindAndStateById(game::roles::buildings::CTradingBuildingRole *self, uint32_t pileId, uint32_t pileKind); /* 0x43C4A0 (ret 8) */
game::roles::IBuildingRole *CC_THISCALL S4R_CTradingBuildingRole_ScalarDeleting(game::roles::buildings::CTradingBuildingRole *self, unsigned flags);
int CC_THISCALL S4R_CTradingBuildingRole_TypeId(game::roles::buildings::CTradingBuildingRole *self);
void CC_THISCALL S4R_CTradingBuildingRole_StepAndDraw(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record);
void CC_THISCALL S4R_CTradingBuildingRole_Slot7(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building);
void CC_THISCALL S4R_CTradingBuildingRole_Slot8(game::roles::buildings::CTradingBuildingRole *self);
uint8_t CC_THISCALL S4R_CTradingBuildingRole_Slot11(game::roles::buildings::CTradingBuildingRole *self);
uint32_t CC_THISCALL S4R_CTradingBuildingRole_Slot14(game::roles::buildings::CTradingBuildingRole *self, int key);
int CC_THISCALL S4R_CTradingBuildingRole_Slot17(game::roles::buildings::CTradingBuildingRole *self, int index);
int32_t CC_THISCALL S4R_CTradingBuildingRole_SetTable1D6Bits(game::roles::buildings::CTradingBuildingRole *self, int32_t index, int32_t mask); /* 0x442160 (ret 8) */
int32_t CC_THISCALL S4R_CTradingBuildingRole_CountBusyPilesForIndex(game::roles::buildings::CTradingBuildingRole *self, int32_t index); /* 0x4413A0 (ret 4) */
uint8_t CC_THISCALL S4R_CTradingBuildingRole_AssignPilesForTable180(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building, int32_t index); /* 0x43DA60 (ret 8) */
int32_t CC_THISCALL S4R_CTradingBuildingRole_TestTable1D6(game::roles::buildings::CTradingBuildingRole *self, int32_t index, int32_t mask); /* 0x4421B0 (ret 8) */
void CC_THISCALL S4R_CTradingBuildingRole_SetTarget(game::roles::buildings::CTradingBuildingRole *self, int unused, int target);
uint8_t CC_THISCALL S4R_CTradingBuildingRole_ReturnTrueSlot10(game::roles::buildings::CTradingBuildingRole *self);
int CC_THISCALL S4R_CTradingBuildingRole_ReturnZeroSlot13(game::roles::buildings::CTradingBuildingRole *self, int unused);
int32_t CC_THISCALL S4R_CTradingBuildingRole_ShortfallLimit(game::roles::buildings::CTradingBuildingRole *self); /* 0x441E90 (ret 0) */
int32_t CC_STDCALL S4R_CTradingBuildingRole_ClearLowTwoBits(int8_t value); /* 0x4421D0 (ret 4) */
void CC_THISCALL S4R_CTradingBuildingRole_Slot23(game::roles::buildings::CTradingBuildingRole *self, game::simulation::ObjectBase *obj, game::tasks::CEntityEvent *ev);
int CC_THISCALL S4R_CTradingBuildingRole_KindSlot28(game::roles::buildings::CTradingBuildingRole *self);
void CC_THISCALL S4R_CTradingBuildingRole_Slot12(game::roles::buildings::CTradingBuildingRole *self); /* 0x43C180 */
void CC_THISCALL S4R_CTradingBuildingRole_Slot6(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building); /* 0x43C6F0 */
void CC_THISCALL S4R_CTradingBuildingRole_Slot3(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building); /* 0x43C8C0 */
void CC_THISCALL S4R_CTradingBuildingRole_Dump(game::roles::buildings::CTradingBuildingRole *self, void *stream); /* 0x43BB40 */
void CC_THISCALL S4R_CTradingBuildingRole_Slot22(game::roles::buildings::CTradingBuildingRole *self, game::simulation::ObjectBase *object, int32_t flag); /* 0x43D800 */
void CC_THISCALL S4R_CTradingBuildingRole_NotifyOwnerList(game::roles::buildings::CTradingBuildingRole *self, uint32_t value); /* 0x43D500 (ret 4) */
void CC_THISCALL S4R_CTradingBuildingRole_NotifyOwnerListPair(game::roles::buildings::CTradingBuildingRole *self, uint32_t a, uint32_t b); /* 0x441750 (ret 8) */
void CC_THISCALL S4R_CTradingBuildingRole_RefreshTradePiles(game::roles::buildings::CTradingBuildingRole *self); /* 0x441D30 (ret 0) */
int32_t CC_THISCALL S4R_CTradingBuildingRole_ClearTable1D6Bits(game::roles::buildings::CTradingBuildingRole *self, int32_t index, int32_t mask); /* 0x442190 (ret 8) */
void CC_THISCALL S4R_CTradingBuildingRole_SweepEntriesA(game::roles::buildings::CTradingBuildingRole *self); /* 0x43EE50 (ret 0) */
void CC_THISCALL S4R_CTradingBuildingRole_SweepEntriesB(game::roles::buildings::CTradingBuildingRole *self); /* 0x43F000 (ret 0) */
void CC_THISCALL S4R_CTradingBuildingRole_ProbeTradeTargets(game::roles::buildings::CTradingBuildingRole *self); /* 0x43F190 (ret 0) */
void CC_THISCALL S4R_CTradingBuildingRole_DrawIconLinks(game::roles::buildings::CTradingBuildingRole *self); /* 0x43CD30 (ret 0) */
void CC_THISCALL S4R_CTradingBuildingRole_SetWord17C(game::roles::buildings::CTradingBuildingRole *self, uint32_t value); /* 0x43CC40 (ret 4) */
void CC_THISCALL S4R_CTradingBuildingRole_AddToTable180(game::roles::buildings::CTradingBuildingRole *self, uint32_t index, int32_t delta); /* 0x43D3A0 (ret 8) */
void CC_THISCALL S4R_CTradingBuildingRole_ClearPileCounters(game::roles::buildings::CTradingBuildingRole *self, int32_t index); /* 0x43CEE0 (ret 4) */
uint8_t CC_THISCALL S4R_CTradingBuildingRole_BlockShipInState3(void *unusedEcx, game::simulation::CBuilding *building); /* 0x43F720 (ret 4) */
uint8_t CC_THISCALL S4R_CTradingBuildingRole_BlockShipActive(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building); /* 0x43F680 (ret 4) */
uint32_t CC_THISCALL S4R_CTradingBuildingRole_BlockShipId(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building); /* 0x43F5E0 (ret 4) */
void CC_THISCALL S4R_CTradingBuildingRole_RefreshTable1D6Entry(game::roles::buildings::CTradingBuildingRole *self, uint32_t index); /* 0x43D540 (ret 4) */
void CC_THISCALL S4R_CTradingBuildingRole_ClearShipTarget(game::roles::buildings::CTradingBuildingRole *self); /* 0x43FBB0 (ret 0) */
void CC_THISCALL S4R_CTradingBuildingRole_RouteCartGoods(game::roles::buildings::CTradingBuildingRole *self); /* 0x440DF0 (ret 0) */
void CC_THISCALL S4R_CTradingBuildingRole_ClearDonkeyTarget(game::roles::buildings::CTradingBuildingRole *self); /* 0x4405A0 (ret 0) */
int32_t CC_THISCALL S4R_CTradingBuildingRole_TargetRoomForKind(game::roles::buildings::CTradingBuildingRole *self, int32_t kind); /* 0x43F290 (ret 4) */
int32_t CC_THISCALL S4R_CTradingBuildingRole_TargetFreeCapacity(game::roles::buildings::CTradingBuildingRole *self); /* 0x43F380 (ret 0) */
uint32_t CC_THISCALL S4R_CTradingBuildingRole_PickTargetWord(game::roles::buildings::CTradingBuildingRole *self, uint32_t flag); /* 0x43CD10 (ret 4) */
int32_t CC_THISCALL S4R_CTradingBuildingRole_KindShortfall(game::roles::buildings::CTradingBuildingRole *self, int32_t kind); /* 0x43C510 (ret 4) */
uint32_t CC_THISCALL S4R_CTradingBuildingRole_SweepTargetsForBuilding(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building); /* 0x43ED70 (ret 4) */
void CC_THISCALL S4R_CTradingBuildingRole_ClearTargetLinks(game::roles::buildings::CTradingBuildingRole *self); /* 0x441960 (ret 0) */
void CC_THISCALL S4R_CTradingBuildingRole_ReleaseOwnedBlocks(game::roles::buildings::CTradingBuildingRole *self); /* 0x43B3F0 (ret 0) */
void CC_THISCALL S4R_CTradingBuildingRole_ClearWord17EIfEquals(game::roles::buildings::CTradingBuildingRole *self, uint32_t id); /* 0x4419C0 (ret 4) */
void CC_THISCALL S4R_CTradingBuildingRole_SetWord17EIfZero(game::roles::buildings::CTradingBuildingRole *self, uint32_t id); /* 0x4419E0 (ret 4) */
void CC_THISCALL S4R_CTradingBuildingRole_UpdateShortfallForIndex(game::roles::buildings::CTradingBuildingRole *self, uint32_t index); /* 0x441EA0 (ret 4) */
uint8_t CC_THISCALL S4R_CTradingBuildingRole_CellHoldsDonkey(void *unusedEcx, game::simulation::CBuilding *building); /* 0x440140 (ret 4) */
void CC_THISCALL S4R_CTradingBuildingRole_RunOwnerRoleAction(game::roles::buildings::CTradingBuildingRole *self); /* 0x43E9C0 (ret 0) */
void CC_THISCALL S4R_CTradingBuildingRole_RunDispatchAction(game::roles::buildings::CTradingBuildingRole *self); /* 0x43ECF0 (ret 0) */
void CC_THISCALL S4R_CTradingBuildingRole_RunFlagActions(game::roles::buildings::CTradingBuildingRole *self); /* 0x43ED30 (ret 0) */
void CC_THISCALL S4R_CTradingBuildingRole_RefreshIfUnmatched(game::roles::buildings::CTradingBuildingRole *self); /* 0x43E370 (ret 0) */
int32_t CC_THISCALL S4R_CTradingBuildingRole_CountPilesForIndex(game::roles::buildings::CTradingBuildingRole *self, int32_t index, uint32_t flag); /* 0x43E160 (ret 8) */
int32_t CC_THISCALL S4R_CTradingBuildingRole_SumAmountsForIndex(game::roles::buildings::CTradingBuildingRole *self, int32_t index); /* 0x43DF80 (ret 4) */
int32_t CC_THISCALL S4R_CTradingBuildingRole_TargetKindShortfall(void *unusedEcx, uint32_t word, int32_t index); /* 0x43E710 (ret 8) */
uint32_t CC_THISCALL S4R_CTradingBuildingRole_UpdatePileStates(game::roles::buildings::CTradingBuildingRole *self); /* 0x43E3D0 (ret 0) */
uint8_t CC_THISCALL S4R_CTradingBuildingRole_HasTradeTarget(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building, uint32_t flag); /* 0x43E870 (ret 8) */
void CC_THISCALL S4R_CTradingBuildingRole_TryTradeTarget(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building, uint32_t flag); /* 0x43E750 (ret 8) */
uint8_t CC_THISCALL S4R_CTradingBuildingRole_IsDispatchDue(game::roles::buildings::CTradingBuildingRole *self); /* 0x43EA00 (ret 0) */
int32_t CC_THISCALL S4R_CTradingBuildingRole_SumCountersForIndex(game::roles::buildings::CTradingBuildingRole *self, int32_t index, uint32_t flag); /* 0x43E230 (ret 8) */
uint8_t CC_THISCALL S4R_CTradingBuildingRole_AssignIdlePilesForIndex(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building, int32_t index); /* 0x441F00 (ret 8) */
uint32_t CC_THISCALL S4R_CTradingBuildingRole_ChooseOwnerAction(game::roles::buildings::CTradingBuildingRole *self); /* 0x441690 (ret 0) */
int32_t CC_THISCALL S4R_CTradingBuildingRole_SumTradeAmounts(game::roles::buildings::CTradingBuildingRole *self, uint32_t flag); /* 0x441430 (ret 4) */
int32_t CC_THISCALL S4R_CTradingBuildingRole_SumTable180MinusTable1AB(game::roles::buildings::CTradingBuildingRole *self, uint32_t unusedArgument); /* 0x4414E0 (ret 4) */
uint8_t CC_THISCALL S4R_CTradingBuildingRole_AssignShipToTrade(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building, game::simulation::ObjectBase *target, uint32_t flag); /* 0x43F450 (ret 0xC) */
uint8_t CC_THISCALL S4R_CTradingBuildingRole_AssignDonkeyToTrade(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building, game::simulation::ObjectBase *target, uint32_t flag); /* 0x43FF90 (ret 0xC) */
void CC_THISCALL S4R_CTradingBuildingRole_NotifyCarriersOfTarget(game::roles::buildings::CTradingBuildingRole *self, uint32_t targetId); /* 0x43E4E0 (ret 4) */
void CC_THISCALL S4R_CTradingBuildingRole_SweepShipTarget(game::roles::buildings::CTradingBuildingRole *self); /* 0x43FC80 (ret 0) */
void CC_THISCALL S4R_CTradingBuildingRole_ServeShipPiles(game::roles::buildings::CTradingBuildingRole *self); /* 0x43F860 (ret 0) */
void CC_THISCALL S4R_CTradingBuildingRole_ServeDonkeyPiles(game::roles::buildings::CTradingBuildingRole *self); /* 0x440280 (ret 0) */
void CC_THISCALL S4R_CTradingBuildingRole_ServeCartPiles(game::roles::buildings::CTradingBuildingRole *self); /* 0x440C60 (ret 0) */
void CC_THISCALL S4R_CTradingBuildingRole_SweepDonkeyTarget(game::roles::buildings::CTradingBuildingRole *self); /* 0x440620 (ret 0) */
void CC_THISCALL S4R_CTradingBuildingRole_NoOpStub(game::roles::buildings::CTradingBuildingRole *self, uint32_t value); /* 0x43C490 (ret 4) */
void CC_THISCALL S4R_CTradingBuildingRole_AddCounterToTable180(game::roles::buildings::CTradingBuildingRole *self, uint32_t pileId, uint32_t index, uint32_t unused); /* 0x43C3E0 (ret 0xC) */
void CC_THISCALL S4R_CTradingBuildingRole_PileIndexStep(game::roles::buildings::CTradingBuildingRole *self, uint32_t pileId, uint32_t oldGood, uint32_t newGood); /* 0x43AFD0 (ret 0xC) */
void CC_THISCALL S4R_CTradingBuildingRole_MovePileCells(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CPile *pile, uint32_t cellA, uint32_t cellB); /* 0x43A8D0 (ret 0xC) */
void CC_THISCALL S4R_CTradingBuildingRole_SetPileStatesFive(game::roles::buildings::CTradingBuildingRole *self, int32_t count); /* 0x441AC0 (ret 4) */
void CC_THISCALL S4R_CTradingBuildingRole_TakeFromPiles(game::roles::buildings::CTradingBuildingRole *self, uint32_t unused, int32_t index, int32_t count); /* 0x441A20 (ret 0xC) */
void CC_THISCALL S4R_CTradingBuildingRole_SetShipField278(game::roles::buildings::CTradingBuildingRole *self, uint32_t shipId); /* 0x4418C0 (ret 4) */
int32_t CC_THISCALL S4R_CTradingBuildingRole_SumAmountsForIndexState4(game::roles::buildings::CTradingBuildingRole *self, int32_t index); /* 0x43E030 (ret 4) */
void CC_CDECL S4R_DrawIconLine_4029C0(int32_t x0, int32_t y0, int32_t x1, int32_t y1); /* 0x4029C0 (cdecl, four arguments; ret 0) */
void CC_STDCALL S4R_DrawPathCellLine_43DA20(int32_t x, int32_t y); /* 0x43DA20 (stdcall, two arguments; ret 8) */
int32_t CC_THISCALL S4R_CTradingBuildingRole_PlaceKeyOnPiles(game::roles::buildings::CTradingBuildingRole *self, int32_t key, int32_t count, uint32_t flag); /* 0x441150 (ret 0xC) */
void CC_THISCALL S4R_CTradingBuildingRole_ServeCarrierGoods(game::roles::buildings::CTradingBuildingRole *self); /* 0x440F30 (ret 0) */
void CC_THISCALL S4R_CTradingBuildingRole_SetDonkeyTarget(game::roles::buildings::CTradingBuildingRole *self, uint32_t id); /* 0x4417C0 (ret 4) */
uint8_t CC_THISCALL S4R_CTradingBuildingRole_HasShipAssigned(game::roles::buildings::CTradingBuildingRole *self); /* 0x43F440 (ret 0) */
uint8_t CC_THISCALL S4R_CTradingBuildingRole_IsActiveShipType(void *unusedEcx, uint32_t shipType); /* 0x43F7A0 (ret 4) */
int32_t CC_THISCALL S4R_CTradingBuildingRole_ApplyIndexKind(game::roles::buildings::CTradingBuildingRole *self, uint32_t index, uint32_t kind); /* 0x4420A0 (ret 8) */
int32_t CC_THISCALL S4R_CTradingBuildingRole_SumMatchedPileSlot10(game::roles::buildings::CTradingBuildingRole *self, game::simulation::ObjectBase *building); /* 0x441BA0 (ret 4) */

#endif
