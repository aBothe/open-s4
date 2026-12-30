/*
 * EcoSectorStorage.hpp - the storage object of an eco sector AI in EconomyAI.dll: the record list and its counter. The
 * name is a guess: it is the object that 0x1980B5E0 builds (the storage object of the EcoSectorAi interface object of
 * vtable 0x19816284; its size there is 0x7C bytes, and this class is its prefix). The class has no vtable. The unknown
 * layout is kept as bytes: +0x0C..+0x13, +0x20 (set to 0 by the constructor), and everything after +0x2C.
 * The functions ported so far are the record list accessors and record scans (EcoSectorStorage.cpp).
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSECTORSTORAGE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSECTORSTORAGE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoCellEntryVector.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"

namespace engine::economyai {

class EcoPackedCellVector;

class EcoSectorStorage {
public:
    /* One output entry of CopyKind9Entries: 0x2C bytes. The entries follow a 0x0C byte header of the caller's buffer; the
     * scan for the first free entry reads the key of each entry (key 0 means free). The original writes the key of the entry
     * after the last copied one as 0, which is the free marker. */
    struct OutputEntry {
        int32_t key;               /* +0x00: the record's key2C */
        int32_t key3C;             /* +0x04: the record's key3C */
        int32_t key40;             /* +0x08: the record's key40 */
        int32_t zero0C;            /* +0x0C: always 0 */
        uint8_t unknown10[0x04];   /* +0x10: not written by the original */
        uint32_t packedPoint14;    /* +0x14: the record's packedPoint44 */
        uint8_t unknown18[0x14];   /* +0x18 .. +0x2B: not known */
    };

    /* 0x1980B830 (thiscall, ret 0; returns the counter before the increment): the counter of record ids. */
    int32_t NextRecordId();

    /* 0x1980B840 (thiscall, one argument: the record; ret 4; returns the record's id): the record takes the next id, points
     * to this storage and is appended to the record list. */
    int32_t AddRecord(EcoSectorRecord *record);

    /* 0x1980B870 (thiscall, two arguments: the record, then the value; ret 8; returns the id of AddRecord): stores the value
     * in the record's +0x20 first, then calls AddRecord. */
    int32_t AddRecordWithValue(EcoSectorRecord *record, int32_t value);

    /* 0x1980B890 (thiscall, one argument; ret 4): the first record whose id is the argument, or 0. */
    EcoSectorRecord *FindRecordById(int32_t id);

    /* 0x1980B8B0 (thiscall, one argument; ret 4): the first record whose kind is the argument, or 0. */
    EcoSectorRecord *FindRecordByKind(int32_t kind);

    /* 0x1980B8D0 (thiscall, one argument; ret 4): the first record of kind 4 whose key34 is the argument, or 0. */
    EcoSectorRecord *FindKind4ByKey34(int32_t key34);

    /* 0x1980B900 (thiscall, one argument; ret 4): the first record of kind 5 whose key2C is the argument, or 0. */
    EcoSectorRecord *FindKind5ByKey2C(int32_t key2C);

    /* 0x1980B930 (thiscall, two arguments: key2C, then key30; ret 8): the first record of kind 2 that is not excluded and
     * whose key2C and key30 are the arguments, or 0. */
    EcoSectorRecord *FindKind2ByKeys2CAnd30(int32_t key2C, int32_t key30);

    /* 0x1980B970 (thiscall, one argument; ret 4): the first record of kind 7 whose key58 is the argument, or 0. */
    EcoSectorRecord *FindKind7ByKey58(int32_t key58);

    /* 0x1980B9A0 (thiscall, two arguments; ret 8; returns eax of the callee): calls 0x198046A0 on the first kind 6 record
     * (ecx of the callee) with the two arguments and returns its eax unchanged. A missing record passes ecx = 0, as the
     * original does. */
    uint32_t ForwardToKind6Record(int32_t first, int32_t second);

    /* 0x1980B9C0 (thiscall, two arguments: key30, then key34; ret 8): the first record of kind 9 that is not excluded and
     * whose key30 and key34 are the arguments, or 0. */
    EcoSectorRecord *FindKind9ByKeys30And34(int32_t key30, int32_t key34);

    /* the caller's buffer of CopyKind9Entries: the entries follow a header of 0x0C bytes (not known) */
    struct OutputBuffer {
        uint8_t header[0x0C];
        OutputEntry entries[1];
    };

    /* 0x1980BA00 (thiscall, one argument: the output buffer; ret 4; bool in al): copies the kind 9 records that are not
     * excluded into the buffer, starting at the first free entry, and marks the entry after the last one free. Returns true
     * when at least one record was copied. */
    bool CopyKind9Entries(OutputEntry *bufferStart);

    /* 0x1980BA80 (thiscall, two arguments: x, then y; ret 8): the first record of kind 9 whose packedPoint44 has the low 16
     * bits equal to x (zero extended, compared with the full argument) and the high 16 bits (arithmetic shift) equal to y,
     * or 0. Records whose subKind is excluded are skipped, as in the other scans. */
    EcoSectorRecord *FindKind9ByPackedPoint(int32_t x, int32_t y);

    /* 0x1980C4B0 (thiscall, one argument: key54; ret 4): the first record of kind 2 that is not excluded, whose key54 is the
     * argument and whose isCollected is 0, or 0. */
    EcoSectorRecord *FindKind2ClearedByKey54(int32_t key54);

    /* 0x1980C480 (thiscall, ret 0): sets isCollected to 0 for each record of kind 2 that is not excluded. */
    void ClearKind2Flags();

    /* 0x1980B680 (thiscall, ret 0; the body of the storage's destructor): clears the record list and frees it, then destroys
     * the economy object with 0x19807B00 and frees it. The pointers are not cleared, as in the original. */
    void ReleaseOwnedObjects();

    /* 0x1980C510 (thiscall, ret 0; bool in al): for each record that is not excluded, calls slot 13 of the evaluator object
     * (parent->evaluatorObject) with the record's key2C when the record is of kind 2 and key30 is not 1, and with key30 when
     * the record is of kind 9 and key34 is not 1. The callee's two out values are not read. Returns true. */
    bool EvaluateRecords();

    /* 0x1980BAD0 (thiscall, one argument: the code; ret 4; returns eax): a count for the codes 2, 5, 7, 11, 14 and 25 (the
     * switch of the listing; 0 for every other code). Code 2 gives LimitForCode(1) / 2 + 1; code 5 gives the sum of four
     * LimitForCode values / 2 + 1; code 7 gives 2 when bit 4 of the parent's slot 3 result is set, else 0; code 11 gives
     * LimitForCode(12) + LimitForCode(9) + 1; code 14 gives 0 when that bit is clear, else 2 for kind 2, 1 for kinds 0, 1
     * and 4, else 0; code 25 gives 2 when kind is 1, else 0. The kind is the +0x18 field. */
    int32_t CountForCode(int32_t code);

    /* 0x1980BC10 (thiscall, one argument; ret 4; bool in al): CountForCode(code) <= LimitForCode(code), signed. */
    bool CountForCodeWithinLimit(int32_t code);

    /* 0x1980C950 (thiscall, four arguments: key, x, y, then best (an out pointer); ret 0x10; bool in al): for each node of the
     * list (EcoNodeList::FindByIndex, index 0 up to the count, which is read again each time) that is not excluded: a kind 2
     * node whose key54 is key, or a kind 9 node whose key2C is key, is measured against (x, y) with its packedPoint44 (low
     * 16 bits x, high 16 bits y). The distance is the Manhattan sum when dx and dy have different signs, else the larger of
     * |dx| and |dy|. *best takes the distance when the distance is not 0 and is below *best or *best is 0. The result is
     * *best > 0. *best is set to 0 first. */
    bool UpdateNearestDistance(int32_t key, int32_t x, int32_t y, int32_t *best);

    /* 0x1980CC50 (thiscall, five arguments; ret 0x14; bool in al): the first argument is not read. UpdateNearestDistance(key,
     * x, y, &best) with best = 0 first; when that is true and best is below limit, the result is true. Otherwise the result
     * is whether 0x19803600 (called on the kind 3 record, FindRecordByKind(3), with key) is nonzero. */
    bool NearRecordWithinLimit(int32_t unusedFirst, int32_t key, int32_t x, int32_t y, int32_t limit);

    /* 0x1980B0A0 (thiscall, ret 0): builds the slots of the economy object for the kind (+0x18): kind 1, kind 2, kind 4 and
     * kind 0 each make their own BuildEconomySlot calls (three, three, three and three), then nine calls follow for every
     * kind. The meaning of the arguments is not known (the name BuildEconomySlot is a guess). */
    void BuildKindSlots();

    /* 0x19807B10 call (thiscall on the economy object, nine arguments, ret 0x24): the arguments are passed through as in the
     * listing. The name BuildEconomySlot is a guess. */
    void BuildEconomySlot(int32_t arg1, int32_t arg2, int32_t arg3, int32_t arg4, int32_t arg5, int32_t arg6, int32_t arg7,
                          int32_t arg8, int32_t arg9);

    /* 0x1980B5E0 (thiscall, three arguments: parent, the second argument, kind; ret 0xC; returns this). Sets the fields from
     * the arguments and the parent (+0x0C to +0x00, +0x14 to +0x28), allocates the economy object (0x328 bytes, EconomyNew),
     * runs 0x19807AE0 on it with this, stores it at +0x08, calls 0x1980AAD0 (thiscall, no arguments; its meaning is not
     * known) and then BuildKindSlots. The exception frame of the listing is not reproduced: its handler (0x1981564B) is not
     * ported. */
    EcoSectorStorage *Initialize(EcoSectorParent *parentObject, int32_t secondArgumentValue, int32_t kindValue);

    /* 0x1980CA80 (thiscall, two arguments: key, cells (an out vector); ret 8; returns the count). Clears cells (erase from
     * begin to end, then end = begin). For each record j of the list (count read each time): when the record is not of
     * subKind 3, is of kind 2 and its key54 is key, the record's cell (x = bits 4..15 of packedPoint44, y = the high 16 bits
     * divided by 16 rounding toward zero) is expanded to the 4 by 4 cells around it: for xi in [x-2, x+2) and yi in
     * [y-2, y+2) the cell (yi << 16) + xi is inserted at end, and the count is increased. */
    int32_t CollectCellsAroundKind2(int32_t key, EcoPackedCellVector *cells);

    /* 0x1980EFE0 (thiscall, three arguments: two not read, then the out vector (cells); ret 0xC; returns the count of cells).
     * For each packed point of the kind 6 record, the 4 by 4 window around it gets rate records (x, y, sum of evaluator
     * values; slot 49 excludes cells), and then each rate record's cell (y << 16) + x is appended to cells. The name is a
     * guess; the rates are not read by the function. Defined in EcoSectorStorage_WindowCells.cpp. */
    int32_t CollectWindowCellsAroundKind6Points(int32_t unusedFirst, int32_t unusedSecond, EcoPackedCellVector *cells);

    /* 0x1980BC40 (thiscall, two arguments; ret 8; returns the count or the slot's result). Calls the parent's evaluator slot 30
     * with (first, &local, &first) (stdcall, the callee writes both out values), then 0x19809C00 with (second, kind) on
     * this->parentSecondDword. A switch on that result: -6, -3 or -2 call CountMatchingCells(second, local, first); 0, 16,
     * 32 or 80 call the evaluator's slot 41 with (result, local/16, first/16) (rounding toward zero); 96 or 112 call slot 44
     * the same way; any other result returns 0. The slot meanings are not known. */
    int32_t ClassifyAtCell(int32_t firstArgument, int32_t secondArgument);

    /* 0x1980BD90 (thiscall, three arguments; ret 0xC; returns the count). Calls the evaluator's slot 31 (first) and
     * 0x19809C00 (first, kind) on parentSecondDword. A result of -6 runs the loop with slot 74 (count of 20), a result
     * of -4 or below or above -2 returns slot 44's result (result, second/16, third/16), and -3 or -2 runs the loop with
     * slot 74 of the first slot-31 result. The loop calls slot 75 (index, &cellB, &cellA) and then slot 60 (with 2 or 5)
     * and, for the -3/-2 path, slot 49; the count goes up for each match. The slot meanings are not known. */
    int32_t CountMatchingCells(int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument);

    /* 0x1980F860 (thiscall, one argument: value; ret 4). Calls the evaluator's slot 13 (value, then two out pointers whose
     * values are not read back). Then, for each node of the list of kind 7, stateFlag becomes 3 and
     * EcoNodeRegistry::SetNodeStateFromFlag (0x1980F5B0, run on this object: its +0x04 is the same list) is called with the
     * node's linkedId and flag 1. Last, the kind 6 record (FindRecordByKind(6)) gets updatedFlag4C = 1; without such a record
     * the original writes at address 0x4C and so does this code. The name is a guess from these steps. */
    void UpdateKindSevenNodes(int32_t value);

    /* 0x1980EDF0 (thiscall, three arguments: code, first, second; ret 0xC; returns the score). Name and argument meanings are
     * guesses. When code is below 5, or above 6 and not 0x2E: the evaluator's slots 58 and 56 (first, second) set the score
     * to 2 when either is true, and ForwardToKind6Record(first, second) adds 10 when its low byte is set. Then slot 61
     * (2, first, second) adds 30 when it is above 0. Then each record of kind 5 for which 0x19807710 (first, second) is true
     * adds 1, and adds more by its key2C (0, 16, 32, 48, 64, 96, 112 are cases; see the .cpp). */
    int32_t ScoreRecordsForCode(int32_t code, int32_t first, int32_t second);

    /* 0x1980E350 (thiscall, seven arguments: code, mode, three packed points, a flag word (its low byte is read), value; ret 0x1C;
     * returns eax). Name is a guess: it scores the code at the points. Defined in EcoSectorStorage_ScoreCodeAtPoints.cpp. */
    int32_t ScoreCodeAtPoints(int32_t code, int32_t mode, int32_t pointA, int32_t pointB, int32_t pointC, int32_t flagWord,
                              int32_t value);

    /* 0x1980CF90 (thiscall, four arguments: key, cells (the output vector of 16-byte entries), arg3, arg4 (an out pointer, set to
     * 0); ret 0x10; bool in al). Name is a guess. Defined in EcoSectorStorage_CollectKindSlotCells.cpp. */
    bool CollectKindSlotCells(int32_t key, EcoCellEntryVector *cells, uint32_t arg3, uint32_t *arg4);

    /* 0x1980BF40 (thiscall, four arguments: first, second, two unused; ret 0x10; bool in al). Calls the evaluator's slot 13
     * (first, &secondOut, &firstOut), 0x19809C00 (second, kind) for r, ClassifyAtCell(first, second) for the start value
     * best, and slot 30 (first, &localOut, &firstOut) when best is not 0. Then the 3 by 3 cells (x in [sA-1, sA+1], y in
     * [fA-1, fA+1], with sA and fA the 16ths of the slot 13 outputs) run a switch on r (the value of each cell is computed
     * by slots 61, 58, 57, 65, 41 or 44 and by ForwardToKind6Record, see the .cpp). When a value is above best, best takes
     * it and the cell's point (the centre, or the slot 65 point when second is 5) is kept. When some cell is kept, slot 29
     * (first, cellX, cellY) is called, and the result is true. The meanings of the slots are not known. */
    bool UpdateBestCell(int32_t firstArgument, int32_t secondArgument, int32_t unusedThird, int32_t unusedFourth);

    /* 0x1980C2E0 (thiscall, five arguments, only the first two are read; ret 0x14; bool in al). The same kind of search as
     * UpdateBestCell over a window of cells: slot 31 (second) gives a step (the result halved), slot 13 (first) gives the
     * window's centre (secondOut, firstOut), 0x19809C00 gives r, slot 30 (first) and slot 27 (second, localOut, firstOut)
     * give the start best value and the cell. The cells are x from secondOut - 16 to secondOut + 16 and y from firstOut - 16
     * to firstOut + 16, both stepping by the half step. For r of -6, -3 or -2 each cell is scored with slot 27; a score above
     * the best keeps the cell. When a cell is kept, slot 29 (first, cellX, cellY) is called. Some second values return
     * false when the start best value is above a limit (11 over 50, 35 over 7, 36 over 110). */
    bool FindBestCellInWindow(int32_t firstArgument, int32_t secondArgument, int32_t unusedThird, int32_t unusedFourth,
                              int32_t unusedFifth);

    /* 0x1980C590 (thiscall, four arguments; ret 0x10; returns the count of records found directly). A flood fill: walks the
     * records from the head and keeps a record of subKind other than kExcludedSubKind, kind 2, key54 equal to key, isCollected clear
     * and a distance to packedPoint below limit. Each kept record adds its key2C to cells, sets isCollected and recurses with its own
     * packed point. The recursion's result is not added to the count. */
    int32_t CollectRecordsWithinLimit(uint32_t key, uint32_t packedPoint, int32_t limit, EcoPackedCellVector *cells);

    /* 0x1980CCB0 (thiscall, five arguments; ret 0x14; returns the count). Clears pairs (end = begin), fills a buffer of up to
     * 20 (x, y) pairs with 0x1980DAD0 (key, buffer; the buffer is terminated by a zero first dword), and for each pair walks
     * the records through FindKind2ByKeys2CAnd30. A record whose packed point is within limit of (x, y) appends its
     * (key2C, key30) pair to pairs. pairs holds 8-byte elements, so its begin and end are int32 pointers with two int32 per
     * element. The growth is size + max(size, 1) elements. */
    int32_t CollectRecordPairsWithinLimit(int32_t key, int32_t x, int32_t y, int32_t limit, EcoPackedCellVector *pairs);
    void AppendRecordPair(EcoPackedCellVector *pairs, int32_t key2C, int32_t key30);

    /* 0x1980B6C0 (thiscall, no arguments; ret 0; returns bool in al). Increments counter, calls 0x198144B0 on the global
     * 0x1981A360 and 0x1980FD10 on this (true returns at once). Then it allocates a 0x18-byte temporary (EconomyNew and the
     * constructor 0x198142D0) and scans records from recordCursor (or the record with id scanStartRecordId when it is not zero). A
     * record is visited with its vtable slots 4, 5, 2 and 3 and sub kind steps 1 to 2 and 2 to 3; sub kind 3 is removed. The
     * temporary is deleted on return. The forced-id path dereferences a null record in the original; here it returns true. */
    bool ScanRecordsFromCursor();

    /* 0x1980CF30 (thiscall, three arguments: the key2C to find, the new key2C, the new key30; ret 0xC): each kind 2 record that
     * is not excluded and whose key2C is the first argument takes the second and third arguments as key2C and key30. */
    void ReplaceKind2Keys(int32_t key2C, int32_t newKey2C, int32_t newKey30);

    /* 0x1980DC50 (thiscall, one argument: key54; ret 4; returns the count): the kind 2 records that are not excluded, whose key54
     * is the argument and whose key30 is 3. */
    int32_t CountKind2ByKey54WhenKey30IsThree(int32_t key54);

    /* 0x1980DC90 (thiscall, three arguments: key30, then the out pointers x and y; ret 0xC): the first kind 9 record that is not
     * excluded and whose key30 is the argument gives its packedPoint44 to the outs: x the low 16 bits (zero extended), y the high
     * 16 bits (arithmetic shift). No record: the outs are not written. */
    void FindKind9PointByKey30(int32_t key30, int32_t *x, int32_t *y);

    /* 0x1980DBC0 (thiscall, three arguments: key2C, threshold, addKind2Count; ret 0xC; returns the count): the count starts at
     * CountKind2ByKey54WhenKey30IsThree(key2C) when addKind2Count is not 0. Then each kind 9 record that is not excluded, has
     * key2C = the first argument, value38 > 1 and key34 != 1 adds 1 when threshold is not 0 and the evaluator's slot 17 for its
     * key30 is above threshold (signed). */
    int32_t CountKind9AboveEvaluatorValue(int32_t key2C, int32_t threshold, int32_t addKind2Count);

    /* 0x1980DCF0 (thiscall, two arguments: x, then y; ret 8; returns the packed point): the point of the kind 6 record's array
     * nearest to (x, y), as the Manhattan sum when dx and dy have different signs, else the larger of |dx| and |dy|. The first
     * point with the least distance wins (the start is 100, the distance must be below it; a point at distance 0 can win). The
     * result is (y << 16) + x of that point, 0 when no point was taken. The kind 6 record is read without a null check, as the
     * original does. */
    int32_t NearestKind6Point(int32_t x, int32_t y);

    /* 0x1980DFE0 (thiscall, no arguments; ret 0; returns 0x29 or 0x2A): the evaluator's slot 39 for 0x29 is above 2 gives 0x2A;
     * else 0x29 when the kind 2 records with key54 = 3 are fewer than 2; else 0x2A when those with key54 = 4 are at least 2.
     * The meaning of the two codes is not known. */
    int32_t StatusCode();

    /* The block that the evaluator's slot 40 fills in CollectKeyedPairs: the low byte of the kind, then the begin and the end of
     * the points (the callee writes them). The fields after the end are not known; the listing zeroes them. */
    struct EvaluatorPointList {
        uint8_t kindByte;      /* +0x00: the low byte of the kind argument, written before the call */
        uint8_t unknown01[3];  /* +0x01 .. +0x03 */
        uint32_t *begin;       /* +0x04: the first point, 0 when there is none */
        uint32_t *end;         /* +0x08: one past the last point */
        uint32_t unknown0C;    /* +0x0C */
    };

    /* 0x1980D9B0 (thiscall, two arguments: kind, then the out pairs; ret 8; returns the count): the pairs are (key, flag) dwords: a
     * flag 3 for each point the evaluator's slot 40 gives for the kind (the key is the point), then a flag 1 for each kind 9 record
     * that is not excluded, whose value38 is 1 and key2C is the kind (the key is its key30). Each pair is followed by a 0 key that
     * ends the list. The list of points is freed with EconomyDelete. The EH frame of the listing is not reproduced. */
    int32_t CollectKeyedPairs(int32_t kind, int32_t *pairs);

    /* 0x1980DAD0 (thiscall, two arguments: key54, then the out pairs; ret 8; returns the count of pairs). Guess: the pairs of the
     * kind 2 records that are not excluded and whose key54 is the argument. Each match writes (key2C, key30) and a zero dword after
     * it, so the list ends with a zero. The original then calls EconomyDelete(0), which is kept. */
    int32_t CollectKind2PairsByKey54(int32_t key54, int32_t *pairs);

    /* 0x1980DB30 (thiscall, two arguments: x, then y; ret 8; returns key30 or 0). Guess: the first record, by list index, that is
     * not excluded, has kind 9 and whose packed point44 is (x, y) (the same test as FindKind9ByPackedPoint); its key30 is returned. */
    int32_t FindKind9Key30ByPackedPoint(int32_t x, int32_t y);

    /* 0x1980EA30 (thiscall, one argument: the entries; ret 4; returns a count). Guess: for each record of kind 9 that is not excluded
     * with value38 1, the entry n (11 dwords) gets key2C in dword 3 and packedPoint44 in dword 9; each record of kind 5 adds the count
     * of 0x19807770 (record, entries, n). The original spins forever when dword 3 of the first entry is not zero; that is kept. */
    int32_t CollectKind9EntriesAndCountKind5(int32_t *entries);

    /* 0x1980AAD0 (thiscall, no arguments; ret 0): sets recordCursor and counter to 0, creates the record list (+0x04) and adds
     * the 27 initial records (each allocated and constructed, then AddRecord; the kind +0x18 selects four of them). The
     * exception frame of the listing is not reproduced (see EcoSectorStorage_InitialRecords.cpp). */
    void AddInitialRecords();
    /* 0x1980F3B0 (thiscall, one argument: code; ret 4; returns a packed point): the mean point of up to two kind 2 records'
     * targets for the code, 0 when there is none. Defined in EcoSectorStorage_AveragePointForCode.cpp. */
    int32_t AveragePointForCode(int32_t code);
    /* 0x1980A7C0 (thiscall, no arguments; ret 0; returns eax): the second argument (+0x14). */
    uint32_t SecondArgument() const;
    /* 0x1980A7D0 (thiscall, one argument: value; ret 4; returns al): when the second argument is 0 and the kind is 0 or equal
     * to value, the second argument becomes value and the kind becomes 0; true. Otherwise false. */
    bool TryClaimSecondArgument(uint32_t value);
    /* 0x1980A820 (thiscall, one argument: value; ret 4; returns al): when the second argument equals value, it becomes 0, the
     * records are removed (RemoveMatchingNodes with key 0 on the record list), the economy object (+0x08) is cleared, the record
     * cursor becomes 0 and the counter 1; true. Otherwise false. */
    bool ResetWhenSecondArgumentIs(uint32_t value);
    /* 0x1980DB90 (thiscall, one argument: key54; ret 4; returns eax): the kind 2 records that are not excluded (stateFlag not 3)
     * and whose field at +0x54 equals key54. */
    int32_t CountKind2RecordsByKey54(int32_t key54);

    /* data members (the layout is not known beyond these fields) */
    uint32_t keyAtZero;                  /* +0x00: the first dword (set by the constructor from its parent's +0x0C) */
    EcoNodeList *records;                /* +0x04: the record list (the list object's first dword is the head) */
    void *economyObject;                 /* +0x08: the object built with 0x19807AE0 (not known) */
    int32_t recordCursor;                /* +0x0C: the index of the record the scan reads (meaning a guess: a cursor into records) */
    int32_t counter;                     /* +0x10: incremented on each scan (meaning not known) */
    uint32_t secondArgument;             /* +0x14: the constructor's second argument */
    int32_t kind;                        /* +0x18: the constructor's third argument: 1, 2 or 4 in the switch of 0x1980B0A0 */
    int32_t nextRecordId;                /* +0x1C: the counter of NextRecordId, starts at 1 */
    uint32_t scanStartRecordId;          /* +0x20: id of the record the scan starts from; 0 starts at recordCursor */
    EcoSectorParent *parent;             /* +0x24: the constructor's first argument */
    uint32_t parentSecondDword;          /* +0x28: the parent's +0x14 */
};

static_assert(offsetof(EcoSectorStorage, keyAtZero) == 0x00, "EcoSectorStorage::keyAtZero");
static_assert(offsetof(EcoSectorStorage, records) == 0x04, "EcoSectorStorage::records");
static_assert(offsetof(EcoSectorStorage, economyObject) == 0x08, "EcoSectorStorage::economyObject");
static_assert(offsetof(EcoSectorStorage, secondArgument) == 0x14, "EcoSectorStorage::secondArgument");
static_assert(offsetof(EcoSectorStorage, kind) == 0x18, "EcoSectorStorage::kind");
static_assert(offsetof(EcoSectorStorage, nextRecordId) == 0x1C, "EcoSectorStorage::nextRecordId");
static_assert(offsetof(EcoSectorStorage, scanStartRecordId) == 0x20, "EcoSectorStorage::scanStartRecordId");
static_assert(offsetof(EcoSectorStorage, recordCursor) == 0x0C, "EcoSectorStorage::recordCursor");
static_assert(offsetof(EcoSectorStorage, counter) == 0x10, "EcoSectorStorage::counter");
static_assert(offsetof(EcoSectorStorage, parent) == 0x24, "EcoSectorStorage::parent");
static_assert(offsetof(EcoSectorStorage, parentSecondDword) == 0x28, "EcoSectorStorage::parentSecondDword");
static_assert(sizeof(EcoSectorStorage::OutputEntry) == 0x2C, "EcoSectorStorage::OutputEntry size");
static_assert(offsetof(EcoSectorStorage::OutputBuffer, entries) == 0x0C, "EcoSectorStorage::OutputBuffer::entries");

/* hook thunks: the original calling convention and ret N of each entry */
int32_t CC_THISCALL S4R_EcoSectorStorage_NextRecordId(EcoSectorStorage *self);
int32_t CC_THISCALL S4R_EcoSectorStorage_AddRecord(EcoSectorStorage *self, EcoSectorRecord *record);
int32_t CC_THISCALL S4R_EcoSectorStorage_AddRecordWithValue(EcoSectorStorage *self, EcoSectorRecord *record, int32_t value);
EcoSectorRecord *CC_THISCALL S4R_EcoSectorStorage_FindRecordById(EcoSectorStorage *self, int32_t id);
EcoSectorRecord *CC_THISCALL S4R_EcoSectorStorage_FindRecordByKind(EcoSectorStorage *self, int32_t kind);
EcoSectorRecord *CC_THISCALL S4R_EcoSectorStorage_FindKind4ByKey34(EcoSectorStorage *self, int32_t key34);
EcoSectorRecord *CC_THISCALL S4R_EcoSectorStorage_FindKind5ByKey2C(EcoSectorStorage *self, int32_t key2C);
EcoSectorRecord *CC_THISCALL S4R_EcoSectorStorage_FindKind2ByKeys2CAnd30(EcoSectorStorage *self, int32_t key2C, int32_t key30);
EcoSectorRecord *CC_THISCALL S4R_EcoSectorStorage_FindKind7ByKey58(EcoSectorStorage *self, int32_t key58);
uint32_t CC_THISCALL S4R_EcoSectorStorage_ForwardToKind6Record(EcoSectorStorage *self, int32_t first, int32_t second);
EcoSectorRecord *CC_THISCALL S4R_EcoSectorStorage_FindKind9ByKeys30And34(EcoSectorStorage *self, int32_t key30, int32_t key34);
bool CC_THISCALL S4R_EcoSectorStorage_CopyKind9Entries(EcoSectorStorage *self, EcoSectorStorage::OutputEntry *entries);
EcoSectorRecord *CC_THISCALL S4R_EcoSectorStorage_FindKind9ByPackedPoint(EcoSectorStorage *self, int32_t x, int32_t y);
EcoSectorRecord *CC_THISCALL S4R_EcoSectorStorage_FindKind2ClearedByKey54(EcoSectorStorage *self, int32_t key54);
void CC_THISCALL S4R_EcoSectorStorage_ClearKind2Flags(EcoSectorStorage *self);
void CC_THISCALL S4R_EcoSectorStorage_ReleaseOwnedObjects(EcoSectorStorage *self);
void CC_THISCALL S4R_EcoSectorStorage_AddInitialRecords(EcoSectorStorage *self);
bool CC_THISCALL S4R_EcoSectorStorage_EvaluateRecords(EcoSectorStorage *self);
int32_t CC_THISCALL S4R_EcoSectorStorage_CountForCode(EcoSectorStorage *self, int32_t code);
bool CC_THISCALL S4R_EcoSectorStorage_CountForCodeWithinLimit(EcoSectorStorage *self, int32_t code);
bool CC_THISCALL S4R_EcoSectorStorage_UpdateNearestDistance(EcoSectorStorage *self, int32_t key, int32_t x, int32_t y,
                                                            int32_t *best);
void CC_THISCALL S4R_EcoSectorStorage_BuildKindSlots(EcoSectorStorage *self);
bool CC_THISCALL S4R_EcoSectorStorage_ScanRecordsFromCursor(EcoSectorStorage *self);
void CC_THISCALL S4R_EcoSectorStorage_ReplaceKind2Keys(EcoSectorStorage *self, int32_t key2C, int32_t newKey2C, int32_t newKey30);
int32_t CC_THISCALL S4R_EcoSectorStorage_CountKind2ByKey54WhenKey30IsThree(EcoSectorStorage *self, int32_t key54);
void CC_THISCALL S4R_EcoSectorStorage_FindKind9PointByKey30(EcoSectorStorage *self, int32_t key30, int32_t *x, int32_t *y);
int32_t CC_THISCALL S4R_EcoSectorStorage_CountKind9AboveEvaluatorValue(EcoSectorStorage *self, int32_t key2C, int32_t threshold,
                                                                       int32_t addKind2Count);
int32_t CC_THISCALL S4R_EcoSectorStorage_NearestKind6Point(EcoSectorStorage *self, int32_t x, int32_t y);
int32_t CC_THISCALL S4R_EcoSectorStorage_StatusCode(EcoSectorStorage *self);
int32_t CC_THISCALL S4R_EcoSectorStorage_CollectKeyedPairs(EcoSectorStorage *self, int32_t kind, int32_t *pairs);
int32_t CC_THISCALL S4R_EcoSectorStorage_CollectKind2PairsByKey54(EcoSectorStorage *self, int32_t key54, int32_t *pairs);
int32_t CC_THISCALL S4R_EcoSectorStorage_FindKind9Key30ByPackedPoint(EcoSectorStorage *self, int32_t x, int32_t y);
int32_t CC_THISCALL S4R_EcoSectorStorage_CollectKind9EntriesAndCountKind5(EcoSectorStorage *self, int32_t *entries);
int32_t CC_THISCALL S4R_EcoSectorStorage_CollectRecordPairsWithinLimit(EcoSectorStorage *self, int32_t key, int32_t x, int32_t y,
                                                                     int32_t limit, EcoPackedCellVector *pairs);
int32_t CC_THISCALL S4R_EcoSectorStorage_CollectRecordsWithinLimit(EcoSectorStorage *self, uint32_t key, uint32_t packedPoint,
                                                                   int32_t limit, EcoPackedCellVector *cells);
bool CC_THISCALL S4R_EcoSectorStorage_FindBestCellInWindow(EcoSectorStorage *self, int32_t firstArgument, int32_t secondArgument,
                                                           int32_t unusedThird, int32_t unusedFourth, int32_t unusedFifth);
bool CC_THISCALL S4R_EcoSectorStorage_UpdateBestCell(EcoSectorStorage *self, int32_t firstArgument, int32_t secondArgument,
                                                     int32_t unusedThird, int32_t unusedFourth);
int32_t CC_THISCALL S4R_EcoSectorStorage_ClassifyAtCell(EcoSectorStorage *self, int32_t firstArgument, int32_t secondArgument);
int32_t CC_THISCALL S4R_EcoSectorStorage_CountMatchingCells(EcoSectorStorage *self, int32_t firstArgument, int32_t secondArgument,
                                                            int32_t thirdArgument);
int32_t CC_THISCALL S4R_EcoSectorStorage_CollectCellsAroundKind2(EcoSectorStorage *self, int32_t key,
                                                                 EcoPackedCellVector *cells);
int32_t CC_THISCALL S4R_EcoSectorStorage_CollectWindowCellsAroundKind6Points(EcoSectorStorage *self, int32_t unusedFirst,
                                                                             int32_t unusedSecond, EcoPackedCellVector *cells);
EcoSectorStorage *CC_THISCALL S4R_EcoSectorStorage_Initialize(EcoSectorStorage *self, EcoSectorParent *parentObject,
                                                             int32_t secondArgumentValue, int32_t kindValue);
bool CC_THISCALL S4R_EcoSectorStorage_NearRecordWithinLimit(EcoSectorStorage *self, int32_t unusedFirst, int32_t key, int32_t x,
                                                            int32_t y, int32_t limit);
void CC_THISCALL S4R_EcoSectorStorage_UpdateKindSevenNodes(EcoSectorStorage *self, int32_t value);
int32_t CC_THISCALL S4R_EcoSectorStorage_ScoreRecordsForCode(EcoSectorStorage *self, int32_t code, int32_t first, int32_t second);
int32_t CC_THISCALL S4R_EcoSectorStorage_ScoreCodeAtPoints(EcoSectorStorage *self, int32_t code, int32_t mode, int32_t pointA,
                                                           int32_t pointB, int32_t pointC, int32_t flagWord, int32_t value);
bool CC_THISCALL S4R_EcoSectorStorage_CollectKindSlotCells(EcoSectorStorage *self, int32_t key, EcoCellEntryVector *cells,
                                                           uint32_t arg3, uint32_t *arg4);
uint32_t CC_THISCALL S4R_EcoSectorStorage_SecondArgument(EcoSectorStorage *self);
int32_t CC_THISCALL S4R_EcoSectorStorage_AveragePointForCode(EcoSectorStorage *self, int32_t code);
bool CC_THISCALL S4R_EcoSectorStorage_TryClaimSecondArgument(EcoSectorStorage *self, uint32_t value);
bool CC_THISCALL S4R_EcoSectorStorage_ResetWhenSecondArgumentIs(EcoSectorStorage *self, uint32_t value);
int32_t CC_THISCALL S4R_EcoSectorStorage_CountKind2RecordsByKey54(EcoSectorStorage *self, int32_t key54);

} /* namespace engine::economyai */

#endif
