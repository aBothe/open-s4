/* game/ai/CAIDarkTribe.hpp - CAIDarkTribe (vtable 0x5F5790, the Dark Tribe's AI owner), namespace game::ai.
   The object (at least 0x4084 bytes) holds a map area (width +8, height +0xC), a table of cell words (one uint16 per cell,
   (y << 6) + x, 64 x 64), a vector of 8-byte cell records, the block vectors (ids, counts, search), a list of nodes and
   the cell vector. The fields are named after their use; the names are guesses (the original has none).
   The member functions are the rebuilt functions of the class (the original address in each comment); the hooks
   enter through the free S4R_CAIDarkTribe_* thunks below (stdcall / thiscall as the original), which call them. */
#ifndef S4R_CAIDARKTRIBE_HPP
#define S4R_CAIDARKTRIBE_HPP

#include "msvc6.h"
#include "util/DwordVector.hpp"
#include "game/map/MapPosition.hpp"
#include "game/map/MapSector.hpp"
#include "game/ai/darktribe/IAIDarkTribeEcoAI.hpp"

namespace game::ai::darktribe {

class CAIDarkTribe final : public IAIDarkTribeEcoAI {
public:
    /* 0x7D2814: the pointer to the live dark tribe AI object. The constructor (0x4FEAA3) stores `this` there, the teardown
     * (0x4FECF0) clears it, and 0x581260 (a dispatcher of the in-game state) checks it for null before calling 0x4FF4D0. */
    static CAIDarkTribe *&Current() { static CAIDarkTribe *current{}; return current; }

    /* the 8-byte records at +0x2028 (the position, then the flag word): VC6 layout of msvc6::Vector over a 64-bit element */
    using CellRecordVector = msvc6::Vector<uint64_t>;

    /* an element of that vector */
    struct CellRecord {
        uint32_t key;       /* +0x00: the packed cell position, (y << 16) + x */
        uint16_t value;     /* +0x04: the flag word */
        uint16_t pad06;     /* +0x06: not written by SetRecord */
    };
    static_assert(sizeof(CellRecord) == sizeof(uint64_t), "CellRecord size");

    /* a node of the id list (the circular list's sentinel is the head) */
    struct ListNode {
        ListNode *next; /* +0 */
        ListNode *prev; /* +4 */
        uint32_t  id;   /* +8 */
    };

    /* the list object at +0x2068 (VC6 std::list: allocator, the sentinel, the count) */
    struct NodeList {
        uint8_t   alloc;   /* +0: the allocator byte (the upper three bytes of the dword are not written) */
        uint8_t   pad1[3]; /* +1 */
        ListNode *head;    /* +4: the sentinel node */
        int32_t   count;   /* +8 */

        /* 0x501660 (thiscall, the address of the allocator byte as the stack argument; ret 4; returns this): the constructor */
        NodeList *Construct(const uint8_t *allocByte);

        /* 0x501720 (ret 8): empty stub that the teardown calls */
        static void Stub();
        /* 0x501730 (ret 8): unlinks the node, frees it and stores the old next in *outNext */
        void Erase(ListNode **outNext, ListNode *node);
        /* 0x501770 (ret 8): pops the front of the list whose cursor slot is given; the popped node goes to *outNode */
        static void PopFront(ListNode **cursor, ListNode **outNode);
    };

    uint8_t  player;               /* +0x04: the owner's player number; slot 5 sends it as the command's sender */
    uint8_t  pad05[3];             /* +0x05 */
    int32_t  width;                /* +0x08: the area's width (exclusive bound) */
    int32_t  height;               /* +0x0C: the area's height (exclusive bound) */
    game::map::MapPosition position; /* +0x10: the cell position (y << 16 | x) the nearest search measures from */
    uint32_t sourcePos;            /* +0x14: the position word (ObjectBase::pos) of the first building, stored by Start */
    uint32_t homeCell;             /* +0x18: the cell index FindBuildCell takes its sector from (the name is a guess) */
    int32_t  cursor;               /* +0x1C: the nearest search's cursor in the search vector */
    uint32_t threshold;            /* +0x20: the nearest search's distance threshold */
    uint8_t  fewListEntries;       /* +0x24: set when the list has fewer than 10 nodes */
    uint8_t  cellChanged;          /* +0x25: set after a cell visit (name from its use) */
    uint8_t  pad26[2];             /* +0x26 */
    uint16_t cellWords[0x1000];    /* +0x28: per cell (y << 6) + x the record index + 1, 0 when none */
    CellRecordVector records;      /* +0x2028 */
    util::DwordVector blocks;      /* +0x2038: the block ids (packed block position) */
    util::DwordVector blockCounts; /* +0x2048: one count per block */
    util::DwordVector search;      /* +0x2058: the search vector of the nearest search */
    NodeList          list;        /* +0x2068 */
    util::DwordVector cells;       /* +0x2074: the recorded cells (the first, last and end at +0x2078, +0x207C, +0x2080) */
    uint16_t cellSlots[0x1000];    /* +0x2084: per cell the index in `cells` + 1, 0 when none */

    /* 0x4FE9A0 (thiscall, one stack argument: the player, read as a dword; ret 4; returns this): the constructor, see the .cpp */
    explicit CAIDarkTribe(uint32_t player);
    /* 0x4FECF0 (thiscall, ret 0): the destructor */
    ~CAIDarkTribe();

    /* the vtable (0x5F5790), all stdcall with the object */
    void CC_STDCALL Release() override;                              /* 0x4FEED0 (slot 0): destroys and frees the object */
    void CC_STDCALL Update() override;                               /* 0x4FEEF0 (slot 1): the tick */
    uint32_t CC_STDCALL Slot2(uint32_t packed) override;             /* 0x4FF040 (slot 2) */
    uint32_t CC_STDCALL Slot3() override;                            /* 0x4FF320 (slot 3): removes the entries of the first id */
    virtual bool CC_STDCALL Slot4(uint32_t kind);                    /* 0x4FF3B0 (slot 4) */
    virtual bool CC_STDCALL Slot5(uint32_t type);                    /* 0x4FF3E0 (slot 5): sends a command when the cell lookup finds one */
    /* 0x500C20 (stdcall, ret 4): slot 5's cell lookup. Takes the recorded block nearest to `position` (with no manakopter hall
       around and not flagged) out of `cells` and returns the first cell of it, packed (y << 16 | x), that lies in the home
       sector and can take a building of kind 0x31; 0 when there is none. */
    uint32_t FindBuildCell();
    virtual uint64_t CC_STDCALL Slot6(int32_t x, int32_t y, uint32_t flagArg); /* 0x4FEF10 (slot 6): the list removal and the block visit */

    /* 0x4FEBB0 (thiscall on the sub-object at this + 0x28, ret 0): frees the members of the object the same way as Teardown,
       without the vtable store, the base reset, the Current() reset and the empty stub. It is the unwind cleanup of the
       constructor (the funclet at 0x5BA343 passes this + 0x28). The port takes the object itself (the thunk subtracts 0x28). */
    void ReleaseMembers();
    void BaseReset();                                                /* 0x4FF920: zeroes the tables and clears four vectors */

    /* the cell visits */
    void VisitCell(uint32_t packed);                                 /* 0x4FFC90: visits the cell and records its neighbours */
    uint64_t VisitFlagged(uint32_t packed, uint32_t flagArg);        /* 0x4FFA10: the flagged or unflagged visit */
    bool HasMarkedNeighbour(int32_t x, int32_t y) const;             /* 0x5012D0 */
    /* 0x5011E0 (stdcall, three stack arguments: the object (not read by the code), x, y; ret 0xC; returns bool): false when an
       object of the blocks around (x, y) lies within 22 cells of (x, y), true otherwise. See the .cpp. */
    bool NoObjectNear(int32_t x, int32_t y);

    /* the cell word and the records */
    int32_t CellWordMinus1(game::map::MapPosition pos) const;                      /* 0x500330 */
    bool CellHasWord(game::map::MapPosition pos) const;                            /* 0x500310 */
    /* 0x4FF5B0 (stdcall, object, x, y; ret 0xC): the block (x >> 4, y >> 4) is tested with CellHasWord; when it has a word
       the result is width * (y >> 4) + (x >> 4), otherwise 0 */
    int32_t BlockIndexOfWord(int32_t x, int32_t y) const;
    /* 0x4FF560 (stdcall, object, x, y; ret 0xC): the block (x >> 4, y >> 4) is looked up in cellSlots; with a slot the result is
       width * by + bx, otherwise 0 (see the .cpp) */
    int32_t BlockIndexOfSlot(int32_t x, int32_t y) const;
    /* 0x4FF5F0 (stdcall, object, x, y; ret 0xC): the packed block is searched in the block vector (IndexOfValue); a found block gives
       width * by + bx, otherwise 0 */
    int32_t BlockIndexOfValue(int32_t x, int32_t y) const;
    /* 0x4FF630 (stdcall, object, x, y; ret 0xC; returns bool): true when the block of (x, y) has a cell word (CellHasWord) whose
       record in `records` exists and has the flag word 4 (see the .cpp) */
    bool BlockRecordFlagIs4(int32_t x, int32_t y) const;
    /* 0x4FF4D0 (stdcall, object, x, y; ret 0xC; returns bool): the block (x >> 4, y >> 4) is tested with CellHasWord; with a word
       the record at its index in `records` must exist and have the flag word 1 or 2 (see the .cpp) */
    bool BlockRecordFlagIs1Or2(int32_t x, int32_t y) const;
    void AppendRecord(const uint64_t *record);                       /* 0x500180 */
    bool SetRecord(int32_t index, const uint8_t *record);            /* 0x5001D0 */
    void RemoveRecord(int32_t index);                                /* 0x500260 */
    bool SweepRecords();                                             /* 0x500F30: the teardown sweep of the records */
    void EraseCell(uint32_t index);                                  /* 0x500EA0: removes one entry of `cells` (see the .cpp) */
    void RecordCellIfNew(uint32_t key);                              /* the cell tail of 0x4FFC90 and 0x500F30 */
    void ExpandFrontier();                                           /* 0x500700: the slot 1 teardown drain (the fewListEntries gate) */
    void RequestManakopterHall();                                    /* 0x5014D0: slot 1's first call; orders a manakopter hall when none stands and the timer is due */

    /* the id list */
    uint32_t ListIdAt(int32_t index) const;                          /* 0x5005D0 */
    int32_t IndexOfId(uint32_t value) const;                         /* 0x500600 */
    void RemoveKeyed(uint32_t key);                                  /* 0x500640 */
    void RemoveIndex(int32_t index);                                 /* 0x500360 */

    /* the vectors */
    int32_t IndexOfValue(uint32_t value) const;                      /* 0x500460: in the block vector */
    int32_t IndexOfVectorValue(uint32_t value) const;                /* 0x500560: in the search vector */
    void VectorRemoveAt(int32_t index);                              /* 0x5004D0: the search vector */
    int32_t NearestEntry();                                          /* 0x500910 */

    /* helpers without the object's state */
    static bool EntryFlagged(const game::map::MapSector *entry);                     /* 0x501350 */
    static uint32_t EntryByteSum(const game::map::MapSector *entry);              /* 0x501380 */
    static uint32_t NeighbourFlagCount(int32_t x, int32_t y);        /* 0x5013A0 */
    static bool IsNeighbourOffset(int32_t x, int32_t y, int32_t tx, int32_t ty); /* 0x501410 */
    static bool ScanBlockCells(uint32_t blockX, uint32_t blockY, util::DwordVector *vec); /* 0x500AA0 */
    static uint32_t RecordCount(const CellRecordVector *records);    /* 0x501640 */
    static void CopyTail(void *vector, uint32_t *dest, uint32_t *begin); /* 0x5016E0 */
    /* 0x501460 (stdcall, one stack argument: the pointer to {player, id}; ret 4; returns the object): the factory of the Dark Tribe
       object, as the sector's part at +0x414 of CAIDarkTribeSectorAI. A block of 0x4084 bytes is taken (operator new, 0x5B0242) and
       the constructor 0x4FE9A0 runs on it (thiscall, one stack argument: the player, read as a dword; ret 4), which returns the block.
       A null block gives null. The original's exception frame (it frees the block when the constructor throws) is not kept. */
    static CAIDarkTribe *Create(const uint32_t *key);
    /* 0x4FEE60 (stdcall, one stack argument: the player; ret 4; returns the object): the same factory as Create, with the player
       as a dword instead of the pointer; the block is freed when the constructor throws (the unwind action of the original). */
    static CAIDarkTribe *CreateForPlayer(uint32_t player);
    /* 0x4FF6E0 (stdcall, the object; ret 4): the object's start, run by Construct: resets the tables, visits every cell, takes the
       home position and cell from the player's first building and marks the records of the building chain (see the .cpp) */
    void Start();

private:
    uint32_t Slot2Search(uint32_t packed, util::DwordVector &vec);
    void VisitSetRecord(int32_t index, uint32_t key, uint16_t value);
    bool VisitNeighbourMarked(game::map::MapPosition pos) const;
    void VisitFlaggedInsert(uint32_t packed);
    void VisitNeighbours(uint32_t packed, uint32_t x, int32_t y);
    void RemoveListNodesWithId(uint32_t id);
};

}

static_assert(offsetof(game::ai::darktribe::CAIDarkTribe, player) == 0x04, "CAIDarkTribe layout");
static_assert(offsetof(game::ai::darktribe::CAIDarkTribe, width) == 0x08, "CAIDarkTribe layout");
static_assert(offsetof(game::ai::darktribe::CAIDarkTribe, height) == 0x0C, "CAIDarkTribe layout");
static_assert(offsetof(game::ai::darktribe::CAIDarkTribe, position) == 0x10, "CAIDarkTribe layout");
static_assert(offsetof(game::ai::darktribe::CAIDarkTribe, sourcePos) == 0x14, "CAIDarkTribe layout");
static_assert(offsetof(game::ai::darktribe::CAIDarkTribe, homeCell) == 0x18, "CAIDarkTribe layout");
static_assert(offsetof(game::ai::darktribe::CAIDarkTribe, cursor) == 0x1C, "CAIDarkTribe layout");
static_assert(offsetof(game::ai::darktribe::CAIDarkTribe, threshold) == 0x20, "CAIDarkTribe layout");
static_assert(offsetof(game::ai::darktribe::CAIDarkTribe, fewListEntries) == 0x24, "CAIDarkTribe layout");
static_assert(offsetof(game::ai::darktribe::CAIDarkTribe, cellChanged) == 0x25, "CAIDarkTribe layout");
static_assert(offsetof(game::ai::darktribe::CAIDarkTribe, cellWords) == 0x28, "CAIDarkTribe layout");
static_assert(offsetof(game::ai::darktribe::CAIDarkTribe, records) == 0x2028, "CAIDarkTribe layout");
static_assert(offsetof(game::ai::darktribe::CAIDarkTribe, blocks) == 0x2038, "CAIDarkTribe layout");
static_assert(offsetof(game::ai::darktribe::CAIDarkTribe, blockCounts) == 0x2048, "CAIDarkTribe layout");
static_assert(offsetof(game::ai::darktribe::CAIDarkTribe, search) == 0x2058, "CAIDarkTribe layout");
static_assert(offsetof(game::ai::darktribe::CAIDarkTribe, list) == 0x2068, "CAIDarkTribe layout");
static_assert(offsetof(game::ai::darktribe::CAIDarkTribe, cells) == 0x2074, "CAIDarkTribe layout");
static_assert(offsetof(game::ai::darktribe::CAIDarkTribe, cellSlots) == 0x2084, "CAIDarkTribe layout");
static_assert(sizeof(game::ai::darktribe::CAIDarkTribe) == 0x4084, "CAIDarkTribe size");
static_assert(sizeof(game::ai::darktribe::CAIDarkTribe::NodeList) == 0xC, "CAIDarkTribe::NodeList size");
static_assert(sizeof(game::ai::darktribe::CAIDarkTribe::ListNode) == 0xC, "CAIDarkTribe::ListNode size");

/* hook entry points (CAIDarkTribe.cpp): the calling conventions of the originals; each calls the member above */
bool CC_STDCALL S4R_CAIDarkTribe_Slot4(void *self, uint32_t kind); /* 0x4FF3B0 (slot 4, stdcall, ret 8) */
bool CC_STDCALL S4R_CAIDarkTribe_Slot5(void *self, uint32_t type); /* 0x4FF3E0 (slot 5, stdcall, ret 8) */
uint32_t CC_STDCALL S4R_CAIDarkTribe_FindBuildCell(void *self); /* 0x500C20 (stdcall, ret 4) */
uint32_t CC_STDCALL S4R_CAIDarkTribe_Slot3(void *self); /* 0x4FF320 (slot 3, stdcall, ret 4) */
uint32_t CC_STDCALL S4R_CAIDarkTribe_ListIdAt(void *self, int32_t index); /* 0x5005D0 (stdcall, ret 8) */
int32_t CC_STDCALL S4R_CAIDarkTribe_IndexOfValue(void *self, uint32_t value); /* 0x500460 (stdcall, ret 8) */
bool CC_STDCALL S4R_CAIDarkTribe_RecordSweep_500F30(void *self); /* 0x500F30 (stdcall, ret 4) */
void CC_THISCALL S4R_CAIDarkTribe_EraseCell_500EA0(void *cellsVector, uint32_t index); /* 0x500EA0 (thiscall on cells, ret 4) */
bool CC_STDCALL S4R_CAIDarkTribe_EntryFlagged(void *self, const void *entry); /* 0x501350 (stdcall, ret 8; self unused) */
uint32_t *CC_CDECL S4R_DwordCopy_5019D0(const uint32_t *first, const uint32_t *last, uint32_t *dest); /* 0x5019D0 (cdecl, returns the end of dest) */
void CC_THISCALL S4R_Vector_417E10(void *self, uint32_t a, uint32_t b); /* 0x417E10 (thiscall, ret 8: does nothing) */
bool CC_STDCALL S4R_CAIDarkTribe_HasMarkedNeighbour_5012D0(void *area, int32_t x, int32_t y); /* 0x5012D0 (stdcall, ret 0xC) */
void CC_STDCALL S4R_CAIDarkTribe_Visit_4FFC90(void *self, uint32_t packed); /* 0x4FFC90 (stdcall, ret 8) */
uint64_t CC_STDCALL S4R_CAIDarkTribe_Visit_4FFA10(void *self, uint32_t packed, uint32_t flagArg); /* 0x4FFA10 (stdcall, ret 0xC; the record in edx:eax) */
uint64_t CC_STDCALL S4R_CAIDarkTribe_Slot6_4FEF10(void *self, int32_t x, int32_t y, uint32_t flagArg); /* 0x4FEF10 (slot 6, stdcall, ret 0x10) */
uint32_t CC_STDCALL S4R_CAIDarkTribe_NeighbourFlagCount(uint32_t unused, int32_t x, int32_t y); /* 0x5013A0 (stdcall, ret 0xC) */
void CC_CDECL S4R_CopyDwordIfSet_501A00(uint32_t *dst, const uint32_t *src); /* 0x501A00 (cdecl: if dst, *dst = *src) */
void CC_STDCALL S4R_CAIDarkTribe_VectorRemoveAt_5004D0(void *self, int32_t index); /* 0x5004D0 (stdcall, ret 8) */
void CC_THISCALL S4R_CAIDarkTribe_ListStub_501720(void *self, uint32_t unusedA, uint32_t unusedB); /* 0x501720 (ret 8, empty) */
void CC_THISCALL S4R_CAIDarkTribe_ListErase_501730(void *self, uint32_t *outNext, uint32_t *node); /* 0x501730 (ret 8) */
uint32_t *CC_THISCALL S4R_CAIDarkTribe_ListPopFront_501770(uint32_t *headSlot, uint32_t *outNode, uint32_t unused); /* 0x501770 (ret 8) */
void *CC_THISCALL S4R_CAIDarkTribe_NodeList_Construct_501660(void *self, const uint8_t *allocByte); /* 0x501660 (thiscall, ret 4; returns self) */
void CC_STDCALL S4R_CAIDarkTribe_BaseReset_4FF920(void *self); /* 0x4FF920 (stdcall, ret 4) */
void CC_THISCALL S4R_CAIDarkTribe_Teardown_4FECF0(void *self); /* 0x4FECF0 (thiscall, ret 0) */
void CC_THISCALL S4R_CAIDarkTribe_ReleaseMembers_4FEBB0(void *self); /* 0x4FEBB0 (thiscall on this + 0x28, ret 0) */
void CC_STDCALL S4R_CAIDarkTribe_Slot0_4FEED0(void *self); /* 0x4FEED0 (slot 0, stdcall, ret 4) */
void CC_STDCALL S4R_CAIDarkTribe_Slot1_4FEEF0(void *self); /* 0x4FEEF0 (slot 1, stdcall, ret 4): the teardown wrapper */
void CC_STDCALL S4R_CAIDarkTribe_ExpandFrontier_500700(void *self); /* 0x500700 (stdcall, ret 4) */
void CC_STDCALL S4R_CAIDarkTribe_RequestManakopterHall_5014D0(void *self); /* 0x5014D0 (stdcall, ret 4) */
void CC_THISCALL S4R_CAIDarkTribe_CopyTail_5016E0(void *self, uint32_t *dest, uint32_t *begin); /* 0x5016E0 (thiscall, ret 8) */
bool CC_STDCALL S4R_CAIDarkTribe_IsNeighbourOffset_501410(uint32_t unusedA, int32_t x, int32_t y, int32_t tx, int32_t ty); /* 0x501410 (stdcall, ret 0x14) */
uint32_t CC_STDCALL S4R_CAIDarkTribe_EntryByteSum(void *unused, const uint8_t *entry); /* 0x501380 (stdcall, ret 8) */
int32_t CC_STDCALL S4R_CAIDarkTribe_IndexOfId(void *self, uint32_t value); /* 0x500600 (stdcall, ret 8) */
int32_t CC_STDCALL S4R_CAIDarkTribe_NearestEntry(void *self); /* 0x500910 (stdcall, ret 4) */
uint32_t CC_STDCALL S4R_CAIDarkTribe_Slot2_4FF040(void *self, uint32_t packed); /* 0x4FF040 (slot 2, stdcall, ret 8) */
bool CC_STDCALL S4R_CAIDarkTribe_ScanBlockCells_500AA0(uint32_t unusedArg1, uint32_t blockX, uint32_t blockY, uint32_t unusedArg4, util::DwordVector *vec); /* 0x500AA0 (stdcall, ret 0x14) */
int32_t CC_STDCALL S4R_CAIDarkTribe_CellWordMinus1_500330(void *self, uint32_t pos); /* 0x500330 (stdcall, ret 8) */
bool CC_STDCALL S4R_CAIDarkTribe_CellHasWord_500310(void *self, uint32_t pos); /* 0x500310 (stdcall, ret 8) */
int32_t CC_STDCALL S4R_CAIDarkTribe_BlockIndexOfWord_4FF5B0(void *self, int32_t x, int32_t y); /* 0x4FF5B0 (stdcall, ret 0xC) */
int32_t CC_STDCALL S4R_CAIDarkTribe_BlockIndexOfSlot_4FF560(void *self, int32_t x, int32_t y); /* 0x4FF560 (stdcall, ret 0xC) */
int32_t CC_STDCALL S4R_CAIDarkTribe_BlockIndexOfValue_4FF5F0(void *self, int32_t x, int32_t y); /* 0x4FF5F0 (stdcall, ret 0xC) */
int32_t CC_STDCALL S4R_CAIDarkTribe_BlockRecordFlagIs4_4FF630(void *self, int32_t x, int32_t y); /* 0x4FF630 (stdcall, ret 0xC) */
int32_t CC_STDCALL S4R_CAIDarkTribe_BlockRecordFlagIs1Or2_4FF4D0(void *self, int32_t x, int32_t y); /* 0x4FF4D0 (stdcall, ret 0xC) */
void CC_STDCALL S4R_CAIDarkTribe_Start_4FF6E0(void *self); /* 0x4FF6E0 (stdcall, ret 4) */
uint32_t CC_THISCALL S4R_CAIDarkTribe_RecordCount_501640(game::ai::darktribe::CAIDarkTribe::CellRecordVector *self); /* 0x501640 (thiscall, no arguments) */
void CC_STDCALL S4R_CAIDarkTribe_RemoveKeyed_500640(void *self, uint32_t key); /* 0x500640 (stdcall, ret 8) */
bool CC_STDCALL S4R_CAIDarkTribe_SetRecord_5001D0(void *self, int32_t index, const uint8_t *record); /* 0x5001D0 (stdcall, ret 0xC) */
void CC_THISCALL S4R_CAIDarkTribe_AppendRecord_500180(void *self, const uint64_t *record); /* 0x500180 (thiscall, ret 4) */
void CC_STDCALL S4R_CAIDarkTribe_RemoveRecord_500260(void *self, int32_t index); /* 0x500260 (stdcall, ret 8) */
game::ai::darktribe::CAIDarkTribe *CC_THISCALL S4R_CAIDarkTribe_Construct_4FE9A0(game::ai::darktribe::CAIDarkTribe *self, uint32_t player); /* 0x4FE9A0 (thiscall, ret 4) */
bool CC_STDCALL S4R_CAIDarkTribe_NoObjectNear_5011E0(void *self, int32_t x, int32_t y); /* 0x5011E0 (stdcall, ret 0xC) */
game::ai::darktribe::CAIDarkTribe *CC_STDCALL S4R_CAIDarkTribe_Create_501460(const uint32_t *key); /* 0x501460 (stdcall, ret 4; returns the object) */
game::ai::darktribe::CAIDarkTribe *CC_STDCALL S4R_CAIDarkTribe_CreateForPlayer_4FEE60(uint32_t player); /* 0x4FEE60 (stdcall, ret 4; returns the object) */
void CC_STDCALL S4R_CAIDarkTribe_RemoveIndex_500360(void *self, int32_t index); /* 0x500360 (stdcall, ret 8) */
int32_t CC_STDCALL S4R_CAIDarkTribe_IndexOfVectorValue_500560(void *self, uint32_t value); /* 0x500560 (stdcall, ret 8) */
util::DwordVector *CC_THISCALL S4R_CAIDarkTribe_CellsConstruct_4FEAD0(util::DwordVector *self); /* 0x4FEAD0 (thiscall, no arguments; ret 0; returns self; CAIDarkTribeCells.cpp) */
uint32_t CC_THISCALL S4R_CAIDarkTribe_RecordsInsertN_501780(uint8_t *vec, uint8_t *pos, uint32_t count, const uint8_t *value); /* 0x501780 (thiscall, ret 0xC; CAIDarkTribeRecords.cpp) */

#endif
