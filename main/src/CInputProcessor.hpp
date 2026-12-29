/* CInputProcessor.hpp - game::CInputProcessor, the input processor object at 0x794B98 (RTTI vtable 0x5D75FC, final vtable
 * 0x5D7608 after the body). Its deleting destructor is 0x4A99D0; the body (0x4AA5F0) is EH-framed in the original but does
 * plain work: it stores the vtable, clears the list owned at +8 (see ClearQueue), frees the blocks at +0x58 and +4, and zeroes
 * +8, +0x58, +0x5C and +0x60.
 *
 * The selection (the units picked with the mouse) is part of this object, not a class of its own: the mode at +0x50 (0x794BE8)
 * and the vector of the selected object ids at +0x70 (0x794C08). See CInputProcessor_Selection.cpp for RemoveId (0x4AF230).
 *
 * The handlers take the event the state machine dispatches (engine::CEvn_Event: wParam at +8, lParam at +0xC; the
 * CEvn_Logic sender byte at +0x1E).
 */
#ifndef S4R_CINPUTPROCESSOR_HPP
#define S4R_CINPUTPROCESSOR_HPP

#include "game/map/CellRectangle.hpp"
#include "msvc6.h"
#include "msvc6_vector.h"
#include "engine/IEventEngine.hpp"
#include "game/SelectionMode.hpp"

namespace game {

/* Where the handler names come from (the command numbers are the CEvn_Logic types that CNetInputProcessor::Process, 0x4B7BB0, receives):
   - Register*Info: the RTTI class of the static info object the handler registers (for example 0x794B58 CGroupSideBarInfo).
   - Trace strings of the receiver: 0x1389 ChangeWorkingAreaTo (SendWorkingArea), 0x138B SwitchBuildingStatus,
     0x13A9 SendProduceOrder, 0x13B7 RecruteSpecialist.
   - The receiving method's behaviour (less certain than the two above): SendTradeAmount 0x138E and SendTradeDestination 0x138D
     (CTradingBuildingRole), SendCancelWorkshopVehicle 0x13A6 and SendWorkshopOrder 0x13B0 (CWorkshopBuildingRole),
     SendStorageAcceptance 0x13B4, SendDismissSpecialists 0x139D, SendDestroyVehicles 0x13B9, SendCastSpell 0x13B8,
     SendSupplyPriorities 0x13A4, SendTransportPriority 0x13A5, SendStoreGroup 0x13B1, SendPlaceBuilding 0x13A1,
     SendMoveOrder* 0x1396 (a guess from the right click moving the selected settlers).
   A handler that is still named SendOrderNNNN has no evidence that settles its meaning. */
class CInputProcessor {
public:
    /* the object's flag bits (+0x14) of a map object in the selection. 0x200: the object is in the selection; set by the add
       (0x4AD5DE in 0x4AD540, which refuses past kMaxSelected; a second `or ..., 0x200` at 0x4AD9FE is the success path of ApplySelectionAction, 0x4AD640), cleared by RemoveId and gated on by CCart::HandleObjectReached. 0x400: cleared
       together with 0x200 by RemoveId and by the death path (CMapObjectMgr_Kill); no setter is in the exe (no or/bts with 0x400
       on +0x14 found). */
    static constexpr int      kMaxSelected       = 0x64; /* the most units one selection holds: the add (0x4AD540) returns false at this count (cmp ecx, 0x64) */

    /* the object at 0x794B98 (a singleton at a fixed address, see the Globals rule) */
    static CInputProcessor &Instance() { return s_instance; }
    static CInputProcessor s_instance; /* 0x794B98 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */
    /* the byte at an offset from the object, for code that reads a member by another type */
    static uint8_t *ByteAt(uint32_t offset) { return reinterpret_cast<uint8_t *>(&s_instance) + offset; }
    /* the selection's u16 id list: its begin and end dwords (0x794C0C and 0x794C10; the vector at +0x70 is 0x794C08) */
    static uint32_t &SelectionBegin() { return *reinterpret_cast<uint32_t *>(ByteAt(0x74)); }
    static uint32_t &SelectionEnd() { return *reinterpret_cast<uint32_t *>(ByteAt(0x78)); }

    /* 0x4AF230 (thiscall, one argument: the object id; ret 4): removes the id from the selection. An id greater than zero
       clears the bits 0x200 and 0x400 of the object's flags (+0x14); the id is then removed from the vector (the first
       match only). When the vector becomes empty, the originals 0x4AF340 (with 0) and 0x4AF560 run. */
    void RemoveId(int id);
    /* 0x4AF1B0 (thiscall, one stack argument: the id; ret 4; returns the object's flags, or the id when nothing is done): an id above
       zero whose object exists is appended to the selection vector (its size must be below 0x64, or the vector empty), the object
       0x59BB90(0x1E4, 0) is called on the object at +8 of this, and the object gets 0x200 when its 0x2000 flag is set, else 0x400. */
    uint32_t AddId(int id);

    /* 0x4B0240 (thiscall, no arguments; ret): clears the selection. Each selected object loses bits 0x200 and 0x400 of its
       flags; a building (kind 8) also gets virtual slot 12 of its role (+0x58). The vector is then emptied (last = first). */
    void ClearIds();

    /* 0x4AD540 (thiscall, two stack arguments: the kind and the sector key; ret 8): adds the local player's settlers of the kind
       that stand in the sector to the selection: each gets 0x200 in its flags and its id goes to the vector. The candidates are
       the chain of CSettlers::Lookup(player, kind) (the +0x2A links). Returns true when one was added. Returns false at once when
       the selection already holds kMaxSelected. */
    bool SelectKindInSector(int kind, uint32_t sector);

    /* 0x4AF680 (thiscall, no arguments; ret): the building-site scan, stepped by selectionMode. PlaceBuilding: one step with
       flag 1, then PlaceBuildingScan. PlaceBuildingScan: one step with flag 0; when it succeeds, PlaceBuildingRescan and the byte
       0x794C18 = 1. PlaceBuildingRescan: a
       counter at 0x794B90 counts to 5, then the step 0x4AFE90 runs and the counter is cleared. Every path that does not return
       early runs 0x4AF740. The helpers 0x4AFB20, 0x4AFE90 and 0x4AF740 are original (the boundary). */
    void UpdateSiteScan();

    /* 0x4AF420 (thiscall, no arguments; ret): resets the selection display. selectionMode = None. When the first selected object is
       a building, its role's virtual slot 22 runs with (object, 0). CLogic's words +0x10, +0x14 and +0x18 are cleared. The cursor
       shape is set to 0 (shown), the icon layer is switched off, the icon map at 0x681CEC frees its chains (TSparseMapU8), its
       words +0x20 and +0x24 are cleared, the byte 0x794EFC is cleared and the gfx object at 0x794C20 is set. The vector of ids is
       not changed. */
    void ResetSelectionDisplay();

    /* 0x4AF560 (thiscall, no arguments; ret): empties the selection for the game: the display is reset (ResetSelectionDisplay),
       the ids are cleared (ClearIds), and event 0x25B goes to the event engine when there is one. Its EH frame is not reproduced. */
    void EmptySelection();

    /* 0x4AF340 (thiscall, one stack argument, unused; ret 4; returns false): ResetSelectionDisplay, the dword at +0x1C is cleared,
       then event 0x260 and event 0x259 go to the event engine when there is one. Its EH frame is not reproduced; no exception
       can pass through the sends in the rebuilt path. */
    bool NotifySelectionReset(int unused);

    /* 0x4AF5F0 (thiscall, no arguments; ret): ResetSelectionDisplay, NotifySelectionReset (0), then event 0x25B when there is an
       event engine. Its EH frame is not reproduced. */
    void ResetAndNotify();

    /* 0x4B02F0 (thiscall, no arguments; ret): when the selection holds ids, ClearIds and ResetAndNotify. Called by CLogic::Update
       for a player who has left the game. */
    void ClearSelectionIfAny();

    /* 0x4AF300 (thiscall, one stack argument, unused; ret 4; returns false): ClearIds, the CLogic words +4 and +8 cleared and the
       byte +0xC cleared, then NotifySelectionReset with the argument. */
    bool ClearIdsAndNotify(int unused);

    /* 0x4262C0 (cdecl, one stack argument: the index; ret; returns al): true when the byte at +0x1DD of the 848-byte record
       index of the table at 0x68CFB0 equals 7. The index is the 32-bit value the callers pass (the drag anchor word at +0x10 in
       the UpdateSiteScan helpers); what the records and the index mean is not known yet (a guess: a kind of map record). */
    static bool RecordKindIsSeven(uint32_t index);

    /* 0x4AFE70 (cdecl, three stack arguments: the pointer to an int, lo, hi; ret): clamps the int to lo..hi (a value below lo is
       set to lo, a value above hi to hi). Called by the drag-step helpers 0x4AFB20 and 0x4AFE90. */
    static void ClampToRange(int *value, int lo, int hi);

    /* the handler slots of the table at +4 (see CInputProcessor.cpp kBlockStores); each is thiscall with one stack argument, ret 4 */
    /* 0x4AF330 (slot 8): EmptySelection, then returns false */
    bool EmptySelectionReturnFalse(int unused);
    /* 0x4B0760 (slot 332): the selection mode becomes PickCameraTarget; returns true */
    bool BeginCameraTargetMode(int unused);
    /* 0x4ACB10 (slot 168): the dword at the argument's +8 is stored at +0x14 of this (not named yet); returns true */
    bool SetOrderArgument(const engine::CEvn_Event &event);
    /* 0x4AAA70 (slot 12): returns true, no other effect (thiscall, one stack argument, unused; ret 4) */
    bool ReturnTrue(int unused);
    /* 0x4AE1C0 (slot 140) and 0x4AE250 (slot 124): return false, no other effect (thiscall, one stack argument, unused; ret 4) */
    bool ReturnFalse(int unused);
    /* 0x4AD050 (slot 268): CLogic's words +0x10, +0x14 and +0x18 cleared; returns false (thiscall, one stack argument, unused; ret 4) */
    bool ClearSelectionRefresh(int unused);
    /* 0x4AF2E0 (slot 296): the byte at +0x69 becomes 1 when it was 0, else 0; the same value goes to CLogic's byte +0xC; returns false */
    bool ToggleInfoDetail(int unused);
    /* 0x4AE1D0 (slot 148): the selection mode becomes MoveWithModifier8 and the icon layer is switched on; returns true */
    bool BeginMoveWithModifier8Mode(int unused);
    /* the send-event family: a CEvn_Logic of the given type and words, sent to the session (CNetGame::Send) when there is one */
    static void SendLogicToSession(unsigned type, unsigned wParam, unsigned lParam);
    /* 0x4AC030 (slot 72): sends type 0x13A7, wParam = the first selected id, lParam = the argument's +0xC; returns true */
    bool SendOrder13A7(const engine::CEvn_Event &event);
    /* 0x4AC0E0 (slot 76): sends type 0x13A8, wParam = the first selected id in the high word and the argument's +8 word in the low
       word, lParam = the argument's +0xC; returns true */
    bool SendOrder13A8(const engine::CEvn_Event &event);
    /* 0x4ABDA0 (slot 40): sends type 0x138B, wParam = the first selected id, lParam 0; returns true (the argument is unused) */
    bool SendSwitchBuildingStatus(int unused);
    /* the words of the family: the first selected id in the high word and the argument's +8 word in the low word, lParam the
       argument's +0xC; the type is given */
    void SendFirstAndArgumentWords(unsigned type, const engine::CEvn_Event &event);
    /* 0x4AB670 (table offset 292, see kBlockStores): sends type 0x13B0 with the words above; returns false */
    bool SendWorkshopOrder(const engine::CEvn_Event &event);
    /* 0x4AB730 (table offset 288, see kBlockStores): sends type 0x13B4 with the words above; returns false */
    bool SendStorageAcceptance(const engine::CEvn_Event &event);
    /* 0x4AC1A0 (slot 84): the selection mode becomes TradeDestination, this+0x10 = the argument's dword at +0xC, the icon layer on,
       cursor shape 6; returns true */
    bool BeginTradeDestinationMode(const engine::CEvn_Event &event);
    /* 0x4AAC70 (table offset 80): CLogic's byte +0x1C = (the argument's word +8 == 1); the statistic 0x4BA360 runs on 0x795938;
       returns false (thiscall, one stack argument; ret 4) */
    bool SetRecordStatistics(const engine::CEvn_Event &event);
    /* 0x4ABCA0 (table offset 32): 0x41F960 runs on the first selected object (ecx = the object, no arguments; original, the
       boundary); returns true (thiscall, one stack argument, unused; ret 4) */
    bool CallFirstSelectedObject(int unused);
    /* 0x4AB2F0 (table offset 64): when the argument's dword +0xC is a pointer whose dword +4 is 0x1C, 0x426710 runs (esi, 0, the byte
       +0x69; cdecl, original); CLogic gets 0x426710 at +4, esi at +8 and the byte +0x69 at +0xC; returns false */
    bool SetLogicCallback(const engine::CEvn_Event &event);
    /* CLogic's command record: +4 the function, +8 the info object, +0xC the byte (the shared store of the register handlers) */
    static void SetPanelRefresh(const void *fn, const void *info, uint8_t flag);
    /* 0x4AB460 (table offset 176), 0x4AB4A0 (offset 180), 0x4AB4E0 (offset 184): each runs its register function (cdecl: the info
       object, 0, the byte +0x69; original, boundary) and stores the command with SetPanelRefresh; returns false */
    bool RegisterSettlerStatisticInfo(int unused);
    bool RegisterFreeCarrierInfo(int unused);
    bool RegisterSettlerProductionInfo(int unused);
    /* 0x4AB520 (table offset 116): sends event 0x278 (wParam 0, lParam 0) to the event engine when there is one; returns false */
    bool SendEvent278(int unused);
    /* 0x4AB5A0 (table offset 188): 0x4A1760 runs on 0x7946C0 (cdecl, the boundary); the command is stored; returns false */
    bool RegisterGoodsStatisticInfo(int unused);
    /* 0x4AB5E0 (table offset 192): the argument's dword +8 goes to the global 0x7943D4; 0x4A18C0 runs on 0x794398 (cdecl, the
       boundary); the command is stored; returns false */
    bool RegisterGoodDistributionInfo(const engine::CEvn_Event &event);
    /* 0x4ACCB0: 0x475090 runs on 0x794B58 (cdecl, the info object, 0, 0; original, boundary); CLogic's record at +0x10 = the
       function, +0x14 = the info, +0x18 = 0; returns false */
    bool RegisterGroupInfo(int unused);
    /* 0x4ACCE0: this's word +0x14 = -1; 0x4750B0 runs on 0x7941A8 (cdecl, 0, 0; original, boundary); the CLogic record as above
       with +0x18 = 0; returns false */
    bool RegisterMagicSpellInfo(int unused);
    /* 0x4ACD20: 0x4268D0 runs on 0x7940F0 (cdecl, the info, 0, the first selected id; original, boundary); CLogic's record at
       +0x10 = the function, +0x14 = the info, +0x18 = the first selected id; returns false */
    bool RegisterAddSoldierInfo(int unused);
    /* the shared body of the first-selected registers (0x4ACD20, 0x4ACD70, 0x4ACDC0, 0x4ACE10): fn(info, 0, the first selected id)
       is run as cdecl, then CLogic's record at +0x10 = fn, +0x14 = info, +0x18 = the first selected id */
    void RegisterFirstSelected(const void *fn, const void *info);
    /* 0x4ACD70 (fn 0x4268F0, info 0x794A10): false */
    bool RegisterAddToolInfo(int unused);
    /* 0x4ACDC0 (fn 0x426910, info 0x794828): false */
    bool RegisterWeaponInfo(int unused);
    /* 0x4ACE10 (fn 0x426930, info 0x793F38): false */
    bool RegisterPortGoodsOutInfo(int unused);
    /* 0x4ACE60 (fn 0x426950, info 0x794B18): false */
    bool RegisterPortGoodsTradeInfo(int unused);
    /* 0x4ACEB0 (fn 0x426970, info 0x794078): false */
    bool RegisterStorageInfo(int unused);
    /* 0x4ACF00: the icon map's chains freed (all but the last of each, as the reset does), its counters +0x20 and +0x24 cleared;
       0x426990 runs on 0x7943E0 (cdecl, info, 0, 0; original, boundary); CLogic's record at +0x18 = 0; false */
    bool RegisterEyeCatcherInfo(int unused);
    /* 0x4AD000 (fn 0x426AB0, info 0x7945C0): false */
    bool RegisterAddVehicleInfo(int unused);
    /* 0x4AB7F0 (type 0x13AA): sends with wParam = the first selected id and lParam = the argument's dword at +8; false */
    bool SendOrder13AA(const engine::CEvn_Event &event);
    /* 0x4AB8A0 (type 0x13AB): sends with wParam = the first selected id and lParam = the argument's dword at +0xC; false */
    bool SendOrder13AB(const engine::CEvn_Event &event);
    /* 0x4AB950 (type 0x13A9), 0x4ABA10 (type 0x13B7), 0x4AC3D0 (type 0x138E): the packed words of SendFirstAndArgumentWords;
       0x4AB950 and 0x4ABA10 return false, 0x4AC3D0 returns true */
    bool SendProduceOrder(const engine::CEvn_Event &event);
    bool SendRecruitSpecialist(const engine::CEvn_Event &event);
    bool SendTradeAmount(const engine::CEvn_Event &event);
    /* 0x4AACA0: 0x4BA690 runs on 0x7949B0 (cdecl, info, 0, 1; original, boundary); CLogic's record with byte 1; true */
    bool RegisterEconomyGameInfo(int unused);
    /* 0x4AAC60 (table entry, no slot name): the debug text "Handle internal error in InputProcessor" goes to OutputDebugStringA;
       returns false (thiscall, one stack argument; ret 4) */
    bool InternalErrorReturnFalse(const void *unused);
    /* 0x4AB240 (table entry): the lookup 0x426090 (thiscall on 0x6E4F80, the player dword and the argument's +0xC; ret 8; original,
       boundary) gives a node; when it exists and the event engine is set, event 0x13 goes with wParam = the node's dword +0x18 high
       word (signed) and lParam = its low word; returns false */
    bool CenterViewOnBuilding(const engine::CEvn_Event &event);
    /* 0x4AB630 (table entry): 0x4A19B0 runs on 0x7944C8 (cdecl, info, 0, the byte +0x69; original, boundary); CLogic's command
       stored; returns false */
    bool RegisterTransportPriorityInfo(int unused);
    /* 0x4B0670 (table entry): sends type 0x13A6 to the session (wParam = the first selected id, lParam 0); then EmptySelection;
       returns true */
    bool SendCancelWorkshopVehicle(int unused);
    /* 0x4AC600 (type 0x13BA): the packed words of SendFirstAndArgumentWords; returns true */
    bool SendOrder13BA(const engine::CEvn_Event &event);
    /* 0x4AE430 (table entry; no calls): the selection's ids are walked; an id whose object is a settler (kind 1) is removed from
       the selection when the flag from the argument (the dword +8 != 0) equals (the byte +0x21 < the table byte at
       0x72E14A + 4*idx / 2), and the object's flags 0x600 are cleared; the argument's byte +0x1E must equal the local player;
       returns false */
    bool RemoveSelectedByHealth(const engine::CEvn_Event &event);
    /* 0x4AE540 (type 0x1394), 0x4AE620 (type 0x1395), 0x4AE710 (type 0x1393): with a selection, the send to the session (wParam =
       the first selected id, lParam 0) when the net game exists; 0x4AE540 then returns true, else EmptySelection and false;
       0x4AE620 returns true when sent, else ClearIds and 0x59BB90(0x191, 0) (stdcall forwarder, boundary) and false; 0x4AE710 runs
       EmptySelection after the send and returns true. An empty selection returns false (0x4AE540, 0x4AE620) or true (0x4AE710). */
    bool SendOrder1394OrEmpty(int unused);
    bool SendOrder1395OrClear(int unused);
    bool SendOrder1393AndEmpty(int unused);
    /* the per-id send: a CEvn_Logic of the type with wParam = each selected id and lParam 0, to the session (when there is one) */
    void SendLogicForEachSelected(unsigned type);
    /* 0x4AE7E0 (type 0x1391) and 0x4AE900 (type 0x1392): SendLogicForEachSelected; true */
    bool SendOrder1391ForEach(int unused);
    bool SendOrder1392ForEach(int unused);
    /* 0x4B0560 (type 0x13B9): SendLogicForEachSelected, then EmptySelection; true */
    bool SendDestroyVehicles(int unused);
    /* 0x4ADC30 (table entry): the centroid of the selected objects of the local player (the high nibble of the byte +0x20 equals
       the local player; buildings, kind 8, left out): the sum of the low word of +0x18 (x) and of the signed high word (y), each
       divided by the count (signed idiv); event 0x13 with wParam = the average y and lParam = the average x goes to the event engine
       when there is one; false. Nothing is sent when no object counts. */
    bool CenterViewOnSelection(int unused);
    /* 0x4ABE50 (table entry): SendLogicToSession with type 0x138C, wParam = the first selected id, lParam 0 (the original faults on
       an empty selection, as SendFirstAndArgumentWords does); true */
    bool SendOrder138C(int unused);
    /* 0x4AE370 (table entry): event 0x260 (wParam 0, lParam 0) to the event engine when there is one; 0x46C500 runs on 0x794058
       (cdecl, info, 0, the byte +0x69; original, boundary); CLogic's command stored; false */
    bool SendEvent260AndRegister(int unused);
    /* 0x4ABBA0 (table entry): this+0x1C = 0; 0x427610 (thiscall on 0x6E4F80 with the low word and the high word of the argument's
       dword +0xC, the local player, this+0x10 and 0; ret 0x14; original, boundary) decides; when it is positive, the type 0x13A1
       logic goes to the session (wParam = this+0x10, lParam = the argument's dword +0xC), NotifySelectionReset runs with the
       argument, and 0x59BB90(0x191, 0) runs; true */
    bool SendPlaceBuilding(const engine::CEvn_Event &event);
    /* 0x4AD3C0 (free function, no arguments, ret; ecx unused; a static member as it has no this): the object of the local player
       nearest the cursor. The projection 0x4CA970 (a CStateGame method, thiscall on the object at 0xA32A04, two out pointers, ret 8;
       original, boundary) gives x and y; a table of 100 signed (dx, dy) pairs at 0x66E6ED is walked; for each in range (unsigned
       compare against the map width at 0x6829A8), the tile word at 0x681DFC[y * width + x] selects a record of 20 bytes at 0x9040FC
       whose high word is an object index (0 = none); the object at 0x7798A4[index] with owner byte +0x12 equal to the local player
       ends the walk. Returns the index found (the last nonzero one when none matched). */
    static uint32_t FindOwnEcoSectorAtCursor();
    /* 0x4AD070 (table entry): when the argument is set and FindOwnEcoSectorAtCursor gives an object, type 0x13A5 goes to the session with
       wParam = the argument's words +8 and +0xC packed, lParam = the object; false */
    bool SendTransportPriority(const engine::CEvn_Event *event);
    /* 0x4AD470 (table entry): the same search; when it finds an object, type 0x13A3 goes to the session with wParam = the object
       and the argument's word +8 packed, lParam = the argument's dword +0xC; false */
    bool SendOrder13A3AtCursor(const engine::CEvn_Event &event);
    /* 0x4B0320 (thiscall, no arguments; ret 0): when the selection is not empty, the event 0x260 goes to the event engine when there is one;
       then the first selected object's kind (byte +0x0A, minus 1) selects a case: settler (kind 1): with the low nibble of the field
       +0x14 equal to 7, 0x457BC0 (info 0x794550) is registered; with the word +0x0C equal to 0x3C, slot 33 of the role at +0x64 runs with 0;
       else 0x457970 (info 0x794A20) is registered. Kind 2: word 1 registers 0x46C500 (info 0x794058); word 2 registers it when the selection
       holds more than one id, else slot 37 of the object runs with 0; word 3 runs slot 37. Kind 4: word 4 registers 0x46C500, word 5
       runs slot 37. Kind 8 (a building): with the engine, slot 22 of the role at +0x58 runs with (the object, 0). Others do nothing. */
    void DispatchSelectedKind();
    /* 0x4ABCC0 (table entry): when the argument's dword +8 is 0, DispatchSelectedKind and true; else the type 0x138A logic goes to
       the session (wParam = the first selected id, lParam 0), EmptySelection, 0x59BB90(0x191, 0) (boundary) and true */
    bool SendOrder138AOrDispatch(const engine::CEvn_Event &event);
    /* 0x4AB330 (table entry): when the byte at 0x7D19DC + 48 * player is set: ClearIds, the icon map chains freed (FreeChainsButLast)
       and its counters +0x20 and +0x24 cleared, the selection mode becomes PlaceBuilding, this+0x10 = the argument's dword +0xC, the icon
       layer on and cursor shape 3; true. Otherwise false. */
    bool EnterBuildingPlacement(const engine::CEvn_Event &event);
    /* 0x4AE260 (table entry): when the selection holds ids, a buffer of 2 bytes per id is allocated on the game heap (operator new's
       equivalent), the ids are copied into it, and a CEvn_Logic of type 0x139D (wParam 0, lParam 0, player = the local player) carries
       the buffer at +0x18 and the byte (2 * count) & 0xFF at +0x1C; it goes to the session when the net game exists (the net layer takes
       the buffer: CNetGame::Send hands the pointer on and does not free it). Returns true; false for an empty selection. */
    bool SendDismissSpecialists(int unused);
    /* 0x4ABAD0 (table entry): the same search as 0x4AD3C0 (FindOwnEcoSectorAtCursor); when it finds an object, type 0x13AF goes to the
       session with wParam = the object and the argument's word +8 packed, lParam = the argument's dword +0xC; false */
    bool SendOrder13AFAtCursor(const engine::CEvn_Event &event);
    /* 0x4AD640 (table entry): the selection by action. The argument: dword +8 = the action (0x1D to 0x3D are kinds in groups of three
       SelectKindInSector calls), dword +0xC = the count (0: a single selected settler whose word +0xC is the action, else the settler
       lookup 0x455720 with the player, stepping the key while it is a lookup key; 1: the area state (0x4A9710, the gfx sizes), 2: the
       cursor's tile (0x4CA970 projection) and SelectKindInSector). A selection change sends event 0x13 at the object's position. Always false. */
    bool ApplySelectionAction(const engine::CEvn_Event &event);
    /* 0x4AE010 (table helper; thiscall, one stack argument; ret 4): dword +8 = flags (bits 3, 4, 2 become 1, 4, 2), dword +0xC = a
       packed position (negative: flags 8; zero: nothing; outside the map: nothing). With a selection of settlers (or buildings:
       EmptySelection and false), up to 100 ids are copied to a new buffer and a CEvn_Logic 0x1396 carries it (player, lParam = the
       flags, logic18 = the buffer, logic1c = the byte count) to the net game; then 0x4F3640 on the object at 0xA32A20 with 0xA. True. */
    bool SendMoveOrder(engine::CEvn_Event &event);
    /* 0x4AE1F0 (table entry; thiscall, one stack argument; ret 4; true): dword +8 = 8, SendMoveOrder, NotifySelectionReset, 0x59BB90(0x191, 0) */
    bool SendMoveOrderMode8(engine::CEvn_Event &event);
    /* 0x4AE230 (table entry; thiscall, one stack argument; ret 4): dword +0xC = -1, then SendMoveOrder (its result) */
    bool SendMoveOrderWithoutPosition(engine::CEvn_Event &event);
    /* 0x4ACB20 (table entry; thiscall, one stack argument; ret 4; true): when dword +8 has 0x10 or this+0x14 is -1, SendMoveOrder.
       Else the selected settlers with word +0xC 0x2D are compared by HexDistance from the argument's packed position (x low, y high);
       the nearest one's word +8 with this+0x14 low word goes in a CEvn_Logic 0x13B8 (wParam, lParam = (y << 16) + x) to the net game. */
    bool SendCastSpell(engine::CEvn_Event &event);
    /* 0x4AAD50 (table entry; thiscall, one stack argument; ret 4; false). With dword +0xC zero: the first selected id must be a kind 2
       or 4 object (else nothing); ClearIds and NotifySelectionReset; the object's word +0x2A (or the table row word 0x732058 for the
       player when it is zero) is the next id, followed while the candidate is not the first id and has flag 0x8000; the candidate is
       selected (PushBack), DispatchSelectedKind runs, flag 0x400 (when 0x4000 was set) or 0x200 is set and event 0x13 goes at its
       position. Otherwise 0x59BB90(0x191, 0). With a nonzero +0xC: ClearIds and NotifySelectionReset only. */
    bool SelectNextVehicle(const engine::CEvn_Event *event);
    /* 0x4AAF40 (table entry; thiscall, one stack argument; ret 4; false; the lookup is 0x426090). With dword +0xC zero: the first selected object's word +0xC is the
       key (nothing when the selection is empty or one id; NotifySelectionReset and 0x59BB90). ClearIds, NotifySelectionReset, then the
       building list lookup 0x426090 (CBuildingLists::NextObject on 0x6E4F80) with the player and the key; a null node gives 0x59BB90(0x191, 0);
       else the node's word +8 is the building: PushBack, DispatchSelectedKind, flag 0x200, the building's role slot 12 (no arguments) and
       event 0x13 at its position. */
    bool SelectNextBuilding(const engine::CEvn_Event &event, uint32_t lookupAddress);
    /* 0x426370 (stdcall, one argument: the object id; ret 4; static): the tile scan of an object's icon area. The object's packed
       position (+0x4C) gives the centre tile (0x420290); its record's high word is the object index o. The table row k = 83 * (the
       low nibble of +0x20) + the word +0xC gives the count n at 0x68D19C + 848 * k; steps 3 (or 4 when n > 5) rings split n: ring j
       covers the offsets of the pairs at 0x66E5BC (start word, end word) for hi = (j + 1) * n / steps, and its value is the byte at
       0x5C4874 (0x5C4880) + 4 * j. Each tile in the ring (offsets 0x66E6ED, the object's packed position from +0x50) inside the map whose
       record's high word is o is inserted into the icon map's bucket of its row (sorted by x; a 12-byte pool node with the value);
       the map's count +0x20 grows. */
    static void MarkWorkingAreaCells(uint32_t objectId);
    /* 0x4AACD0 (table entry; thiscall, one stack argument; ret 4): when the selection holds ids and the first is a building (kind 8):
       selectionMode 3, MarkWorkingAreaCells of that id, the icon layer on; true. Else NotifySelectionReset and 0x59BB90(0x191, 0); false. */
    bool ShowWorkingArea(const engine::CEvn_Event &event);
    /* 0x4265F0 (stdcall, three stack arguments: the object id, the x and y pointers (in, then out); ret 0xC; static; returns bool).
       The search starts at the position *x, *y: the ring offsets of 0x66E6ED (dx at -1, dy at 0; the control byte at +5 keeps going
       while below 5; the first ring of entries at 0x66E6EE) give candidates (px, py); the first candidate inside the map whose tile's record
       has an object is taken. Then, when HexDistance(px - ox, py - oy) is below 60 (ox, oy = the object's packed position) and the
       candidate's tile and the object's centre tile have the same owner (the high word of their records), *x = px, *y = py and true. */
    static bool FindWorkingAreaCell(uint32_t objectId, int32_t *x, int32_t *y);
    /* 0x4ABF00 (table entry; thiscall, one stack argument; ret 4; true): the argument's packed position (x low, y high) and the first
       selected id go to FindWorkingAreaCell; when it finds the tile, a CEvn_Logic 0x1389 (wParam = the first id, lParam = the found
       packed position, player) goes to the net game, then NotifySelectionReset and 0x59BB90(0x191, 0). */
    bool SendWorkingArea(const engine::CEvn_Event &event);
    /* 0x4AC1E0 (table entry; thiscall, one stack argument; ret 4; true): the argument's packed position (x low, y high) and the ring
       offsets of 0x66E6ED (count + 1 entries, the count is the word at 0x66E5D2): each tile inside the map whose icon-table entry (0x681E08)
       is a building (kind 8) is tested by 0x43CB10 (boundary; its this is the role of the first selected building, the argument the
       building's word +8); a match sends a CEvn_Logic 0x138D (wParam = the first selected id, lParam = that word, player) to the net game,
       calls the first building's role virtual slot 12 (no arguments), NotifySelectionReset and 0x59BB90(0x191, 0). The loop goes on. */
    bool SendTradeDestination(const engine::CEvn_Event &event);
    /* 0x4AC9C0 (table entry; thiscall, one stack argument; ret 4; true): ResetSelectionDisplay; the two packed positions of the argument
       (dword +8: its sign bit is the drag flag, x low, y high; dword +0xC: x low, y high) give the box min and max: +0x3C = min x, +0x40 = min y,
       +0x44 = max x, +0x48 = max y; +0x6A = 1; +0x38 = the local player. The count from 0x4B0730 (boundary, cdecl, no arguments): with the drag
       flag and a count, +0x4C = count and +0x64 = 1; else ClearIds with +0x4C and +0x64 = 0. Then CEvn_Event 0x259 (0, 0) to the engine. */
    bool BeginBoxSelection(const engine::CEvn_Event &event);
    /* 0x4B0770 (table entry; thiscall, one stack argument; ret 4; true): the ring of 0x66E6ED (count + 1 entries, count = the word at
       0x66E5C6) around the packed position of the argument (x low, y high). Each tile inside the map with an icon-table entry (0x681E08)
       is an object: kind 0x80 is taken, else an object of the local player with kind 1, 2 or 4 is taken into a local vector (msvc6::Vector
       of uint16). A tile of 0 records its position in the globals 0xA1826C/0xA18270 and keeps the last object. When objects were accepted, 0x4AEBE0
       picks one of them after the loop. That object, or else the one that ends the
       loop sets the globals 0xA18262 (word +8) and 0xA18264 (dword +4), or both zero with 0xA1826C/0xA18270 = x, y; the selection mode = Selection. */
    bool PickTileObjects(const engine::CEvn_Event &event);
    /* 0x4AC900 (table entry; thiscall, one stack argument; ret 4; true): ClearIds; when this+0xC is zero, 0x4AED70 (boundary; thiscall,
       the position x, y; ret 8) gives a settler id; with an id: +0x4C = 0x4A97C0(id) (boundary, cdecl), +0x64 = 2, the low word of the
       record of the id's tile (the position from +0x18) to 0x794F08, dword +8 & 0x10 to 0x794F04, then 0x4AEFD0 (boundary; thiscall,
       x, y; ret 8). Then the CLogic command words (+4, +8, byte +0xC) cleared and DispatchSelectedKind. */
    bool SelectAtPosition(const engine::CEvn_Event &event);
    /* 0x4AC6D0 (table entry; thiscall, one stack argument; ret 4; true): the object at the packed position of the argument (0x4AED70,
       boundary; thiscall, x and y; ret 8). Without an object: the CLogic words cleared, and when the argument's bit 3 (drag) is clear:
       ClearIds, CallForwarder 0x191, and the CEvn_Event 0x25B (0, 0) to the engine. With an object (CLogic words cleared): when the drag bit
       is set and the object's flag 0x4000 is clear, the first selected object and this object go through 0x4A9790 (boundary, cdecl);
       unless they are equal (and not 0 or 0x10000) ClearIds, and when they are equal the object's flag 0x200 removes it (RemoveId) and
       DispatchSelectedKind runs. Otherwise the object is added (PushBack, while the selection is below 100), flag 0x400 when 0x4000 was set,
       else flag 0x200 and, for a building, its role's slot 12 on the last selected building; then DispatchSelectedKind. */
    bool SelectPickedObject(const engine::CEvn_Event &event);
    /* 0x4ADD40 (table entry; thiscall, one stack argument; ret 4; returns false): the kind n = [source+8] (1..10) of the object at
       0x62C8DC (slot 3: count, slot 4: id list, both thiscall with player and n). n is stored at +0x18. The selection is cleared (see
       the .cpp); each id whose object has flag 0x2000 gets 0x200 and is appended, until 100 ids are selected. Then DispatchSelectedKind
       when the count is positive. The object at 0x62C8DC and the flag 0x2000 are not named in the repo. */
    bool SelectGroup(const engine::CEvn_Event &event);
    /* 0x4AD160 (table entry; thiscall, one stack argument, unused; ret 4; returns false): see the .cpp for the two arrays, the
       remainder and the CEvn_Logic 0x13A4 events sent to CNetGame. */
    bool SendSupplyPriorities(const engine::CEvn_Event &event);
    /* 0x4ADB00 (table entry; thiscall, one stack argument; ret 4; returns false): kind n = [source+8] (1..10) and up to 100 selected
       ids copied to a buffer; CEvn_Logic 0x13B1 (wParam = kind, logic18 = buffer, logic1c = byte count) to CNetGame. */
    bool SendStoreGroup(const engine::CEvn_Event &event);
    /* 0x4AEA20 (thiscall, no arguments; ret 0): the update 0x4AEA30 (not rebuilt yet, called at its original address), then the byte
       at +0x34 is cleared. */
    void FinishBoxSelection();
    /* 0x4AEA30 (thiscall, no arguments; ret 0): the keyed update of the group A (+0x58..+0x5C) into the selection; see the .cpp. */
    void ApplyBoxSelection();
    /* 0x4AAA80 (thiscall, no arguments; ret 0): the update pump (gate calls, 0x4AF680, then the event loop of the CStateGame sub-object). */
    void RunUpdatePump();
    /* 0x4AFE90 (thiscall, three stack arguments: player, pos, flag; ret 0xC; returns false): the drag window of the player; see the .cpp. */
    bool ScanBuildingSites(uint32_t player, uint32_t pos, uint32_t flag);
    /* 0x4AFB20 (ret 0xC): the finer step of the building site scan (see CInputProcessor_Slots.cpp) */
    bool TileWindowStep(uint32_t player, uint32_t pos, uint32_t flag);
    /* 0x4AF740: the hover cell of the cursor (see CInputProcessor_Slots.cpp) */
    void UpdateSiteCursor();
    /* 0x4AEFD0: the spiral pick around (x, y) (see CInputProcessor_Slots.cpp) */
    void SelectSameKindAround(int32_t x, int32_t y);
    /* 0x4AED70: the object id picked at (x, y), or zero (see CInputProcessor_Slots.cpp) */
    uint32_t PickObjectIdAt(int32_t x, int32_t y);
    /* 0x4AEBE0: the accepted candidate of the out list with the largest map y, or zero (static; see CInputProcessor_Slots.cpp) */
    static uint32_t FindCandidateAt(void *candidates, int32_t x, int32_t y);
    /* 0x4AD140: -1 for a negative value, else +1 (static, cdecl; see CInputProcessor_Slots.cpp) */
    static int32_t RestSign(int32_t value);
    /* 0x4B0730: the value of the first selected object, or zero (static, cdecl; see CInputProcessor_Slots.cpp) */
    static uint32_t FirstSelectedValue();
    /* 0x4BC580 (cdecl, no arguments; ret 0; returns al): 1 when a selected object has the kind byte 1, else 0 (static; see
       CInputProcessor_Selection.cpp). Used by CTutorial::HandleEvent. */
    static uint8_t AnySelectedFlag1();
    /* 0x4BC620 (cdecl, no arguments; ret 0; returns eax): the type word of the first selected object with the kind byte 8, or 0
       (static; see CInputProcessor_Selection.cpp). Used by CTutorial::HandleEvent. */
    static int32_t SelectedFlag8Word();
    /* 0x4A9790: the value of an object through 0x4A9710 (static, cdecl; see CInputProcessor_Slots.cpp) */
    static uint32_t ObjectValue(const uint8_t *obj);
    /* 0x4A97C0: the object value of an id (zero for an id of zero or less; static, cdecl; see CInputProcessor_Slots.cpp) */
    static uint32_t ObjectValueOfId(int32_t id);
    /* 0x4AABD0: the event fetch of the CStateGame event ring into a 0x20-byte buffer (static; see CInputProcessor_Slots.cpp) */
    static void FetchEvent(void *state, uint8_t *out);
    /* 0x4A99F0: builds the event list at +8 with the 148 handler entries (see CInputProcessor_Slots.cpp) */
    void BuildEventList();
    /* 0x4AB0C0 (table entry) is the same routine with the lookup 0x426040 (a wrapper of 0x426090, thiscall on 0x6E4F80) */
    /* 0x4AC490 (type 0x138F): the packed words of SendFirstAndArgumentWords; true */
    bool SendOrder138F(const engine::CEvn_Event &event);
    /* 0x4AC550 (type 0x1390): wParam = the first selected id, lParam = the argument's dword at +8; true */
    bool SendOrder1390(const engine::CEvn_Event &event);

    /* 0x4AA5F0 (thiscall, no stack argument; ret): stores the vtable, releases the owned blocks, then stores the final
     * vtable 0x5D7608 and frees the block at +4. */
    void DtorBody();

    /* 0x59B8B0 (thiscall, no stack argument; ret): empties the circular list at q+0x10 (node: next at +0, prev at +4;
     * count at q+0x14), frees the block at q+4, then frees the sentinel. The owner class of this object (the one at +8) is
     * not named yet. */
    static void ClearQueue(void *q);

    /* 0x4A99D0 (vtable slot 0 of 0x5D75FC; thiscall, one stack argument; ret 4): runs DtorBody, then frees the object
     * (operator delete at 0x5AFEF6) when bit 0 of flags is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);
    /* 0x4AA680 (thiscall, no stack argument; ret): stores 84 dwords into the block at +4 (vtable pointers of the parts
     * of the block, each at its offset), in the order of the disassembly. */
    void SetBlockVtables();
    /* 0x4A97E0 (thiscall, no stack argument; ret 0; returns this): the constructor. It makes the handler block (0x5DC bytes, at +4),
       stores the vtables (0x5D7608 while the block is made, then 0x5D75FC), clears the boxIds vector (+0x54), the cursor marker
       record (0x794C20, 0xB8 dwords), builds the handler table (SetBlockVtables), reserves selectedIds (0x80 words) and boxIds
       (0x100 words), then resets the event tables (0x4AA550). See CInputProcessor_Construct.cpp. */
    game::CInputProcessor *Construct();

    /* the selection held in selectedIds; Size() is 0 for a null or empty vector */
    bool HasSelection() const { return selectedIds.Size() != 0; }
    uint16_t FirstSelectedId() const { return *selectedIds.first; }

    /* The layout (0x80 bytes). The names come from the methods that read and write each field. */
    const void *vtable;            /* +0x00: 0x5D75FC, then 0x5D7608 in the destructor */
    uint8_t    *handlers;          /* +0x04: the block of 84 handler pointers (SetBlockVtables; BuildEventList rows index it) */
    uint8_t    *stateMachine;      /* +0x08: the state list built by BuildEventList (state, next state, event type, handler) */
    uint32_t    field0C;           /* +0x0C: SelectAtPosition picks only while this is 0; no writer is rebuilt (meaning not known) */
    uint32_t    modeArgument;      /* +0x10: the lParam of the event that entered the mode; in the site scan the building kind
                                      given to the site search 0x427610 */
    int32_t     orderArgument;     /* +0x14: the wParam stored by SetOrderArgument, -1 for none; SendCastSpell sends its
                                      low word (a guess: the order's parameter) */
    int32_t     lastGroup;         /* +0x18: the unit group (1 to 10) that SelectGroup selected last */
    uint32_t    replacedIcon;      /* +0x1C: the icon under the cursor that UpdateSiteCursor overwrote; written back when the cursor moves */
    int32_t     scanPass;          /* +0x20: the pass of the building site scan (ScanBuildingSites); 4 or more = done */
    map::CellRectangle scanWindow; /* +0x24..+0x30: the cells of the screen the refresh of the site scan covers */
    uint8_t     boxFinishPending;  /* +0x34: RunUpdatePump then runs 0x4AEA20 (the box selection, keeping the selection) */
    uint8_t     pad35[3];
    uint32_t    boxPlayer;         /* +0x38: the player of the box selection */
    int32_t     boxMinX;           /* +0x3C: the box of the selection, in screen or cell units as the event gave them */
    int32_t     boxMinY;           /* +0x40 */
    int32_t     boxMaxX;           /* +0x44 */
    int32_t     boxMaxY;           /* +0x48 */
    uint32_t    boxObjectKey;      /* +0x4C: the object key (0x4A9710) the box selection collects; 0 = the best key of boxIds */
    SelectionMode selectionMode; /* +0x50 (0x794BE8): what the next click does; CLogic::UpdateCursor reads it */
    msvc6::Vector<uint16_t> boxIds;/* +0x54: the ids inside the box (first +0x58, last +0x5C, end +0x60); freed by DtorBody */
    uint32_t    boxMode;           /* +0x64: 0 new box, 1 add to the selection by key, 2 same key on the screen */
    uint8_t     field68;           /* +0x68: not read or written by the rebuilt code */
    uint8_t     infoDetailFlag;    /* +0x69: toggled by ToggleInfoDetail, passed to the info panel functions and CLogic (a guess) */
    uint8_t     boxActive;         /* +0x6A: a box is open; RunUpdatePump then runs the box selection 0x4AEA30 */
    uint8_t     pad6B[5];
    msvc6::Vector<uint16_t> selectedIds; /* +0x70: the selected object ids (0x794C08: first at +0x74, last at +0x78) */

    /* the object's globals that lie outside the 0x80 bytes (the fields of other static objects of the same unit) */
    static int32_t &ScanRow()          { static int32_t value{}; return value; } /* 0x794B8C: the cell row the site scan is at */
    static int32_t &ScanRepeatCounter(){ static int32_t value{}; return value; } /* 0x794B90: counts the pump calls in the scan's repeat mode */
    static uint8_t &ScanDone()         { static uint8_t value{}; return value; } /* 0x794C18: set when the first scan finished */
    static uint8_t &CursorMarkerShown(){ return reinterpret_cast<uint8_t *>(CursorMarker())[0x794EFC - 0x794C20]; } /* inside the marker record */
    static uint8_t &ScanRowPending()   { static uint8_t value{}; return value; } /* 0x794F00: the next scan call starts a row */
    static uint32_t &BoxAllIterations(){ static uint32_t value{}; return value; } /* 0x794F04: wide search of SelectSameKindAround */
    static uint32_t &BoxSector()       { static uint32_t value{}; return value; } /* 0x794F08: the sector SelectSameKindAround collects in */
    static int32_t &CursorCellX()      { static int32_t value{}; return value; } /* 0x794F0C: the cell UpdateSiteCursor last drew */
    static int32_t &CursorCellY()      { static int32_t value{}; return value; } /* 0x794F10 */
    /* the gfx marker record of the cursor cell (flag, x, y) at 0x794C20 */
    static int32_t *CursorMarker()     { static int32_t marker[0xB8]{}; return marker; } /* 0xB8 dwords: the constructor clears them all */
};

static_assert(sizeof(CInputProcessor) == 0x80, "CInputProcessor size (the last member ends at 0x80)");
static_assert(offsetof(CInputProcessor, handlers) == 0x04, "handlers");
static_assert(offsetof(CInputProcessor, stateMachine) == 0x08, "stateMachine");
static_assert(offsetof(CInputProcessor, modeArgument) == 0x10, "modeArgument");
static_assert(offsetof(CInputProcessor, orderArgument) == 0x14, "orderArgument");
static_assert(offsetof(CInputProcessor, lastGroup) == 0x18, "lastGroup");
static_assert(offsetof(CInputProcessor, replacedIcon) == 0x1C, "replacedIcon");
static_assert(offsetof(CInputProcessor, scanPass) == 0x20, "scanPass");
static_assert(offsetof(CInputProcessor, scanWindow) == 0x24, "scanWindow");
static_assert(offsetof(CInputProcessor, boxFinishPending) == 0x34, "boxFinishPending");
static_assert(offsetof(CInputProcessor, boxPlayer) == 0x38, "boxPlayer");
static_assert(offsetof(CInputProcessor, boxMinX) == 0x3C, "boxMinX");
static_assert(offsetof(CInputProcessor, boxMaxY) == 0x48, "boxMaxY");
static_assert(offsetof(CInputProcessor, boxObjectKey) == 0x4C, "boxObjectKey");
static_assert(offsetof(CInputProcessor, selectionMode) == 0x50, "selectionMode");
static_assert(offsetof(CInputProcessor, boxIds) == 0x54, "boxIds");
static_assert(offsetof(CInputProcessor, boxMode) == 0x64, "boxMode");
static_assert(offsetof(CInputProcessor, infoDetailFlag) == 0x69, "infoDetailFlag");
static_assert(offsetof(CInputProcessor, boxActive) == 0x6A, "boxActive");
static_assert(offsetof(CInputProcessor, selectedIds) == 0x70, "selectedIds");

}

/* 0x4A99D0 (vtable slot 0 of 0x5D75FC; thiscall, one stack argument; ret 4): runs DtorBody, then frees the object
 * (operator delete at 0x5AFEF6) when bit 0 of flags is set. Returns this. */
void *CC_THISCALL S4R_CInputProcessor_DeletingDestructor(game::CInputProcessor *self, uint8_t flags);
void CC_THISCALL S4R_CInputProcessor_DtorBody(game::CInputProcessor *self);                       /* 0x4AA5F0 */
void CC_THISCALL S4R_CInputProcessor_SetBlockVtables(game::CInputProcessor *self);                /* 0x4AA680 */
game::CInputProcessor *CC_THISCALL S4R_CInputProcessor_Construct(game::CInputProcessor *self);    /* 0x4A97E0 (ret 0; returns self) */
void CC_THISCALL S4R_CInputProcessor_RemoveId(game::CInputProcessor *self, int id);               /* 0x4AF230 */
uint32_t CC_THISCALL S4R_CInputProcessor_AddId(game::CInputProcessor *self, int id);              /* 0x4AF1B0 (ret 4; eax = flags or id) */
void CC_THISCALL S4R_CInputProcessor_ClearIds(game::CInputProcessor *self);                    /* 0x4B0240 */
bool CC_THISCALL S4R_CInputProcessor_SelectKindInSector(game::CInputProcessor *self, int kind, uint32_t sector); /* 0x4AD540 */
void CC_THISCALL S4R_CInputProcessor_UpdateSiteScan(game::CInputProcessor *self); /* 0x4AF680 */
void CC_THISCALL S4R_CInputProcessor_ResetSelectionDisplay(game::CInputProcessor *self); /* 0x4AF420 */
void CC_THISCALL S4R_CInputProcessor_EmptySelection(game::CInputProcessor *self); /* 0x4AF560 */
bool CC_THISCALL S4R_CInputProcessor_NotifySelectionReset(game::CInputProcessor *self, int unused); /* 0x4AF340 */
void CC_THISCALL S4R_CInputProcessor_ResetAndNotify(game::CInputProcessor *self);            /* 0x4AF5F0 */
void CC_THISCALL S4R_CInputProcessor_ClearSelectionIfAny(game::CInputProcessor *self);     /* 0x4B02F0 */
bool CC_THISCALL S4R_CInputProcessor_ClearIdsAndNotify(game::CInputProcessor *self, int unused); /* 0x4AF300 */
bool CC_CDECL S4R_CInputProcessor_RecordKindIsSeven(uint32_t index); /* 0x4262C0 */
void CC_CDECL S4R_CInputProcessor_ClampToRange(int *value, int lo, int hi); /* 0x4AFE70 */
bool CC_THISCALL S4R_CInputProcessor_EmptySelectionReturnFalse(game::CInputProcessor *self, int unused); /* 0x4AF330 */
bool CC_THISCALL S4R_CInputProcessor_BeginCameraTargetMode(game::CInputProcessor *self, int unused);       /* 0x4B0760 */
bool CC_THISCALL S4R_CInputProcessor_SetOrderArgument(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4ACB10 */
bool CC_THISCALL S4R_CInputProcessor_ReturnTrue(game::CInputProcessor *self, int unused);  /* 0x4AAA70 */
bool CC_THISCALL S4R_CInputProcessor_ReturnFalse140(game::CInputProcessor *self, int unused); /* 0x4AE1C0 */
bool CC_THISCALL S4R_CInputProcessor_ReturnFalse124(game::CInputProcessor *self, int unused); /* 0x4AE250 */
bool CC_THISCALL S4R_CInputProcessor_ClearSelectionRefresh(game::CInputProcessor *self, int unused);       /* 0x4AD050 */
bool CC_THISCALL S4R_CInputProcessor_ToggleInfoDetail(game::CInputProcessor *self, int unused);         /* 0x4AF2E0 */
bool CC_THISCALL S4R_CInputProcessor_BeginMoveWithModifier8Mode(game::CInputProcessor *self, int unused); /* 0x4AE1D0 */
bool CC_THISCALL S4R_CInputProcessor_SendOrder13A7(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AC030 */
bool CC_THISCALL S4R_CInputProcessor_SendOrder13A8(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AC0E0 */
bool CC_THISCALL S4R_CInputProcessor_SendSwitchBuildingStatus(game::CInputProcessor *self, int unused);            /* 0x4ABDA0 */
bool CC_THISCALL S4R_CInputProcessor_SendWorkshopOrder(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AB670 */
bool CC_THISCALL S4R_CInputProcessor_SendStorageAcceptance(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AB730 */
bool CC_THISCALL S4R_CInputProcessor_BeginTradeDestinationMode(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AC1A0 */
bool CC_THISCALL S4R_CInputProcessor_SetRecordStatistics(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AAC70 */
bool CC_THISCALL S4R_CInputProcessor_CallFirstSelectedObject(game::CInputProcessor *self, int unused);            /* 0x4ABCA0 */
bool CC_THISCALL S4R_CInputProcessor_SetLogicCallback(game::CInputProcessor *self, const engine::CEvn_Event *source);        /* 0x4AB2F0 */
bool CC_THISCALL S4R_CInputProcessor_RegisterSettlerStatisticInfo(game::CInputProcessor *self, int unused);   /* 0x4AB460 */
bool CC_THISCALL S4R_CInputProcessor_RegisterFreeCarrierInfo(game::CInputProcessor *self, int unused);      /* 0x4AB4A0 */
bool CC_THISCALL S4R_CInputProcessor_RegisterSettlerProductionInfo(game::CInputProcessor *self, int unused); /* 0x4AB4E0 */
bool CC_THISCALL S4R_CInputProcessor_SendEvent278(game::CInputProcessor *self, int unused);                      /* 0x4AB520 */
bool CC_THISCALL S4R_CInputProcessor_RegisterGoodsStatisticInfo(game::CInputProcessor *self, int unused);               /* 0x4AB5A0 */
bool CC_THISCALL S4R_CInputProcessor_RegisterGoodDistributionInfo(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AB5E0 */
bool CC_THISCALL S4R_CInputProcessor_RegisterGroupInfo(game::CInputProcessor *self, int unused);            /* 0x4ACCB0 */
bool CC_THISCALL S4R_CInputProcessor_RegisterMagicSpellInfo(game::CInputProcessor *self, int unused);       /* 0x4ACCE0 */
bool CC_THISCALL S4R_CInputProcessor_RegisterAddSoldierInfo(game::CInputProcessor *self, int unused); /* 0x4ACD20 */
bool CC_THISCALL S4R_CInputProcessor_RegisterAddToolInfo(game::CInputProcessor *self, int unused); /* 0x4ACD70 */
bool CC_THISCALL S4R_CInputProcessor_RegisterWeaponInfo(game::CInputProcessor *self, int unused); /* 0x4ACDC0 */
bool CC_THISCALL S4R_CInputProcessor_RegisterPortGoodsOutInfo(game::CInputProcessor *self, int unused); /* 0x4ACE10 */
bool CC_THISCALL S4R_CInputProcessor_RegisterPortGoodsTradeInfo(game::CInputProcessor *self, int unused); /* 0x4ACE60 */
bool CC_THISCALL S4R_CInputProcessor_RegisterStorageInfo(game::CInputProcessor *self, int unused); /* 0x4ACEB0 */
bool CC_THISCALL S4R_CInputProcessor_RegisterEyeCatcherInfo(game::CInputProcessor *self, int unused); /* 0x4ACF00 */
bool CC_THISCALL S4R_CInputProcessor_RegisterAddVehicleInfo(game::CInputProcessor *self, int unused); /* 0x4AD000 */
bool CC_THISCALL S4R_CInputProcessor_SendOrder13AA(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AB7F0 */
bool CC_THISCALL S4R_CInputProcessor_SendOrder13AB(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AB8A0 */
bool CC_THISCALL S4R_CInputProcessor_SendProduceOrder(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AB950 */
bool CC_THISCALL S4R_CInputProcessor_SendRecruitSpecialist(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4ABA10 */
bool CC_THISCALL S4R_CInputProcessor_SendTradeAmount(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AC3D0 */
bool CC_THISCALL S4R_CInputProcessor_RegisterEconomyGameInfo(game::CInputProcessor *self, int unused);      /* 0x4AACA0 */
bool CC_THISCALL S4R_CInputProcessor_InternalErrorReturnFalse(game::CInputProcessor *self, const void *unused); /* 0x4AAC60 */
bool CC_THISCALL S4R_CInputProcessor_CenterViewOnBuilding(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AB240 */
bool CC_THISCALL S4R_CInputProcessor_RegisterTransportPriorityInfo(game::CInputProcessor *self, int unused);           /* 0x4AB630 */
bool CC_THISCALL S4R_CInputProcessor_SendCancelWorkshopVehicle(game::CInputProcessor *self, int unused); /* 0x4B0670 */
bool CC_THISCALL S4R_CInputProcessor_SendOrder13BA(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AC600 */
bool CC_THISCALL S4R_CInputProcessor_RemoveSelectedByHealth(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AE430 */
bool CC_THISCALL S4R_CInputProcessor_SendOrder1394OrEmpty(game::CInputProcessor *self, int unused);  /* 0x4AE540 */
bool CC_THISCALL S4R_CInputProcessor_SendOrder1395OrClear(game::CInputProcessor *self, int unused); /* 0x4AE620 */
bool CC_THISCALL S4R_CInputProcessor_SendOrder1393AndEmpty(game::CInputProcessor *self, int unused); /* 0x4AE710 */
bool CC_THISCALL S4R_CInputProcessor_SendOrder1391ForEach(game::CInputProcessor *self, int unused);        /* 0x4AE7E0 */
bool CC_THISCALL S4R_CInputProcessor_SendOrder1392ForEach(game::CInputProcessor *self, int unused);        /* 0x4AE900 */
bool CC_THISCALL S4R_CInputProcessor_SendDestroyVehicles(game::CInputProcessor *self, int unused); /* 0x4B0560 */
bool CC_THISCALL S4R_CInputProcessor_CenterViewOnSelection(game::CInputProcessor *self, int unused); /* 0x4ADC30 */
bool CC_THISCALL S4R_CInputProcessor_SendOrder138C(game::CInputProcessor *self, int unused);            /* 0x4ABE50 */
bool CC_THISCALL S4R_CInputProcessor_SendEvent260AndRegister(game::CInputProcessor *self, int unused); /* 0x4AE370 */
bool CC_THISCALL S4R_CInputProcessor_SendPlaceBuilding(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4ABBA0 */
uint32_t CC_CDECL S4R_CInputProcessor_FindOwnEcoSectorAtCursor(void);                                         /* 0x4AD3C0 */
bool CC_THISCALL S4R_CInputProcessor_SendTransportPriority(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AD070 */
bool CC_THISCALL S4R_CInputProcessor_SendOrder13A3AtCursor(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AD470 */
void CC_THISCALL S4R_CInputProcessor_DispatchSelectedKind(game::CInputProcessor *self); /* 0x4B0320 */
bool CC_THISCALL S4R_CInputProcessor_SendOrder138AOrDispatch(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4ABCC0 */
bool CC_THISCALL S4R_CInputProcessor_EnterBuildingPlacement(game::CInputProcessor *self, const engine::CEvn_Event *source);          /* 0x4AB330 */
bool CC_THISCALL S4R_CInputProcessor_SendDismissSpecialists(game::CInputProcessor *self, int unused); /* 0x4AE260 */
bool CC_THISCALL S4R_CInputProcessor_SendOrder13AFAtCursor(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4ABAD0 */
bool CC_THISCALL S4R_CInputProcessor_ApplySelectionAction(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AD640 */
bool CC_THISCALL S4R_CInputProcessor_SendMoveOrder(game::CInputProcessor *self, engine::CEvn_Event *source); /* 0x4AE010 */
bool CC_THISCALL S4R_CInputProcessor_SendMoveOrderMode8(game::CInputProcessor *self, engine::CEvn_Event *source);  /* 0x4AE1F0 */
bool CC_THISCALL S4R_CInputProcessor_SendMoveOrderWithoutPosition(game::CInputProcessor *self, engine::CEvn_Event *source); /* 0x4AE230 */
bool CC_THISCALL S4R_CInputProcessor_SendCastSpell(game::CInputProcessor *self, engine::CEvn_Event *source); /* 0x4ACB20 */
bool CC_THISCALL S4R_CInputProcessor_SelectNextVehicle(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AAD50 */
bool CC_THISCALL S4R_CInputProcessor_SelectNextBuilding(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AAF40 */
bool CC_THISCALL S4R_CInputProcessor_SelectNextBuildingOrder_B0C0(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AB0C0 */
void CC_STDCALL S4R_CInputProcessor_RemoveAndKill46C350(uint32_t objectId);                              /* 0x46C350 (ret 4) */
void CC_STDCALL S4R_CInputProcessor_MarkWorkingAreaCells(uint32_t objectId);                                    /* 0x426370 */
bool CC_THISCALL S4R_CInputProcessor_ShowWorkingArea(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AACD0 */
bool CC_STDCALL S4R_CInputProcessor_FindWorkingAreaCell(uint32_t objectId, int32_t *x, int32_t *y);       /* 0x4265F0 */
bool CC_THISCALL S4R_CInputProcessor_SendWorkingArea(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4ABF00 */
bool CC_THISCALL S4R_CInputProcessor_SendTradeDestination(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AC1E0 */
bool CC_THISCALL S4R_CInputProcessor_BeginBoxSelection(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AC9C0 */
bool CC_THISCALL S4R_CInputProcessor_PickTileObjects(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4B0770 */
bool CC_THISCALL S4R_CInputProcessor_SelectAtPosition(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AC900 */
bool CC_THISCALL S4R_CInputProcessor_SelectPickedObject(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AC6D0 */
bool CC_THISCALL S4R_CInputProcessor_SelectGroup(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4ADD40 */
bool CC_THISCALL S4R_CInputProcessor_SendSupplyPriorities(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AD160 */
bool CC_THISCALL S4R_CInputProcessor_SendStoreGroup(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4ADB00 */
void CC_THISCALL S4R_CInputProcessor_FinishBoxSelection(game::CInputProcessor *self); /* 0x4AEA20 */
void CC_THISCALL S4R_CInputProcessor_ApplyBoxSelection(game::CInputProcessor *self); /* 0x4AEA30 */
void CC_THISCALL S4R_CInputProcessor_RunUpdatePump(game::CInputProcessor *self); /* 0x4AAA80 */
bool CC_THISCALL S4R_CInputProcessor_ScanBuildingSites(game::CInputProcessor *self, uint32_t player, uint32_t pos, uint32_t flag); /* 0x4AFE90 */
void CC_THISCALL S4R_CInputProcessor_UpdateSiteCursor(game::CInputProcessor *self); /* 0x4AF740 */
void CC_THISCALL S4R_CInputProcessor_SelectSameKindAround(game::CInputProcessor *self, int32_t x, int32_t y); /* 0x4AEFD0 */
uint32_t CC_THISCALL S4R_CInputProcessor_PickObjectIdAt(game::CInputProcessor *self, int32_t x, int32_t y); /* 0x4AED70 */
uint32_t CC_STDCALL S4R_CInputProcessor_FindCandidateAt(void *candidates, int32_t x, int32_t y); /* 0x4AEBE0 */
int32_t CC_CDECL S4R_CInputProcessor_RestSign(int32_t value); /* 0x4AD140 */
uint32_t CC_CDECL S4R_CInputProcessor_FirstSelectedValue(); /* 0x4B0730 */
uint8_t CC_CDECL S4R_CInputProcessor_AnySelectedFlag1();     /* 0x4BC580 (cdecl, no arguments; ret 0) */
int32_t CC_CDECL S4R_CInputProcessor_SelectedFlag8Word();    /* 0x4BC620 (cdecl, no arguments; ret 0) */
uint8_t *CC_THISCALL S4R_SparseMap_InsertNode(uint8_t *map, int32_t x, uint32_t row, const uint8_t *value); /* 0x4B0940 */
void CC_THISCALL S4R_CStateGame_FetchEvent(void *state, uint8_t *out); /* 0x4AABD0 */
void CC_THISCALL S4R_ListAppend(void *list, uint32_t type, uint32_t out); /* 0x59B920 */
int32_t CC_THISCALL S4R_ListLookup(void *list, int32_t key); /* 0x59B9F0 */
void CC_THISCALL S4R_ListInsert(void *list, uint32_t tag, uint32_t payload, int32_t key, uint32_t index); /* 0x59BA60 */
uint32_t CC_THISCALL S4R_ListDispatch(void *list, uint32_t type, uint32_t out); /* 0x59BAB0 */
void CC_THISCALL S4R_CInputProcessor_BuildEventList(game::CInputProcessor *self); /* 0x4A99F0 */
uint8_t *CC_THISCALL S4R_ListConstruct(void *list, uint8_t *owner, uint32_t n, uint32_t tag); /* 0x59B810 */
void CC_THISCALL S4R_ListClear(void *list); /* 0x59B8B0 */
void CC_CDECL S4R_CInputProcessor_ReleaseSelectionIds(void); /* 0x4A96D0 (cdecl, no argument; atexit; flag 0x794B88 bit 0) */
int32_t CC_THISCALL S4R_ListFindFree(void *list, uint32_t tag, int32_t key); /* 0x59B990 */
void CC_THISCALL S4R_ListForward(void *list, uint32_t first, uint32_t second); /* 0x59BB90 */
uint32_t CC_CDECL S4R_CInputProcessor_ObjectValue(const uint8_t *obj); /* 0x4A9790 */
uint32_t CC_CDECL S4R_CInputProcessor_ObjectValueOfId(int32_t id); /* 0x4A97C0 */
void CC_CDECL S4R_CInputProcessor_ForwardFixed4749F0(uint32_t first, uint32_t second, uint32_t third); /* 0x475090 */
void CC_CDECL S4R_CInputProcessor_ForwardFixed474B50(uint32_t first, uint32_t second, uint32_t third); /* 0x4750B0 */
uint32_t CC_CDECL S4R_CInputProcessor_ForwardConstant443A40(uint32_t first, uint32_t second, uint32_t id); /* 0x426AB0 */
uint32_t CC_THISCALL S4R_FlagOr1C24(uint8_t *self); /* 0x4B2080 */
uint32_t CC_STDCALL S4R_TableFlagOr1C24(uint32_t index); /* 0x4B16D0 */
uint32_t CC_CDECL S4R_CInputProcessor_InfoValue(uint32_t first, uint32_t second, uint32_t selector); /* 0x4A9710 */
uint32_t CC_THISCALL S4R_NodeLookup4B1BF0(uint8_t *container, uint8_t *obj); /* 0x4B1BF0 */
uint32_t CC_THISCALL S4R_Vector8InsertN(uint8_t *vec, uint8_t *pos, uint32_t count, const uint8_t *value); /* 0x4B2370 */
uint8_t *CC_THISCALL S4R_CollectFlagged4B1F20(uint8_t *self, uint8_t *out, uint32_t kind); /* 0x4B1F20 */
uint8_t *CC_THISCALL S4R_CollectTagged4B1DC0(uint8_t *self, uint8_t *out, uint32_t kind); /* 0x4B1DC0 */
void CC_THISCALL S4R_RemoveNodeByKey4B1AE0(uint8_t *self, uint8_t *obj); /* 0x4B1AE0 */
void CC_STDCALL S4R_RemoveFromTable4B1720(uint8_t *obj); /* 0x4B1720 */
uint32_t CC_THISCALL S4R_SlotWord4B1BC0(uint8_t *container, uint8_t *obj, uint32_t index); /* 0x4B1BC0 */
void CC_THISCALL S4R_SetSlotPair4B1B90(uint8_t *container, uint8_t *obj, uint32_t index, uint32_t value); /* 0x4B1B90 */
uint32_t CC_STDCALL S4R_ForwardSlotWord4B17C0(uint32_t index, uint8_t *obj, uint32_t flag); /* 0x4B17C0 */
uint8_t *CC_STDCALL S4R_NewListNode4B2130(uint8_t *first, uint8_t *second); /* 0x4B2130 */
uint32_t CC_THISCALL S4R_CopyDwordsToVector4B20F0(uint8_t *vec, uint32_t *dest, const uint32_t *src); /* 0x4B20F0 */
void CC_CDECL S4R_CopyBlock4B25C0(uint32_t *dst, const uint32_t *src); /* 0x4B25C0 */
void CC_STDCALL S4R_SetSlotPairByTable4B1750(uint32_t index, uint8_t *obj, uint32_t slotIndex, uint32_t value); /* 0x4B1750 */
void CC_STDCALL S4R_CycleSlotPair4B1780(uint32_t index, uint8_t *obj, uint32_t flag); /* 0x4B1780 */
uint32_t CC_THISCALL S4R_VectorDwordInsertN(uint8_t *vec, uint8_t *pos, uint32_t count, const uint8_t *value); /* 0x4B2160 */
void CC_CDECL S4R_InitTables4B0AA0(uint8_t flag); /* 0x4B0AA0 */
void CC_CDECL S4R_ReleaseTables4B0AD0(void); /* 0x4B0AD0 */
uint32_t CC_THISCALL S4R_LinkBlockNode4B19E0(uint8_t *self, uint8_t *src); /* 0x4B19E0 */
uint32_t CC_STDCALL S4R_CompareObjectsGrid4B17F0(uint32_t id1, uint32_t id2); /* 0x4B17F0 */
uint32_t CC_STDCALL S4R_FindMatchedId4B0CF0(uint8_t *outerContainer, uint8_t *scanContainer, uint8_t *tagObject); /* 0x4B0CF0 */
void CC_THISCALL S4R_ResetEventTables4AA550(uint8_t *self); /* 0x4AA550 */
void CC_CDECL S4R_InitTables4B1190(void); /* 0x4B1190 */
void CC_CDECL S4R_ClearTables4B12F0(void); /* 0x4B12F0 */
bool CC_THISCALL S4R_CInputProcessor_TileWindowStep4AFB20(game::CInputProcessor *self, uint32_t player, uint32_t pos, uint32_t flag); /* 0x4AFB20 */
uint32_t CC_THISCALL S4R_CountZeroSlotEntries441CD0(void *self); /* 0x441CD0 */
uint32_t CC_THISCALL S4R_SumMatchedSlots43DEE0(void *self, int32_t index); /* 0x43DEE0 */
uint32_t CC_THISCALL S4R_VectorCount420470(void *self); /* 0x420470 */
uint32_t CC_STDCALL S4R_CallSiteKind427DD0(int32_t x, int32_t row, int32_t player, int32_t kind); /* 0x427DD0 */
bool CC_STDCALL S4R_RowMaskConflict523020(int32_t x, int32_t y, uint32_t count, const uint32_t *rows, uint32_t mask); /* 0x523020 */
int32_t CC_STDCALL S4R_SiteSearch428440(int32_t x, int32_t y, int32_t player, int32_t kind, int32_t state); /* 0x428440 */
/* the result word of the site search (0x428440 writes it; 0x427DD0 and the search at 0x5x reads it). Guess: the name is from the use. */
inline uint32_t &SiteSearchResultWord() { return *reinterpret_cast<uint32_t *>(0x006E4F7Cu); }
uint8_t *CC_THISCALL S4R_CollectByKey4B1C50(uint8_t *container, uint8_t *out, uint8_t *obj); /* 0x4B1C50 */
uint8_t *CC_STDCALL S4R_CollectByTable4B0CB0(uint8_t *out, uint8_t *obj); /* 0x4B0CB0 */
bool CC_STDCALL S4R_MatchTradeSlots4B0F70(uint32_t firstTableId, uint32_t secondTableId); /* 0x4B0F70 (stdcall, ret 8) */
bool CC_STDCALL S4R_MatchTradeSlotsIndex4B1060(uint32_t firstTableId, uint32_t secondTableId, uint32_t index); /* 0x4B1060 (stdcall, ret 0xC) */
void CC_THISCALL S4R_TradeListSetOwner4B16F0(uint8_t *list, uint8_t *building); /* 0x4B16F0 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_ScanFlagged4B1920(uint8_t *self, uint32_t key, uint32_t flag); /* 0x4B1920 */
uint32_t CC_THISCALL S4R_ScanFlagged4B1980(uint8_t *self, uint8_t *out, uint32_t key, uint32_t flag); /* 0x4B1980 */
uint32_t CC_CDECL S4R_FindOwnedObjectAtCursor458000(void); /* 0x458000 */
/* 0x426710 (cdecl, the record, an event flag and a selection flag byte; ret 0; returns eax): the logic record command. Stores the selection flag
   at +9 and the cursor index (0x4A1D00, or -1); fills ten 16-byte entries (kind at +0xC+16i, two dwords at +0x10 and +0x14, three bytes at
   +0x18..+0x1A) from the player's tables; sets +4 to 0x1C and sends event 0x25A (or 0x25C with the event flag). SEH frame not reproduced. */
uint32_t CC_CDECL S4R_LogicRecordCommand426710(void *record, uint32_t eventFlag, uint32_t selectFlag);
/* 0x426990 (cdecl, the record and a flag byte; ret 0; returns eax): the sibling of 0x426710. Twelve 16-byte entries at record+0xC (kind at
   entry-4; a zero kind leaves the entry alone; two dwords at +0 and +4 from the getters 0x4261D0; three bytes at +8..+0xA from the table 0x68CFB0),
   then +4 = 0x1B and event 0x25E (flag set) or 0x25F. SEH frame not reproduced. */
uint32_t CC_CDECL S4R_LogicRecordCommand426990(void *record, uint32_t flag);
/* 0x4A19B0 (cdecl, two arguments: the record, the flag; ret 0): the cursor object gets the record (0x49CCB0 when the cursor lookup 0x4A1E10 has an object,
   else the record byte +8 is 0); +4 = 0x21; event 0x25C when the flag is set, else 0x25A, with the record as lParam. The SEH frame is not reproduced. */
void CC_CDECL S4R_CursorRecord4A19B0(void *record, uint32_t flag);
/* 0x4A18C0 (cdecl, one argument: the record; ret 0): +4 = 0x22 and +0xC = the player race (PlayerTable 0x7D19B4). The cursor object
   (0x4A1E10) gets the record through 0x49CC40 when its owner is the player and its id differs from +0x40; else +8 = 0. The id of
   the cursor object (or -1) goes to +0x40, and event 0x25C goes to the engine with the record. The SEH frame is not reproduced. */
void CC_CDECL S4R_CursorRecord4A18C0(void *record);
/* 0x4A1D00 (cdecl, no arguments; returns the cursor index or 0): 0x4CA970 (this = [0xA32A04]) gives the cursor cell (x, y); when both are below the
   map width (0x6829A8), the neighbours (signed bytes of 0x66E6EC + 4i, i = 0..count at 0x66E5FA) are scanned: the first whose cell
   owner (0x9040F8 + 20 * cell, low nibble) is the player and whose object (0x681DFC) has a nonzero high word at 0x9040FC + 20 * id returns that word. The SEH frame is not reproduced. */
uint32_t CC_CDECL S4R_CursorIndex4A1D00(void);
/* 0x4A1E10 (cdecl, no arguments; returns eax = the object of the cursor index, or null): the index from 0x4A1D00; when it is greater than zero
   (signed) the dword at 0x7798A4 + 4 * index, else 0. No SEH frame, no stack arguments. Callers read eax as the object pointer. */
void *CC_CDECL S4R_CursorObject4A1E10(void);
/* 0x4CA970 (thiscall on self, two pointer arguments (x, y); ret 8): the view position of self (+0x34 x, +0x38 y) in cells: x = (+0x34) / (+0x3C >> 16),
   y = (+0x38) / (+0x3C >> 17); then x += (y - (y < 0 ? -1 : 0)) >> 1. The SEH frame is not reproduced; the object is not named yet. */
void CC_THISCALL S4R_CursorCell4CA970(void *self, int32_t *outX, int32_t *outY);
/* 0x46C500 (cdecl, two arguments: the record, the event flag; ret 0; registered with the object 0x794058): clears the record's 32 bytes,
   sets +8 = 4, +0x10 = 1, +0x18 = 2, and counts the selected objects by their kind word (+0xC): kind 1 into +0x14, kind 2 into +0x1C,
   kind 4 into +0xC. Then +4 = 0x14 and event 0x25C (flag set) or 0x25A goes to the engine with the record as lParam. The SEH frame is not reproduced. */
void CC_CDECL S4R_SelectionCounts46C500(void *record, uint32_t eventFlag);
bool CC_THISCALL S4R_CInputProcessor_SendOrder138F(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AC490 */
bool CC_THISCALL S4R_CInputProcessor_SendOrder1390(game::CInputProcessor *self, const engine::CEvn_Event *source); /* 0x4AC550 */

#endif
