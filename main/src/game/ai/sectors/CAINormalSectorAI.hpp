/* game/ai/CAINormalSectorAI.hpp - CAINormalSectorAI (vtable 0x5F7324): the normal AI of one sector. Its Load and Save call the
   CAISectorAI Load and Save (0x5101D0 and 0x510270) on the same object, which lays out the object up to +0x108, and then load
   or save twenty-five embedded sub-objects at offsets from +0x108 to +0xD28. Rebuilt: Load (slot 5, 0x512E80) and Save (slot 6,
   0x513070), both stdcall with the object and the stream (ret 8). The other slots stay original: 0 (0x510410),
   2 (0x5104C0), 3 (0x5104E0). Slot 4 (0x512CD0) is rebuilt as ScalarDtor: it runs DtorBody (0x512CF0), which destroys the
   child array (ChildArray::Destroy, 0x513F40) and the sub-objects, then the base body 0x5104F0. The SEH frame of the original is not kept.
   Slot 1 (0x513BF0) is rebuilt as a stdcall member with the object as its one argument (ret 4).    Slot 7 (0x5134A0) is rebuilt as a thiscall member with four arguments (ret 0x10): it pushes a 16-byte record onto the object's own
   vector at +0x10 and onto each child's vector at +0x18. Slot 8 (0x513DE0, a debug dump) is rebuilt as a thiscall member with no arguments. Slot 9 (0x512CC0, returns true) is rebuilt
   as a thiscall member with no arguments. Slot 10 (0x5136E0) is rebuilt as a thiscall member with one record argument. The sub-objects' own code stays original. It derives from CAISectorAI (the constructor 0x512650 calls
   0x510130 first). Namespace game::ai. */
#ifndef S4R_CAINORMALSECTORAI_HPP
#define S4R_CAINORMALSECTORAI_HPP

#include "msvc6.h"
#include "game/ai/sectors/CAISectorAI.hpp"
#include "game/ai/agents/SAISquadList.hpp"

namespace io::stream {
class CMemStream;
}

namespace game::ai::agents {
class CAIAgentAttack;
}

namespace game::ai::sectors {
class CAINormalSectorAI : public CAISectorAI {
public:
    /* the logic of the hook entries below (each S4R_ function is a thunk to its member) */
    void Load(io::stream::CMemStream &stream);                                             /* 0x512E80 (slot 5), ret 8 */
    void Save(io::stream::CMemStream &stream);                                             /* 0x513070 (slot 6), ret 8 */
    bool Slot9();                                                                          /* 0x512CC0 (slot 9), ret 0: returns true */
    void Slot8();                                                                          /* 0x513DE0 (slot 8), ret 0: a debug dump */
    void Slot1();                                                                          /* 0x513BF0 (slot 1), stdcall, ret 4: a child step */
    void Slot7(uint32_t a, uint32_t b, uint32_t c, uint32_t d);                           /* 0x5134A0 (slot 7), thiscall, ret 0x10: a record push */
    CAINormalSectorAI *ScalarDtor(uint32_t flags);                                      /* 0x512CD0 (slot 4, thiscall, ret 4) */
    void DtorBody();                                                                     /* 0x512CF0: thiscall, no argument, ret 0 */
    /* 0x510330 (cdecl, two arguments: the secondary base of the player's AI and a flag; ret 0): the factory of a sector AI (the
       new block of 0x159C bytes and the constructor 0x512650). Returns the constructor's eax, or null. See the .cpp. */
    static CAINormalSectorAI *Create(void *secondary, uint32_t flag);
    /* 0x512650 (thiscall, two stack arguments: the secondary base of the player's AI and a packed position; ret 8; returns
       this): the constructor. The base constructor 0x510130, the parts and agents in place, the vptr, the agents' registration
       (0x513260), the fifteen task forces of items and, for a position above zero, the sector's cell and 0x513B80. */
    CAINormalSectorAI *Construct(void *secondary, int32_t packedPos);
    bool Slot10(const uint32_t *record);                                                   /* 0x5136E0 (slot 10), ret 4: a record dispatch */
    /* 0x513E90 (thiscall, one argument: the entry, ret 4): orders an entry to the sector's cell (subtype 3, slot 8 order at the
       packed cell position, and the scheduler key of the embedded agent kPart C14 when the timer is due). Callers: the moving
       home and suicide missions ticks and the attack agent's node lists. */
    void OrderEntryToCell(taskforce::CAITaskForce &entry);

    /* 0x5108A0 (thiscall, two stack arguments: the object id and the out pointer (three dwords), ret 8): CellTally. The path cost
       from the object's packed position (0x508AB0) to the cell of this sector (+0xFC << 16 + +0xF8) with the owner (+0xC of the
       object at kSectorRef) as the mode. When the cost is positive, out[0] is its negation, out[1] is the negated sum of
       RangeTally::CountLinked[3] and RangeTally::Count[5] at the object's tile with radius 0x20, and out[2] is the weight sum of
       WeightPolynomials at the tile's block; the result is true. Otherwise the three dwords are -1 and the result is false. */
    bool CellTally(uint32_t id, uint32_t *out);

    /* 0x512530 (thiscall, no arguments; ret 0): CollectSectorObjects. For the sector number (kSectorNumber) it walks the objects of
       a kind-12 record starting from the key at +0xD8C (when the owner's team differs from the key's owner team) or from the
       cursor at +0xD74 (Begin), keeps up to ten objects, and for each object in this sector with the flag 25 set calls CellTally;
       when that succeeds the three values go to the keyed lists at +0x420, +0x5AC and +0x738 (Insert). */
    void CollectSectorObjects();
    /* 0x513CC0 (thiscall, one stack argument: the entry, ret 4): ChooseMissionTarget, the mission check of the suicide missions
       agent. Returns the target object id, or 0. */
    int32_t ChooseMissionTarget(taskforce::CAITaskForce &entry);
    /* 0x513A80 (thiscall, no argument, ret 0): PruneChildren. Each child whose PairIsValid is false is destroyed (its slot 0), the
       last child moves into its index, and the index does not advance; the others are kept. */
    void PruneChildren();
    /* 0x5139F0 (thiscall, one stack argument: the key, ret 4): the index of the first child whose key04 is the key, or -1 */
    int32_t FindChild(uint32_t key);
    /* 0x513970 (thiscall, one stack argument: the key, ret 4): true when FindChild finds the key (the same search) */
    bool HasChild(uint32_t key);
    /* 0x513A20 (thiscall, one stack argument: the key, ret 4): removes the child FindChild finds: its slot 0 (a static deleting
       helper that takes the child) runs on it, the last child moves into its place and the tail is nulled. Returns false when
       no child has the key. */
    bool RemoveChild(uint32_t key);
    /* 0x5139B0 (thiscall, one stack argument: the key, ret 4): OwnsSectorStrongly. True when the sector of the key has the owner
       of the object at kSectorRef (its player at +0xC) and the Word24(1) of that sector is 5 or more. */
    bool OwnsSectorStrongly(uint32_t key);
    /* 0x513B00 (thiscall, two stack arguments: the key and the value, ret 8): AddChild. Nothing happens unless SerialMatches holds
       for the pair, the key is not yet a child after PruneChildren, the sector of the key is this object's sector number
       (kSectorNumber) and OwnsSectorStrongly holds. Then the child made by 0x507D00 (CAIEcoSectorAIEx::Create) is appended. */
    void AddChild(uint32_t key, uint32_t value);
    /* 0x510E90 (thiscall, three stack arguments: the node, value, count; ret 0xC; defined in CAINormalSectorAI_GiveTarget.cpp):
       gives a squad node its target. The node's virtual slot 4 is read for the keys 2, 3, 4 and 5; the counts at +0xC of the
       objects at this+0x28, +0x2C, +0x30 and +0x34 are read after those; AssignToNode (0x510D90) runs for the node with keys 2 and 3
       and with key 4, and TakeNode (0x510CD0, CAISectorAI) runs with key 5. The owner's list fields are not named yet. */
    void GiveNodeTarget(void *node, uint32_t value, uint32_t count);

    /* 0x5123B0 (thiscall, no arguments, ret 0; returns al): DefenceEvaluation, defined in CAINormalSectorAI_DefenceEvaluation.cpp.
       Walks the buildings of the kind cursor (kKindCursor) for the sector number (+0x104). Returns true when the cursor had no
       current object on entry. */
    bool DefenceEvaluation();
    /* 0x513290 (thiscall, four stack arguments: the record a, b, c, d; ret 0x10): PushRecordToChildren. The record is pushed
       (PushBack) onto the record vector of each child in kChildren, in child order; nothing when the child count is not positive. */
    void PushRecordToChildren(uint32_t a, uint32_t b, uint32_t c, uint32_t d);
    /* 0x513260 (thiscall, four stack arguments: the agent, its number, a, b; ret 0x10): RegisterAgent (the name is a guess). The
       agent's owner becomes this sector AI (CAIAgentEvalDefence::SetOwner, 0x5057D0), then the scheduler at the object of
       kSectorRef + 0x1C takes the agent with the three numbers (0x503240, not rebuilt). The constructor calls it for thirteen agents. */
    void RegisterAgent(void *agent, uint32_t number, uint32_t a, uint32_t b);
    /* 0x5122E0 (thiscall, one stack argument: the object id; ret 4): DefencePair (CAINormalSectorAI_DefencePair.cpp). Pairs the object
       with a partner from the towers list (TakeNode with kind 2, limit 9999). The result in eax differs per exit and no caller reads it. */
    void DefencePair(uint32_t id);
    /* 0x510970 (thiscall, three stack arguments: the packed position, the list index, a flag byte; ret 0xC; defined in
       CAINormalSectorAI_DefencePair.cpp): gives items[listIndex] the nearest member of the subtype-5 task forces of group.lists[2].
       With a non-zero flag nothing happens when that list already has members. */
    void TakeNearestForList(uint32_t packedPos, uint32_t listIndex, uint8_t onlyIfEmpty);
    /* 0x510A50 (thiscall, one stack argument: the packed position; ret 4; defined in CAINormalSectorAI_DefencePair.cpp): the
       direction with the most own land around the position, and a cell of this sector six steps that way; the position itself
       when there is none. The name is a guess. */
    uint32_t DefencePosition(uint32_t packedPos) const;

    /* the kind cursor (CBuildingKindCursor, 0x24 bytes) used by DefenceEvaluation; its found object is at +0x18 */
    enum : uint32_t {
        kKindCursor = 0xD50
    };

    /* the offsets of the embedded sub-objects (each one's first dword is its vtable pointer): group 1 (Load through vtable
       slot 0, Save through slot 1) and group 2 (Load through slot 3, Save through slot 4) */
    enum : uint32_t {
        kPart108 = 0x108, kPart294 = 0x294, kPart420 = 0x420, kPart5AC = 0x5AC,
        kPart738 = 0x738, kPart8C4 = 0x8C4, kPart914 = 0x914, kPart964 = 0x964,
        kPart9B4 = 0x9B4, kPartA04 = 0xA04, kPartA54 = 0xA54, kPartAA4 = 0xAA4,
        kPartAF4 = 0xAF4, kPartB44 = 0xB44, kPartB70 = 0xB70, kPartB98 = 0xB98,
        kPartBC0 = 0xBC0, kPartBE8 = 0xBE8, kPartC14 = 0xC14, kPartC3C = 0xC3C,
        kPartC84 = 0xC84, kPartCB0 = 0xCB0, kPartCD8 = 0xCD8, kPartD00 = 0xD00,
        kPartD28 = 0xD28
    };

    /* the fields used by the rebuilt Slot10 (offsets; the rest of the layout is not settled) */
    enum : uint32_t {
        kSectorRef = 0x004,     /* a pointer to an object whose +0x0C is compared (record type 3) */
        kPart5C = 0x05C,        /* an embedded object, called as this (0x514CD0, record type 28) */
        kCount9C0 = 0x9C0,      /* a dword: the count that gates record type 28 */
        kListHead9C4 = 0x9C4,   /* a pointer to a linked list of records, each with its code at +0 and next at +0x10 */
        kCB4 = 0xCB4,           /* a dword compared in the tail of record type 28 */
        kCB8 = 0xCB8,           /* a dword added to the global counter in the tail of record type 28 */
        kCB0Ptr = 0xCC4,       /* a pointer at +0x14 of the embedded object kPartCB0 */
        kBaseX = 0x0F8,         /* a dword: the base x of the sector (slot 8) */
        kBaseY = 0x0FC,         /* a dword: the base y of the sector (slot 8) */
        kSectorNumber = 0x104,  /* a dword: the sector number (slot 8) */
        kReservoirs = 0x020,    /* kReservoirCount pointers to reservoirs (4 bytes each), each with its count at +0x0C */
        kReservoirCount = 15,
        kEntries10 = 0x010,     /* a vector of Entries16 (begin +4, end +8, storage end +0xC): the object's own record list (Slot7) */
        kChildCount = 0xD98,    /* a dword: the count of the child pointers at kChildren */
        kChildren = 0xD9C       /* an array of child pointers (4 bytes each) */
    };

    /* the fields used by OrderEntryToCell (0x513E90): the cell is (+0xFC << 16) + +0xF8, the timer is +0xC1C plus the game
       counter and is set when it is below +0xC18; the scheduler is the pointer at +0x14 of the embedded agent kPart C14 */
    enum : uint32_t {
        kOrderedSubtype = 3,        /* the subtype an entry gets when it is ordered to the cell */
        kOwnerTimerLimit = 0xC18,   /* a dword: the limit of the owner's timer */
        kOwnerTimer = 0xC1C,        /* a dword: the owner's timer base, added to the game counter */
        kPartC14Scheduler = 0xC28   /* a pointer: the scheduler of the agent at kPartC14 (the agent's +0x14) */
    };

    /* a 16-byte record: the four dwords Slot7 pushes */
    struct Entry16 {
        uint32_t a;
        uint32_t b;
        uint32_t c;
        uint32_t d;
    };
    /* a vector of Entry16 (the original's std::vector layout: begin +4, end +8, storage end +0xC) */
    struct Entries16 {
        uint32_t pad0;
        Entry16 *begin;
        Entry16 *end;
        Entry16 *cap;
    };
    /* a child record of the kChildren array: only the fields Slot1 and Slot7 touch (the rest of the layout is not settled) */
    struct ChildRecord {
        uint32_t vptr;          /* +0x00 */
        uint32_t key04;         /* +0x04: the key FindChild compares with its argument (the child's player, see CAISectorAI::player) */
        uint32_t value08;       /* +0x08: the second key of PairIsValid (the value the child is checked against) */
        uint32_t pad0C[2];
        uint32_t field14;       /* +0x14: zeroed on the flagged path of Slot1 */
        Entries16 entries;      /* +0x18: the child's record vector (Slot1 empties it, Slot7 pushes to it) */
        /* 0x507E10 (thiscall, no argument, ret 0): the child is kept while 0x509790(key04, value08) is true (a cdecl test of the
           two keys, not named yet) */
        bool PairIsValid() const;
    };
    /* the count and the pointers of the kChildren array: the count at kChildCount, the first pointer at kChildren (the rest follow) */
    struct ChildArray {
        int32_t count;          /* +0x00 */
        uint32_t first;         /* +0x04: the first pointer; the others follow it */
        ChildRecord **Items() { return reinterpret_cast<ChildRecord **>(&first); }
        void Destroy();         /* 0x513F40: thiscall, no argument, ret 0: the child destructors, then count = 0 */
    };
    /* the MSVC6 vector insert at the end, for one Entry16 (static: the vector is a parameter) */
    static void PushBack(Entries16 &v, const Entry16 &e);

    /* an embedded task force without the base's last field: the sector keeps them 0x50 bytes apart, and CAITaskForce is 0x54 */
    struct Part {
        uint8_t bytes[0x50];
        taskforce::CAITaskForce &TaskForce() { return *reinterpret_cast<taskforce::CAITaskForce *>(this); }
    };

    /* the fields after the base (the vtable is 0x5F7324); only those the agents use are named */
    agents::SAISquadList squadLists[5];  /* +0x108: the squad tick's value lists, 0x18C bytes each */
    uint8_t  pad8C4[0x914 - 0x8C4];
    Part     geologists;             /* +0x914: the geologist agent's settlers */
    Part     intruders;              /* +0x964: the intruder combat agent's settlers */
    Part     part9B4;                /* +0x9B4 */
    Part     towers;                 /* +0xA04: the tower occupation agent's list */
    Part     pioneers;               /* +0xA54: the pioneer agent's settlers */
    Part     partAA4;                /* +0xAA4 */
    uint8_t  attackAgent[0x50];      /* +0xAF4: the embedded attack agent (0x503540) */
    uint8_t  padB44[0xB6C - 0xB44];
    int32_t  valueB6C;               /* +0xB6C: +0x28 of the agent at +0xB44; the squads' second order needs 2 or more */
    uint8_t  padB70[0xCAC - 0xB70];
    int32_t  valueCAC;               /* +0xCAC: +0x28 of the recruitment agent at +0xC84, set by the squads agent */

    agents::SAISquadList &SquadList(uint32_t index) { return squadLists[index]; }
    agents::CAIAgentAttack &AttackAgent() { return *reinterpret_cast<agents::CAIAgentAttack *>(attackAgent); }
};
}

static_assert(offsetof(game::ai::sectors::CAINormalSectorAI, squadLists) == 0x108, "CAINormalSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAINormalSectorAI, geologists) == 0x914, "CAINormalSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAINormalSectorAI, intruders) == 0x964, "CAINormalSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAINormalSectorAI, towers) == 0xA04, "CAINormalSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAINormalSectorAI, pioneers) == 0xA54, "CAINormalSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAINormalSectorAI, attackAgent) == 0xAF4, "CAINormalSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAINormalSectorAI, valueB6C) == 0xB6C, "CAINormalSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAINormalSectorAI, valueCAC) == 0xCAC, "CAINormalSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAINormalSectorAI::ChildRecord, key04) == 0x04, "ChildRecord layout");
static_assert(offsetof(game::ai::sectors::CAINormalSectorAI::ChildRecord, value08) == 0x08, "ChildRecord layout");
static_assert(offsetof(game::ai::sectors::CAINormalSectorAI::ChildRecord, field14) == 0x14, "ChildRecord layout");
static_assert(offsetof(game::ai::sectors::CAINormalSectorAI::ChildRecord, entries) == 0x18, "ChildRecord layout");
static_assert(offsetof(game::ai::sectors::CAINormalSectorAI::Entries16, end) == 0x08, "Entries16 layout");
static_assert(sizeof(game::ai::sectors::CAINormalSectorAI::Entry16) == 16, "Entry16 size");
static_assert(offsetof(game::ai::sectors::CAINormalSectorAI::ChildArray, first) == 0x04, "ChildArray layout");

/* hook entry points (the rebuilt code of CAINormalSectorAI.cpp; stdcall with the object and the stream, ret 8) */
void CC_STDCALL S4R_CAINormalSectorAI_Load(game::ai::sectors::CAINormalSectorAI *self, io::stream::CMemStream *stream); /* 0x512E80 (slot 5) */
void CC_STDCALL S4R_CAINormalSectorAI_Save(game::ai::sectors::CAINormalSectorAI *self, io::stream::CMemStream *stream); /* 0x513070 (slot 6) */
void CC_THISCALL S4R_CAINormalSectorAI_Slot8(game::ai::sectors::CAINormalSectorAI *self);                                  /* 0x513DE0 (slot 8, ret 0) */
bool CC_THISCALL S4R_CAINormalSectorAI_Slot9(game::ai::sectors::CAINormalSectorAI *self);                                  /* 0x512CC0 (slot 9, ret 0) */
game::ai::sectors::CAINormalSectorAI *CC_THISCALL S4R_CAINormalSectorAI_Construct(game::ai::sectors::CAINormalSectorAI *self, void *secondary, int32_t packedPos); /* 0x512650 (ret 8) */
void CC_STDCALL S4R_CAINormalSectorAI_Slot1(game::ai::sectors::CAINormalSectorAI *self);                                  /* 0x513BF0 (slot 1, ret 4) */
void CC_THISCALL S4R_CAINormalSectorAI_Slot7(game::ai::sectors::CAINormalSectorAI *self, uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* 0x5134A0 (slot 7, ret 0x10) */
game::ai::sectors::CAINormalSectorAI *CC_THISCALL S4R_CAINormalSectorAI_ScalarDtor(game::ai::sectors::CAINormalSectorAI *self, uint32_t flags); /* 0x512CD0 (slot 4, ret 4) */
void CC_THISCALL S4R_CAINormalSectorAI_ChildArray_Destroy(game::ai::sectors::CAINormalSectorAI::ChildArray *self); /* 0x513F40 (thiscall, ret 0) */
void CC_THISCALL S4R_CAINormalSectorAI_OrderEntryToCell(game::ai::sectors::CAINormalSectorAI *self, game::ai::taskforce::CAITaskForce *entry); /* 0x513E90 (thiscall, ret 4) */
bool CC_THISCALL S4R_CAINormalSectorAI_CellTally(game::ai::sectors::CAINormalSectorAI *self, uint32_t id, uint32_t *out); /* 0x5108A0 (thiscall, ret 8) */
void CC_THISCALL S4R_CAINormalSectorAI_CollectSectorObjects(game::ai::sectors::CAINormalSectorAI *self); /* 0x512530 (thiscall, ret 0) */
int32_t CC_THISCALL S4R_CAINormalSectorAI_ChooseMissionTarget(game::ai::sectors::CAINormalSectorAI *self, game::ai::taskforce::CAITaskForce *entry); /* 0x513CC0 (thiscall, ret 4) */
int32_t CC_THISCALL S4R_CAINormalSectorAI_FindChild(game::ai::sectors::CAINormalSectorAI *self, uint32_t key); /* 0x5139F0 (thiscall, ret 4) */
bool CC_THISCALL S4R_CAINormalSectorAI_RemoveChild(game::ai::sectors::CAINormalSectorAI *self, uint32_t key); /* 0x513A20 (thiscall, ret 4) */
bool CC_THISCALL S4R_CAINormalSectorAI_OwnsSectorStrongly(game::ai::sectors::CAINormalSectorAI *self, uint32_t key); /* 0x5139B0 (thiscall, ret 4) */
void CC_THISCALL S4R_CAINormalSectorAI_AddChild(game::ai::sectors::CAINormalSectorAI *self, uint32_t key, uint32_t value); /* 0x513B00 (thiscall, ret 8) */
bool CC_THISCALL S4R_CAINormalSectorAI_HasChild(game::ai::sectors::CAINormalSectorAI *self, uint32_t key); /* 0x513970 (thiscall, ret 4) */
void CC_THISCALL S4R_CAINormalSectorAI_PruneChildren(game::ai::sectors::CAINormalSectorAI *self); /* 0x513A80 (thiscall, ret 0) */
void CC_THISCALL S4R_CAINormalSectorAI_GiveNodeTarget(game::ai::sectors::CAINormalSectorAI *self, void *node, uint32_t value, uint32_t count); /* 0x510E90 (thiscall, ret 0xC) */
bool CC_THISCALL S4R_CAINormalSectorAI_ChildRecord_PairIsValid(const game::ai::sectors::CAINormalSectorAI::ChildRecord *self); /* 0x507E10 (thiscall, ret 0) */
bool CC_THISCALL S4R_CAINormalSectorAI_Slot10(game::ai::sectors::CAINormalSectorAI *self, const uint32_t *record);         /* 0x5136E0 (slot 10, ret 4) */
game::ai::sectors::CAINormalSectorAI *CC_CDECL S4R_CAINormalSectorAI_Create(void *secondary, uint32_t flag); /* 0x510330 (cdecl, ret 0) */
bool CC_THISCALL S4R_CAINormalSectorAI_DefenceEvaluation(game::ai::sectors::CAINormalSectorAI *self); /* 0x5123B0 (thiscall, ret 0; returns al) */
void CC_THISCALL S4R_CAINormalSectorAI_DefencePair(game::ai::sectors::CAINormalSectorAI *self, uint32_t id); /* 0x5122E0 (thiscall, ret 4) */
void CC_THISCALL S4R_CAINormalSectorAI_TakeNearestForList(game::ai::sectors::CAINormalSectorAI *self, uint32_t packedPos, uint32_t listIndex, uint32_t onlyIfEmpty); /* 0x510970 (thiscall, ret 0xC) */
uint32_t CC_THISCALL S4R_CAINormalSectorAI_DefencePosition(const game::ai::sectors::CAINormalSectorAI *self, uint32_t packedPos); /* 0x510A50 (thiscall, ret 4) */
void CC_THISCALL S4R_CAINormalSectorAI_PushRecordToChildren(game::ai::sectors::CAINormalSectorAI *self, uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* 0x513290 (thiscall, ret 0x10) */
void CC_THISCALL S4R_CAINormalSectorAI_RegisterAgent(game::ai::sectors::CAINormalSectorAI *self, void *agent, uint32_t number, uint32_t a, uint32_t b); /* 0x513260 (thiscall, ret 0x10) */

#endif
