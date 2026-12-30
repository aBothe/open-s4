/* game/CEcoSector.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CECOSECTOR_HPP
#define S4R_CECOSECTOR_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/ecosector/EcoVector.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "msvc6_vector.h"
#include "game/ecosector/CGoodTransportPriority.hpp"
#include "game/ecosector/SectorKeyEntry.hpp"
#include "game/ecosector/supply/CBuildingSupplyPriority.hpp"
#include "game/info/CGoodDistributionInfo.hpp"
#include "game/info/CTransportpriorityInfo.hpp"

/* CEcoSector.cpp */

/* CEcoSector (RTTI, vtable 0x5D6BBC): one eco sector; the objects by id are at 0x7798A4. Only the
   members the rebuilt code uses are named. Settlers that belong to a sector hang in a doubly linked
   list per slot (slotHead[n] = first id), linked through the objects' +0x28 (previous id) and +0x2A (next id);
   the object's +0xC is its slot and bit 0x40 of its +0x14 marks it as listed. */
namespace game::simulation {
class CPile;
}

namespace game::ecosector {
class CEcoSector final : public game::persistence::CPersistence {
public:
    /* 0x4975A0 (thiscall, a byte: the owner, and a dword: the sector's index; ret 8): the constructor, see CEcoSector_Ctor.cpp */
    CEcoSector(uint8_t owner, uint32_t index);
    /* 0x498070 (thiscall, the stream; ret 4): the constructor from a saved record (versions 5 to 7), the mirror of
       Save. An unknown version throws. See CEcoSector_Load.cpp. */
    explicit CEcoSector(io::stream::TextReader &stream);
    /* 0x497EA0 (thiscall, no arguments; ret 0): the destructor, not a vtable slot, see CEcoSector_Dtor.cpp */
    ~CEcoSector();

    uint32_t StampValue() const override;          /* slot 0, 0x497d90 (ret 0): the class word of the registration (global 0x64fff8) */
    void Save(io::stream::TextWriter &stream) override;    /* slot 1, 0x499C30 (ret 4), see CEcoSector_Save.cpp */

    /* the global class word itself (0x64FFF8; start-up stores it, StampValue() reads it) */
    static uint32_t &ClassWordGlobal() { return reinterpret_cast<uint32_t &>(::game::persistence::PersistentClassIds::ecoSector); }
    /* the key table of KeyValueByte, KeyValueStep and ProcessKindFlags (a zero key ends a scan; 0x64FFE0 of the original) */
    static constexpr SectorKeyEntry kKeyValues[3] = {
        {3u, 0u},
        {2u, 1u},
        {0u, 4294967295u},
    };
    static const SectorKeyEntry *KeyValueTable() { return kKeyValues; }
    /* the key table of KeyedSectorByte and ProcessPendingKinds (five entries; 0x64FFB0 of the original) */
    static constexpr SectorKeyEntry kKeyedSectors[6] = {
        {48u, 0u},
        {49u, 1u},
        {47u, 2u},
        {46u, 3u},
        {50u, 4u},
        {0u, 4294967295u},
    };
    static const SectorKeyEntry *KeyedSectorTable() { return kKeyedSectors; }
    int  FirstId(int slot);              /* 0x49a7c0 */
    void Push(int slot, unsigned id);    /* 0x49a730: put object id at the front of the slot */
    /* 0x49A790 (thiscall, two arguments: the slot and the id; ret 8): Push(slot, id), then the word of the slot in the table at +0x24
       gets 1 more (AddToWord24(slot, 1)). The name is a guess from the one caller (CCarrierRole, the sector's count of a settler). */
    void PushCounted(int slot, unsigned id);
    void Remove(unsigned id);            /* 0x49a7e0: unlink object id from its slot */
    /* 0x49B4E0 (thiscall, two stack arguments: the owner and the id; ret 8): the index of the first 8-byte pair of ownerIdPairs whose first
       dword is owner and whose second is id; -1 when there is none. A vector whose byte size has no bit above 2 set (0 to 7 bytes)
       gives -1 at once, as does a null begin. */
    int32_t FindPairV1A8(uint32_t owner, uint32_t id);
    /* 0x49AD10 (thiscall, two stack arguments: the owner, the pile id; ret 8; returns true when a pair was removed). The index of the pair
       (owner, id) in ownerIdPairs comes from FindPairV1A8 (0x49B4E0). The last pair (8-byte items, count from the begin and end of
       ownerIdPairs) takes the index's place and the end moves back by one pair. The original's copy loop after that starts at the end and
       ends at once: it runs no step and is not reproduced. */
    uint8_t RemovePairV1A8(uint32_t owner, uint32_t id);
    /* 0x49B550 (thiscall, three stack arguments: owner, id, value; ret 0xC; returns eax): the index of the first 12-byte record of ownerIdValueRecords
       whose three dwords equal owner, id and value; -1 when there is none (also when ownerIdValueRecords holds no record). */
    int32_t FindTripleV1B8(uint32_t owner, uint32_t id, uint32_t value);
    /* 0x49B010 (thiscall, three stack arguments: owner, id, value; ret 0xC; returns al): the index of the triple comes from FindTripleV1B8
       (0x49B550). The last record takes the index's place and the end goes back by one record. */
    bool RemoveTripleV1B8(uint32_t owner, uint32_t id, uint32_t value);
    void AddStock(int kind, int amount); /* 0x49da10 (ret 8): the stock word of the kind (1 to 0x2A) plus the amount, not below 0 */
    /* 0x49DA50 (thiscall, two stack arguments: the kind and the amount; ret 8): AddStock for the word table at +0x302 (words302).
       Only the kinds 1 to 0x2A count; a sum below zero is stored as 0. */
    void AddToWords302(int kind, int amount);
    /* 0x49A860 (thiscall, one stack argument: the object id; ret 4): when the object of the id is a settler (kind 1), it leaves its
       slot (Remove) and the Word24 entry of its type loses one (AddToWord24(type, -1)). A missing or other object does nothing. */
    void RemoveSettlerFromSlot(unsigned id);
    /* 0x49D9B0 (thiscall, two stack arguments: the kind and the part; ret 8): 0 for a kind outside 1 to 0x2A; part 0 gives the stock
       word (+0x2AC), part 1 the word of +0x302, any other part the sum of the two (zero-extended words). */
    uint32_t KindWordSum(int kind, uint32_t part);
    /* 0x49A910 (thiscall, two arguments: the index and the amount; ret 8): the word of the index in the table at +0x24 (not a named
       field yet) gets the amount, clamped to 0..0xFFFF */
    void AddToWord24(int index, int amount);
    /* 0x49A900 (thiscall, one argument: the index, ret 4): the word of the index in the table at +0x24, zero-extended (the reader
       of AddToWord24; the table has no named field yet) */
    uint32_t Word24(int index);
    /* 0x49C2C0 (thiscall, one argument: the key, ret 4): scans the constant table at 0x64FFE0 (entries of key and value dwords;
       a zero key ends it) for the key; the value of the match is the slot index, and the result is the signed byte of the
       sector at +0x2A9 + slot, or 0 when the value is -1 (the terminator's value). Called by CEcoManager::Slot37. */
    int32_t KeyValueByte(uint32_t key);
    /* 0x49BF00 (thiscall, two stack arguments: the key and the value, ret 8): scans the table at 0x64FFB0 (8-byte entries, key then
       slot; a zero key ends it) for the key. A slot of -1 returns the last key read (the match, or 0). Otherwise the word
       at 0x72CDD8 + 4 * (67 * owner + the key) goes with the signed byte at +0x2A4 + slot and the value into the clamp 0x49BCF0
       (thiscall, three stack arguments, ret 0xC), whose result is stored as a byte at +0x2A4 + slot and returned. */
    int32_t KeyedSectorByte(uint32_t key, int32_t value);
    /* 0x49C310 (thiscall, two stack arguments: the key and the value, ret 8): the table at 0x64FFE0 is scanned for the key as in
       KeyValueByte; a slot of -1 returns the last key read. Otherwise the word of Word24(key) and the signed byte at +0x2A9 + slot
       go into the clamp 0x49BCF0 with the value; the result is stored as a byte at +0x2A9 + slot and returned. */
    int32_t KeyValueStep(uint32_t key, int32_t value);
    /* 0x49C370 (thiscall, two stack arguments: the mode and the value, ret 8): mode 1 moves the word at +0x20 by the value, kept
       between 5 and 0x3E7 and at most Word24(1) (the result is that Word24(1) value, or the mode when the word is clamped at an
       end); modes 2 and 3 return KeyValueStep(mode, value); any other mode returns the mode. */
    int32_t StepMode(int32_t mode, int32_t value);
    /* 0x49BCF0 (thiscall, three stack arguments: the word, the byte and the amount; ret 0xC; no use of this): the amount clamped
       into the byte's range. A zero amount gives 0, 100 gives 99; a positive amount gives byte + amount, below 100 (else 99); a
       negative one gives byte + amount while the word + byte + amount is not negative, else -word. Not hooked: the first five bytes
       split the test at 0x49BCF4. */
    static int32_t ClampStep(uint32_t word, int32_t byteValue, int32_t amount);
    /* 0x49BD40 (stdcall, five stack arguments: id, guard, x, y, param; ret 0x14; no use of this): id - 4 must be 0..0x1B
       (unsigned), else nothing happens. id 4 shows 0x995, id 8 0x139, id 18 0x996 (not when guard is 3), id 25 0x997,
       id 27 0x998, id 28 0x999, id 29 0x99A and id 31 0x99C (not when guard is 2), each through
       CTextMsgHandler::ShowMessageAt(text, param, x, y). The caller SendForBuilding (0x49B9B0) passes the building's id as id
       and its kind as guard, so the switch reads the building id (as the original does). The five-byte hook ends inside the add at 0x49BD44. */
    static void ShowEventMessage(int32_t id, int32_t guard, int32_t x, int32_t y, int32_t param);

    /* the priorities of the sector's goods (CEcoSector_Priority.cpp); the Get functions do nothing for a null record */
    void GetSupplyPriorities(info::CGoodDistributionInfo *record);      /* 0x49cc40 (ret 4): the buildings supplied with record->good */
    void SetSupplyPriorities(const info::CGoodDistributionInfo *record); /* 0x49cc70 (ret 4): the way back. No caller found */
    void ChangeSupplyPriority(game::GoodKind good, game::BuildingKind building, int8_t change); /* 0x49cc90 (ret 0xC) */
    void GetTransportPriorities(info::CTransportpriorityInfo *record);  /* 0x49ccb0 (ret 4) */
    void ChangeTransportPriority(game::GoodKind good, int change); /* 0x49cce0 (ret 8) */
    /* 0x56CBB0 (cdecl, no arguments; ret 0): refreshes the transport-priority buttons (GuiEngine2 dialog 0x19, 42 controls) from the
       button tables at 0x6618F4, 0x7944D4, 0x7944D8, 0x602CA4 and 0xA30DA0. The eax left at the ret is not reproduced (the callers are
       dispatch stubs that return it, see CEcoSector_Priority.cpp). */
    static void RefreshTransportButtons();
    /* 0x56CCA0 (cdecl, no arguments; ret 0): when the text manager exists (0xA32A3C), the first 34 words of the button index table
       (0xA30DA0) are set to -1 and the busy flag (0xA30D9C) is cleared. The table has 42 buttons: the rest keep their values (kept). */
    static void ResetTransportButtonIndices();
    /* 0x49E210 (thiscall on the wordArrayRecords vector itself, ecx = sector + 0x198, hence static; no arguments; ret 0): every 16-byte record of wordArrayRecords frees the pointer at its +4 (the free is called even
       for zero) and its words +4, +8 and +0xC are zeroed; then the array itself is freed and the three words of wordArrayRecords are zeroed. */
    static void ReleaseV198Entries(EcoVector &entries);
    /* the queue record of a kind in kindQueues (0x30 bytes each; no check) */
    msvc6::DequeRecord<uint16_t> &KindQueue(uint32_t kind)
    {
        return reinterpret_cast<msvc6::DequeRecord<uint16_t> *>(static_cast<uintptr_t>(kindQueues.begin))[kind];
    }
    /* 0x49AAA0 (thiscall, one stack argument: the record index; ret 4): the record of wordArrayRecords at index holds a word array (begin, end at +4 and
       +8, 2-byte words). Returns 0 when its begin is null or it holds fewer than two bytes; otherwise removes the last word from the array
       and returns it (zero-extended). The original's loop that shifts the words down never runs (its start equals its end), so it is not
       reproduced. */
    uint32_t PopV198Word(uint32_t index);
    void CleanUpBuildingNeed(uint32_t id); /* 0x49C8A0 (thiscall, one stack argument; ret 4): erases the first element equal to id from each of the 43 records */
    /* 0x49DAE0 (thiscall, no arguments; ret 0): called on every slot sector by CEcoSectorManager::CallEachSlot (0x4A1F30). Reads
       the words at +0x20, +0x22, +0x26, +0x28, +0x2A, +0x2D0 and +0x2EA first; when words26 - words22 - word20 is positive it calls
       KeyValueStep(3, a) and then KeyValueStep(2, b), with a and b the clamped deficits of words2A and words28 (see the .cpp). */
    void StepEachSlot();

    /* 0x49DA90 (thiscall, one stack argument: a byte; ret 4): true when Word24(1) (the word at +0x26) is above settlerSlotCount + word20,
       plus limitMargin when the argument is nonzero (the original returns it in al; the caller reads the low byte) */
    uint8_t ExceedsLimit(uint8_t withLimitMargin);
    /* 0x49A8A0 (thiscall, two stack arguments: the object id and the kind; ret 8): the id leaves its slot (Remove), the settler's
       role (CSettler::role) gets virtual slot 29 with the kind (its answer is not used), then settlerSlotCount goes up by one */
    void MoveToSlot(uint32_t id, int32_t kind);
    /* 0x49B9B0 (thiscall, two stack arguments: the building's id and the kind; ret 8; returns eax, the id of the object sent
       or 0): sends a settler for the building. Nothing happens for a kind with a nonzero class byte (table 0x72E0B4). The
       nearest flagged object of the kind's slot leaves it, takes the building's id and gets event 1. Without one, and while
       the sector has room (Word24(1) - settlerSlotCount above word20), the object comes from slot 1: with no required pile (the byte at
       +5 of the record at 0x72E148) it moves to the kind's slot (event 0x16); otherwise it first fetches from the pile of
       words130 (event 0x17), and without such a pile 0x49BD40 runs for the local player. The name is a guess. */
    uint32_t SendForBuilding(uint32_t buildingId, int32_t kind);

    /* 0x49BF80 (thiscall, no arguments; ret 0): one pass over the five kinds of the table at 0x64FFB0 with the flags at +0x2A4 (see the .cpp) */
    void ProcessPendingKinds();
    /* 0x49C3F0 (thiscall, no arguments; ret 0): two passes over the table at 0x64FFE0 (kind dword, then a slot dword; the flags are
       keyValueSectorBytes[i]). See SectorTables.cpp. The name is a guess. */
    void ProcessKindFlags();
    /* 0x49CD00 (thiscall, no arguments; ret 0): the per-entry helper of the table at +0x18 (SectorTables.cpp). It serves the
       queues of the kinds by their transport priority rank. The name is by its use (CEcoSector_ServeKindQueues.cpp). */
    void ServeKindQueues();
    /* 0x49A8D0 (thiscall, one stack argument: the object id; ret 4): the counterpart of MoveToSlot. The role of the object (+0x64) gets
       virtual slot 29 with 0 (the answer is dropped), then settlerSlotCount goes down by one when it is not zero. Does not unlink the id. */
    void LeaveSlot(uint32_t id);
    /* 0x49B870 (thiscall, three stack arguments: the slot, x and y; ret 0xC): the object of the slot's chain with flag 0x1000 that is
       nearest to (x, y) by game::map::HexDistance of the differences; returns its id, or 0 when none has the flag */
    int32_t NearestFlagged(int32_t slot, int32_t x, int32_t y);
    /* 0x49B8F0 (thiscall, two stack arguments: the object id and the kind; ret 8): the nearest flagged object of the kind's slot to
       the object's position leaves its slot, takes the id (GiveOwnIdTo) and gets event 1 through slot 20; returns its id, or 0 */
    uint32_t ClaimNearest(uint32_t objectId, int32_t kind);
    /* 0x49C5D0 (thiscall, two stack arguments: the object id and the plan's link index; ret 8; returns eax): the delivery of a garrison
       plan. The link word words130[linkIndex] goes to NearestPileInChain (0x41B630, stdcall) with the object's position; when that finds an
       object (id > 0), the nearest flagged object of the sector (NearestFlagged slot 1 from that object's position) leaves the sector
       (Remove), is added to the found object (CPile::AddEntry with 1 and 2), the object gets virtual slot 41 with the id, and the
       found object gets event 0xB through slot 20 (data0 1, data1 the found id, data2 the object id). Returns the nearest id, or -1
       when a step finds nothing. The original's SEH frame is not reproduced: its unwind action only destroys the local event. */
    int32_t DeliverNearest(uint32_t objectId, uint32_t linkIndex);

    /* 0x41B630 (stdcall, three stack arguments: the first pile id, x and y; ret 0xC; ecx unused; static). Walks the pile chain from the id
       (the next id is the word at +0x2A of each pile; 0 ends it). The first object must be a pile (kind 0x10), else the result is 0. A pile
       whose GetAmountByte differs from its byte +0x46 gets HexDistance(x - its x, y - its y), which its role's virtual slot 11 may change
       (it takes the distance by pointer). The smallest distance (unsigned, the first on ties) decides: its id is returned, else 0. The name
       is a guess. */
    static uint32_t NearestPileInChain(uint32_t id, int32_t x, int32_t y);

    /* the (owner, key) pairs of ownerKeyPairs (8 bytes each: the owner id, then the key); see CEcoSector_OwnerKeys.cpp */
    /* 0x49B5F0 (thiscall, two stack arguments: the owner and the key; ret 8; returns eax): the index of the first pair equal to both,
       or -1 when there is none (also when ownerKeyPairs holds less than one pair) */
    int32_t FindOwnerKeyEntry(uint32_t owner, uint32_t key);
    /* 0x49B2D0 (thiscall, two stack arguments: the owner and the key; ret 8; returns al): when FindOwnerKeyEntry finds the pair, the last
       pair of ownerKeyPairs is copied over it and the end of ownerKeyPairs goes back by one pair; true when it was found, else false */
    bool RemoveOwnerKeyEntry(uint32_t owner, uint32_t key);
    /* 0x49B0D0 (thiscall, two stack arguments: the owner and the key; ret 8; returns al): when FindOwnerKeyEntry finds no pair, the pair
       is appended to ownerKeyPairs (room in the storage: written at the end; else a new block of size + max(size, 1) pairs, the old pairs copied
       over) and true is returned; when the pair is found, nothing runs and false is returned. See CEcoSector_PairInsert.cpp. */
    bool AddOwnerKeyEntry(uint32_t owner, uint32_t key);
    /* 0x49AB10 (thiscall, two stack arguments: the owner and the id; ret 8; returns al): the same as AddOwnerKeyEntry on ownerIdPairs, with
       FindPairV1A8 (0x49B4E0) as the search. See CEcoSector_PairInsert.cpp. */
    bool AddPairV1A8(uint32_t owner, uint32_t id);
    /* 0x49ADA0 (thiscall, three stack arguments: the owner, the id and the value; ret 0xC; returns al): the 12-byte record
       (owner, id, value) is appended to ownerIdValueRecords unless FindTripleV1B8 finds one; true when it was appended. See CEcoSector_PairInsert.cpp. */
    bool AddTripleV1B8(uint32_t owner, uint32_t id, uint32_t value);

    /* 0x49D980 (thiscall, one argument: the pile; ret 4): does nothing for a null pile. Otherwise 0x49B360 (thiscall, one argument:
       the pile, not rebuilt) gives a value; when it is nonzero, ProduceEntry runs with the pile's id and that value.
       The name is a guess from the callers' comments ("the sector object's produce"). The eax left by the
       original is not read by any caller (each caller calls 0x470C70 after it or the result is dropped). */
    void ProducePile(game::simulation::CPile *pile);

    /* 0x49B780 (thiscall, two stack arguments: the pile's id and the target's id; ret 8; returns al as a bool): false when the two ids are equal or one of them is 0, or when NearestFlagged
       (slot 1, at the pile's position) finds no object. Otherwise the found object leaves its slot (Remove), gets the event 10 (data
       words 0, the pile id, the target id) through its virtual slot 20, the pile (CPile) gets AddEntry (the found id, 1, 2), and the
       target gets 0x41A950 (CPile::AddReserveEntry) with the found id; true. The name is a guess. */
    bool ProduceEntry(uint32_t pileId, uint32_t targetId);

    /* 0x49C6E0 (thiscall, two stack arguments: the object id and the kind; ret 8; eax is the new count of the queue): the id, as a word,
       is pushed to the back of the queue of the kind (the 43 EcoSectorQueue records of kindQueues, msvc6::DequeRecord<uint16_t>). The
       block and map growth is the original's (0x477DA0 and 0x4795A0 are called by address). Used by the building site and the
       trade and deliver piles (the sector object's deliver). The name is a guess. */
    uint32_t PushToKindQueue(uint32_t id, uint32_t kind);

    /* 0x49B360 (thiscall, one argument: the pile; ret 4; returns eax): walks the (owner, key) pairs of ownerKeyPairs in index order. A pair
       whose key is the pile's kind (virtual slot 15) gives its object's building role (BuildingRoleOf) and the role's slot 14 with
       the kind (0x43ADA0 when that is zero). The candidate's position is compared with the pile's by HexDistance; the nearest
       (first on ties) is kept as bestId, with the pair's owner as bestOwner. When bestId is nonzero and FindPairV1A8 finds
       (bestOwner, bestId), that pair is removed (RemovePairV1A8), the 0x49ADA0 call runs with (bestOwner, bestId, kind), and the
       role of bestOwner gets 0x43AD30 with (kind, bestId). Returns bestId (0 when no pair matched). */
    uint32_t FindForPile(game::simulation::CPile *pile);

    /* the byte writes of CEcoSector_ByteWrites.cpp (the clamp AddClampedByte is shared by the first three) */
    /* 0x49DBB0 (thiscall, two stack arguments: the key and the amount; ret 8): the key's slot comes from the table at 0x627FF8
       (8-byte entries, key then slot; a zero key ends it). Key 0x43 changes nothing but a zero amount, which clears bytes358.
       A key missing from the table gets the terminator's slot -1 and writes at +0x357 (bug of the original, kept). Otherwise the
       signed byte at +0x358 + slot takes the amount. */
    void AddToBytes358(uint32_t key, int32_t amount);
    /* 0x49DC50 (thiscall, two stack arguments; ret 8): the index of the first byte of roundRobinKeysType16 equal to the key (the size when none).
       A zero byte there changes nothing; otherwise the unsigned byte at that index of roundRobinAmountsType16 takes the amount. */
    void AddAmountByKey398(uint32_t key, int32_t amount);
    /* 0x49DD80 (thiscall, two stack arguments; ret 8): the same code as AddAmountByKey398 on roundRobinKeysType15 (keys) and roundRobinAmountsType15 (amounts). */
    void AddAmountByKey374(uint32_t key, int32_t amount);
    /* 0x49DCF0 (thiscall, one stack argument, read as a byte; ret 4): byte384 = 0x64 when the byte is 1, else 0. */
    void SetByte384(uint8_t flag);
    /* 0x49DD10 (thiscall, one stack argument, a dword; ret 4): stores bytes 0..2 of the value at the begin of storedDwordBytes (unconditionally,
       as the original does); byte 3 is stored only when storedDwordBytes holds exactly four bytes. */
    void StoreDwordV3A8(uint32_t value);
    /* 0x49DD60 (thiscall, one stack argument: the index; ret 4; eax = the byte, zero-extended): the byte at begin + index of storedDwordBytes.
       No null check, as in the original. The name is a guess (the reader of the bytes that StoreDwordV3A8 writes). */
    uint8_t ByteV3A8(uint32_t index) const;
    /* 0x49DB90 (thiscall, no arguments; ret 0; eax = 0 at the ret): the claim counters are zeroed: bytes +0x14, +0x15, +0x16,
       words +0x18 and +0x1A, bytes +0x1C and +0x1D (the pad +0x17 is kept). Called by the sector manager's InheritSplitSector. */
    void ClearClaimCounters();
    /* 0x49A700 (thiscall, no arguments; ret 0; 4 bytes and padding): cellCount goes up by one. Called by the
       sector manager when a cell joins the sector. The name is a guess from the use. */
    void IncrementCellCount();
    /* 0x49A710 (thiscall, no arguments; ret 0; 4 bytes and padding): cellCount goes down by one. Called when a cell leaves. */
    void DecrementCellCount();

    /* Fields named after their offset have no known meaning; the constructor (CEcoSector_Ctor.cpp) and Save (0x499C30) give the
       widths and the array lengths. */
    uint32_t cellCount;                  /* +0x04: saved; the cells in the sector (IncrementCellCount when a cell joins, DecrementCellCount when one leaves; CEcoSectorManager::ReassignSector) */
    int32_t  savedCellIndex;                    /* +0x08: -1 after construction and after Save */
    int32_t  aiEventData;                    /* +0x0C: saved; the destructor sets -1 first */
    uint16_t sectorId;                     /* +0x10: the word argument of the constructor */
    uint8_t  owner;                      /* +0x12: the player */
    uint8_t  byte13;                     /* +0x13 */
    uint8_t  flagClaimCount;                     /* +0x14 */
    int8_t   diggerClaimCount;                     /* +0x15 */
    int8_t   builderClaimCount;                     /* +0x16 */
    uint8_t  pad17;
    int16_t  diggerClaimAmount;                     /* +0x18 */
    int16_t  builderClaimAmount;                     /* +0x1A */
    uint8_t  boardClaimCount;                     /* +0x1C */
    uint8_t  stoneClaimCount;                     /* +0x1D */
    uint8_t  limitMargin;                     /* +0x1E: read by CEcoManager slots 79 and 80 (0 to 99) */
    uint8_t  pad1F;
    uint16_t word20;                     /* +0x20: the word the mode-1 step of StepMode keeps between 5 and 0x3E7 */
    uint16_t settlerSlotCount;           /* +0x22: settlers in a slot (MoveToSlot adds one, LeaveSlot takes one; the name is a guess from those steps) */
    uint16_t words24[0x43];              /* +0x24: the table of Word24 (read by Word24, AddToWord24) */
    uint16_t slotHead[0x43];             /* +0xAA: first id per slot */
    uint16_t words130[0x2B];             /* +0x130: a first id per index; 0x49A960 walks the chain from it */
    uint8_t  pad186[2];
    EcoVector kindQueues;                      /* +0x188: 43 records of 0x30 bytes (EcoSectorQueue) */
    EcoVector wordArrayRecords;                      /* +0x198: a list of 16-byte records; each record's pointer at +4 is freed by ReleaseV198Entries */
    EcoVector ownerIdPairs;                      /* +0x1A8 */
    EcoVector ownerIdValueRecords;                      /* +0x1B8 */
    EcoVector ownerKeyPairs;                      /* +0x1C8 */
    uint16_t buildingEntryCounts[0x2A];             /* +0x1D8 */
    union { supply::CBuildingSupplyPriority supplyPriority; };  /* +0x22C; in a union: the constructors build it */
    CGoodTransportPriority          transportPriority; /* +0x240 */
    int8_t   keyedSectorBytes[5];                /* +0x2A4: one byte per slot of the table at 0x64FFB0 (KeyedSectorByte) */
    int8_t   keyValueSectorBytes[3];                /* +0x2A9: one byte per slot of the table at 0x64FFE0 (KeyValueByte) */
    uint16_t stock[0x2B];                /* +0x2AC: the stock word per pile kind (index 0 is never used by AddStock) */
    uint16_t words302[0x2B];             /* +0x302 */
    int8_t   bytes358[10];               /* +0x358 */
    uint8_t  pad362[2];
    /* the four byte vectors below are parallel key and amount lists. The Type16 and Type15 names come from the
       round-robin picks of CProductionBuildingRole (0x436860: type 0x16 searches the amounts at +0x388, type 0x15 the
       amounts at +0x364); the keys' role rests on AddAmountByKey398/374. A guess: the game's meaning is not confirmed. */
    EcoVector roundRobinAmountsType15;                      /* +0x364: a byte vector, amounts for the keys at +0x374 */
    EcoVector roundRobinKeysType15;                      /* +0x374: a byte vector, keys */
    uint8_t  byte384;                    /* +0x384: 0x64 after construction */
    uint8_t  pad385[3];
    EcoVector roundRobinAmountsType16;                      /* +0x388: a byte vector, amounts for the keys at +0x398 */
    EcoVector roundRobinKeysType16;                      /* +0x398: a byte vector, keys */
    EcoVector storedDwordBytes;                      /* +0x3A8: a byte vector; StoreDwordV3A8 writes the dword's bytes here (the name is a guess) */
    uint32_t dwords3B8[4];               /* +0x3B8: zeroed by the constructor, saved last */

    /* the three loaders of the stream constructor (cdecl, static; CEcoSector_Load.cpp). Each returns the stream.
       0x49EA40 and 0x49EB00 read a dword (not used), the element count and the elements into a table of `bytes` bytes;
       elements that do not fit are read and dropped. */
    static io::stream::TextReader &LoadWordTable(io::stream::TextReader &stream, uint16_t *table, uint32_t bytes);
    static io::stream::TextReader &LoadByteTable(io::stream::TextReader &stream, int8_t *table, uint32_t bytes); /* one short per byte */
    /* 0x49EBD0: reads a signed count and that many words, each pushed to the back of words */
    static io::stream::TextReader &LoadWordVector(io::stream::TextReader &stream, msvc6::Vector<uint16_t> &words);
};
static_assert(offsetof(CEcoSector, cellCount) == 0x04, "CEcoSector::cellCount");
static_assert(offsetof(CEcoSector, settlerSlotCount) == 0x22, "CEcoSector::settlerSlotCount");
static_assert(offsetof(CEcoSector, savedCellIndex) == 0x08, "CEcoSector::savedCellIndex");
static_assert(offsetof(CEcoSector, aiEventData) == 0x0C, "CEcoSector::aiEventData");
static_assert(offsetof(CEcoSector, sectorId) == 0x10, "CEcoSector::sectorId");
static_assert(offsetof(CEcoSector, ownerIdPairs) == 0x1A8, "CEcoSector::ownerIdPairs");
static_assert(offsetof(CEcoSector, ownerIdValueRecords) == 0x1B8, "CEcoSector::ownerIdValueRecords");
static_assert(offsetof(CEcoSector, ownerKeyPairs) == 0x1C8, "CEcoSector::ownerKeyPairs");
static_assert(offsetof(CEcoSector, roundRobinKeysType15) == 0x374, "CEcoSector::roundRobinKeysType15");
static_assert(offsetof(CEcoSector, roundRobinKeysType16) == 0x398, "CEcoSector::roundRobinKeysType16");
static_assert(offsetof(CEcoSector, storedDwordBytes) == 0x3A8, "CEcoSector::storedDwordBytes");
static_assert(offsetof(CEcoSector, dwords3B8) == 0x3B8, "CEcoSector::dwords3B8");
static_assert(offsetof(CEcoSector, owner) == 0x12, "CEcoSector::owner");
static_assert(offsetof(CEcoSector, diggerClaimAmount) == 0x18, "CEcoSector::diggerClaimAmount");
static_assert(offsetof(CEcoSector, limitMargin) == 0x1E, "CEcoSector::limitMargin");
static_assert(offsetof(CEcoSector, word20) == 0x20, "CEcoSector::word20");
static_assert(offsetof(CEcoSector, words24) == 0x24, "CEcoSector::words24");
static_assert(offsetof(CEcoSector, slotHead) == 0xAA, "CEcoSector::slotHead");
static_assert(offsetof(CEcoSector, words130) == 0x130, "CEcoSector::words130");
static_assert(offsetof(CEcoSector, kindQueues) == 0x188, "CEcoSector::kindQueues");
static_assert(offsetof(CEcoSector, wordArrayRecords) == 0x198, "CEcoSector::wordArrayRecords");
static_assert(offsetof(CEcoSector, buildingEntryCounts) == 0x1D8, "CEcoSector::buildingEntryCounts");
static_assert(offsetof(CEcoSector, supplyPriority) == 0x22C, "CEcoSector::supplyPriority");
static_assert(offsetof(CEcoSector, transportPriority) == 0x240, "CEcoSector::transportPriority");
static_assert(offsetof(CEcoSector, keyedSectorBytes) == 0x2A4, "CEcoSector::keyedSectorBytes");
static_assert(offsetof(CEcoSector, stock) == 0x2AC, "CEcoSector::stock");
static_assert(offsetof(CEcoSector, words302) == 0x302, "CEcoSector::words302");
static_assert(offsetof(CEcoSector, bytes358) == 0x358, "CEcoSector::bytes358");
static_assert(offsetof(CEcoSector, roundRobinAmountsType15) == 0x364, "CEcoSector::roundRobinAmountsType15");
static_assert(offsetof(CEcoSector, byte384) == 0x384, "CEcoSector::byte384");
static_assert(offsetof(CEcoSector, roundRobinAmountsType16) == 0x388, "CEcoSector::roundRobinAmountsType16");
static_assert(sizeof(CEcoSector) == 0x3C8, "CEcoSector size");
}

void CC_THISCALL S4R_CEcoSector_ReleaseV198Entries(game::ecosector::EcoVector *entries); /* 0x49E210; this = wordArrayRecords */
int32_t CC_THISCALL S4R_CEcoSector_ClampStep(void *self, uint32_t word, int32_t byteValue, int32_t amount); /* 0x49BCF0 (ret 0xC; ecx is ignored, the static CEcoSector::ClampStep is called) */
uint32_t CC_THISCALL S4R_CEcoSector_PopV198Word(game::ecosector::CEcoSector *self, uint32_t index); /* 0x49AAA0, ret 4 */
uint8_t CC_THISCALL S4R_CEcoSector_RemovePairV1A8(game::ecosector::CEcoSector *self, uint32_t owner, uint32_t id); /* 0x49AD10, ret 8 */
uint8_t CC_THISCALL S4R_CEcoSector_RemoveTripleV1B8(game::ecosector::CEcoSector *self, uint32_t owner, uint32_t id, uint32_t value); /* 0x49B010, ret 0xC */
int32_t CC_THISCALL S4R_CEcoSector_FindTripleV1B8(game::ecosector::CEcoSector *self, uint32_t owner, uint32_t id, uint32_t value); /* 0x49B550, ret 0xC */
int32_t CC_THISCALL S4R_CEcoSector_FindPairV1A8(game::ecosector::CEcoSector *self, uint32_t owner, uint32_t id); /* 0x49B4E0, ret 8 */
int32_t CC_THISCALL S4R_CEcoSector_KeyValueByte(game::ecosector::CEcoSector *self, uint32_t key); /* 0x49C2C0 */
int32_t CC_THISCALL S4R_CEcoSector_KeyedSectorByte(game::ecosector::CEcoSector *self, uint32_t key, int32_t value); /* 0x49BF00 */
int32_t CC_THISCALL S4R_CEcoSector_KeyValueStep(game::ecosector::CEcoSector *self, uint32_t key, int32_t value); /* 0x49C310 */
int32_t CC_THISCALL S4R_CEcoSector_StepMode(game::ecosector::CEcoSector *self, int32_t mode, int32_t value); /* 0x49C370 */

uint32_t CC_THISCALL S4R_CEcoSector_ClassWord(game::ecosector::CEcoSector *self);
int  CC_THISCALL S4R_CEcoSector_FirstId(game::ecosector::CEcoSector *self, int slot);
void CC_THISCALL S4R_CEcoSector_Push(game::ecosector::CEcoSector *self, int slot, unsigned id);
void CC_THISCALL S4R_CEcoSector_PushCounted(game::ecosector::CEcoSector *self, int slot, unsigned id); /* 0x49A790 (ret 8) */
void CC_THISCALL S4R_CEcoSector_Remove(game::ecosector::CEcoSector *self, unsigned id);
void CC_THISCALL S4R_CEcoSector_AddStock(game::ecosector::CEcoSector *self, int kind, int amount);
void CC_THISCALL S4R_CEcoSector_AddToWords302(game::ecosector::CEcoSector *self, int kind, int amount); /* 0x49DA50 (ret 8) */
void CC_THISCALL S4R_CEcoSector_RemoveSettlerFromSlot(game::ecosector::CEcoSector *self, unsigned id); /* 0x49A860 (ret 4) */
uint32_t CC_THISCALL S4R_CEcoSector_KindWordSum(game::ecosector::CEcoSector *self, int kind, uint32_t part); /* 0x49D9B0 (ret 8) */
void CC_THISCALL S4R_CEcoSector_AddToWord24(game::ecosector::CEcoSector *self, int index, int amount); /* 0x49A910 */
uint32_t CC_THISCALL S4R_CEcoSector_Word24(game::ecosector::CEcoSector *self, int index); /* 0x49A900 (ret 4) */
void CC_THISCALL S4R_CEcoSector_GetSupplyPriorities(game::ecosector::CEcoSector *self, game::info::CGoodDistributionInfo *record);
void CC_THISCALL S4R_CEcoSector_SetSupplyPriorities(game::ecosector::CEcoSector *self, const game::info::CGoodDistributionInfo *record);
void CC_THISCALL S4R_CEcoSector_ChangeSupplyPriority(game::ecosector::CEcoSector *self, game::GoodKind good, int building, int change);
void CC_THISCALL S4R_CEcoSector_GetTransportPriorities(game::ecosector::CEcoSector *self, game::info::CTransportpriorityInfo *record);
void CC_THISCALL S4R_CEcoSector_ChangeTransportPriority(game::ecosector::CEcoSector *self, game::GoodKind good, int change);
void CC_CDECL S4R_CEcoSector_RefreshTransportButtons(); /* 0x56CBB0 (cdecl, ret 0; CEcoSector_Priority.cpp) */
void CC_CDECL S4R_CEcoSector_ResetTransportButtonIndices(); /* 0x56CCA0 (cdecl, ret 0; CEcoSector_Priority.cpp) */
void CC_THISCALL S4R_CEcoSector_Save(game::ecosector::CEcoSector *self, io::stream::TextWriter &stream);    /* 0x499C30 (CEcoSector_Save.cpp) */
game::ecosector::CEcoSector *CC_THISCALL S4R_CEcoSector_ConstructForLoad(game::ecosector::CEcoSector *self, io::stream::TextReader *stream); /* 0x498070 (ret 4) */
io::stream::TextReader *CC_CDECL S4R_CEcoSector_LoadWordTable(io::stream::TextReader *stream, uint16_t *table, uint32_t bytes); /* 0x49EA40 */
io::stream::TextReader *CC_CDECL S4R_CEcoSector_LoadByteTable(io::stream::TextReader *stream, int8_t *table, uint32_t bytes);  /* 0x49EB00 */
io::stream::TextReader *CC_CDECL S4R_CEcoSector_LoadWordVector(io::stream::TextReader *stream, msvc6::Vector<uint16_t> *words); /* 0x49EBD0 */
void CC_THISCALL S4R_CEcoSector_CleanUpBuildingNeed49C8A0(game::ecosector::CEcoSector *self, uint32_t id); /* 0x49C8A0 (ret 4; CEcoSector_BuildingNeed.cpp) */
void CC_THISCALL S4R_CEcoSector_StepEachSlot(game::ecosector::CEcoSector *self); /* 0x49DAE0 */
uint8_t CC_THISCALL S4R_CEcoSector_ExceedsLimit(game::ecosector::CEcoSector *self, uint8_t withLimitMargin); /* 0x49DA90 (ret 4) */
void CC_THISCALL S4R_CEcoSector_MoveToSlot(game::ecosector::CEcoSector *self, uint32_t id, int32_t kind); /* 0x49A8A0 (ret 8) */
void CC_THISCALL S4R_CEcoSector_ProcessPendingKinds(game::ecosector::CEcoSector *self); /* 0x49BF80 (ret 0) */
void CC_THISCALL S4R_CEcoSector_ProcessKindFlags(game::ecosector::CEcoSector *self); /* 0x49C3F0 (ret 0) */
void CC_THISCALL S4R_CEcoSector_ServeKindQueues(game::ecosector::CEcoSector *self); /* 0x49CD00 (ret 0) */
void CC_THISCALL S4R_CEcoSector_LeaveSlot(game::ecosector::CEcoSector *self, uint32_t id); /* 0x49A8D0 (ret 4) */
int32_t CC_THISCALL S4R_CEcoSector_NearestFlagged(game::ecosector::CEcoSector *self, int32_t slot, int32_t x, int32_t y); /* 0x49B870 (ret 0xC) */
uint32_t CC_THISCALL S4R_CEcoSector_ClaimNearest(game::ecosector::CEcoSector *self, uint32_t objectId, int32_t kind); /* 0x49B8F0 (ret 8) */
int32_t CC_THISCALL S4R_CEcoSector_DeliverNearest(game::ecosector::CEcoSector *self, uint32_t objectId, uint32_t linkIndex); /* 0x49C5D0 (ret 8) */
void CC_THISCALL S4R_CEcoSector_AddToBytes358(game::ecosector::CEcoSector *self, uint32_t key, int32_t amount); /* 0x49DBB0 */
void CC_THISCALL S4R_CEcoSector_AddAmountByKey398(game::ecosector::CEcoSector *self, uint32_t key, int32_t amount); /* 0x49DC50 */
void CC_THISCALL S4R_CEcoSector_AddAmountByKey374(game::ecosector::CEcoSector *self, uint32_t key, int32_t amount); /* 0x49DD80 */
void CC_THISCALL S4R_CEcoSector_SetByte384(game::ecosector::CEcoSector *self, uint8_t flag); /* 0x49DCF0 */
void CC_THISCALL S4R_CEcoSector_StoreDwordV3A8(game::ecosector::CEcoSector *self, uint32_t value); /* 0x49DD10 */
uint32_t CC_THISCALL S4R_CEcoSector_ByteV3A8(game::ecosector::CEcoSector *self, uint32_t index); /* 0x49DD60 (ret 4; zero-extended) */
uint32_t CC_THISCALL S4R_CEcoSector_ClearClaimCounters(game::ecosector::CEcoSector *self); /* 0x49DB90 (ret 0; eax = 0) */
void CC_THISCALL S4R_CEcoSector_ProducePile49D980(game::ecosector::CEcoSector *self, game::simulation::CPile *pile); /* 0x49D980 (ret 4) */
uint8_t CC_THISCALL S4R_CEcoSector_ProduceEntry49B780(game::ecosector::CEcoSector *self, uint32_t pileId, uint32_t targetId); /* 0x49B780 (ret 8) */
uint32_t CC_THISCALL S4R_CEcoSector_PushToKindQueue49C6E0(game::ecosector::CEcoSector *self, uint32_t id, uint32_t kind); /* 0x49C6E0 (ret 8) */
uint32_t CC_THISCALL S4R_CEcoSector_FindForPile49B360(game::ecosector::CEcoSector *self, game::simulation::CPile *pile); /* 0x49B360 (ret 4) */
uint32_t CC_STDCALL S4R_CEcoSector_NearestPileInChain(uint32_t id, int32_t x, int32_t y); /* 0x41B630 (ret 0xC) */
uint32_t CC_THISCALL S4R_CEcoSector_SendForBuilding(game::ecosector::CEcoSector *self, uint32_t buildingId, int32_t kind); /* 0x49B9B0 (ret 8) */
void CC_STDCALL S4R_CEcoSector_ShowEventMessage(int32_t id, int32_t guard, int32_t x, int32_t y, int32_t param); /* 0x49BD40 (ret 0x14) */
int32_t CC_THISCALL S4R_CEcoSector_FindOwnerKeyEntry(game::ecosector::CEcoSector *self, uint32_t owner, uint32_t key); /* 0x49B5F0 (ret 8) */
uint8_t CC_THISCALL S4R_CEcoSector_RemoveOwnerKeyEntry(game::ecosector::CEcoSector *self, uint32_t owner, uint32_t key); /* 0x49B2D0 (ret 8) */
uint8_t CC_THISCALL S4R_CEcoSector_AddOwnerKeyEntry(game::ecosector::CEcoSector *self, uint32_t owner, uint32_t key); /* 0x49B0D0 (ret 8) */
uint8_t CC_THISCALL S4R_CEcoSector_AddPairV1A8(game::ecosector::CEcoSector *self, uint32_t owner, uint32_t id); /* 0x49AB10 (ret 8) */
uint8_t CC_THISCALL S4R_CEcoSector_AddTripleV1B8(game::ecosector::CEcoSector *self, uint32_t owner, uint32_t id, uint32_t value); /* 0x49ADA0 (ret 0xC) */
void CC_THISCALL S4R_CEcoSector_IncrementCellCount(game::ecosector::CEcoSector *self); /* 0x49A700 */
void CC_THISCALL S4R_CEcoSector_DecrementCellCount(game::ecosector::CEcoSector *self); /* 0x49A710 */

#endif
