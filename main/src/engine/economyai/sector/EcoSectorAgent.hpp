/*
 * EcoSectorAgent.hpp - an object of EconomyAI.dll. Note: the "vtable 0x1981609C slot N" numbers below are not one class:
 * 0x1981609C is a table of 11 pure virtual slots and the higher indices run on into the six-slot tables of several record
 * classes (slot 32 is slot 3 of 0x19816110, 44 is slot 3 of 0x19816140, 88 and 89 are slots 2 and 3 of 0x198161F4, 113 and
 * 114 are slots 4 and 5 of 0x19816250). The functions are still members of this one merged view. The class name is a guess: the object owns an EcoSectorStorage (+0x28), keeps a list of budget
 * estimates (its key at +0x2C is an EcoAllocatedRecord, see UpdateEntries) and chooses a planning action per call (ChooseAction).
 * Its other fields are named from their use in the two functions below; the constructor and the other virtual slots are not
 * ported. The vector at +0x30 holds 12-byte entries; the dword at +0x30 is also compared as a mode by ChooseAction.
 * The field at +0x44 is the first dword of the vector at +0x40 (UpdateEntries) and a packed point (x low, y high) in
 * ChooseAction; both readings are in the listings and are kept as they are.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSECTORAGENT_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSECTORAGENT_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoAllocatedRecord;
class EcoSectorStorage;

class EcoSectorAgent {
public:
    /* vtable address of this class (the constructor is not ported; the table is the original's) */
    static constexpr uintptr_t kVtableAddress = 0x1981609Cu;

    /* one entry of the 12-byte vectors (+0x30 and +0x40): the fields the code reads */
    struct Entry {
        uint32_t unknownAt00;   /* +0x00: not read */
        int16_t valueAt04;      /* +0x04: the amount C of the estimate built from the entry (guess) */
        int16_t xAt06;          /* +0x06: x of the entry's point (signed 16 bit) */
        int16_t yAt08;          /* +0x08: y of the entry's point (signed 16 bit) */
        int16_t unknownAt0A;    /* +0x0A: not read */
    };

    /* a vc6 std::vector of entries, as the eco manager's slots 45 and 62 fill it (game::ecosector::CEcoTripleList) */
    struct EntryVector {
        uint32_t unknown00;     /* +0x00: not read */
        Entry *begin;           /* +0x04 */
        Entry *end;             /* +0x08 */
        Entry *capacityEnd;     /* +0x0C */
    };

    /* 0x19804B10 (thiscall, no arguments; ret 0; returns al): finds the kind 6 record of the storage, then either adds budget
     * estimates for the entries of the vectors (+0x44 first when the flag at +0x70 is set, else +0x34) or, when both vectors are
     * empty, selects a planning action from the state at +0x58 with the evaluator's slots 63 and 47. The exception frame of the
     * original is not reproduced. */
    bool UpdateEntries();

    /* 0x19806060 (thiscall, no arguments; ret 0; returns al): the planning step. Uses the kind 3 record of the storage (goal
     * slots), the timer at +0x6C, the counter at +0x38, the packed point at +0x44 and the state at +0x54 (a case table of 43
     * states with 11 cases, see the .cpp). Returns true only for the cases that succeed. The original's local byte copied
     * from [esp+0xF] is never read and is not kept. */
    bool ChooseAction();

    /* 0x19806E80 (thiscall, no arguments; ret 0; returns false in al; vtable slot 88 of 0x1981609C): rebuilds the cell
     * records of the storage for key2C: fills a cell list from the storage, sums the weights with 0x1980CBF0, adds demand
     * records, and inserts rate records into the owned object (state54). Name is a guess. Defined in
     * EcoSectorAgent_RecomputeCellRecords.cpp. */
    bool RecomputeCellRecords();

    /* 0x19808E90 (virtual slot 113 of 0x1981609C; thiscall, no arguments; ret 0; returns al): true when the mode at +0x30 is not 1;
     * otherwise evaluator slot 4 (key2C) runs, phase14 becomes 3 and false is returned. See EcoSectorAgent_Checks.cpp. */
    bool StepEvaluatorWhenModeIsOne();

    /* 0x19808EC0 (virtual slot 114 of 0x1981609C; thiscall, no arguments; ret 0; returns al = 0): when the storage's id lists do not
     * contain key2C, evaluator slot 4 runs and phase14 becomes 3. */
    bool StepEvaluatorWhenKeyUnlisted();

    /* 0x19804300 (thiscall, no arguments; ret 0; returns al = 1): vtable slot 44 of 0x1981609C. One step of the state machine
     * kept at +0x38 (states 1..7): calls the evaluator (slot 25 or 69) or the storage's ReplaceKind2Keys, then sets the next
     * state. The name is a guess. */
    bool RunStateStep();

    /* 0x19807560 (thiscall, no arguments; ret 0; returns al = 1): vtable slot 89 of 0x1981609C. Adds an EcoGoalPlan to the storage
     * unless the storage holds a kind 7 node; the record's AddRecord result goes to +0x20. The name is a guess. */
    bool AddGoalPlanWithoutKindSeven();

    /* 0x19805DF0 (thiscall, one argument: the key; ret 4; returns eax): the economy object's lookup with the storage kind, the key and
     * the threshold given by the evaluator's slot 73. The name is a guess. */
    int32_t LookupKindEntry(int32_t key);

    /* 0x19806930 (thiscall, no arguments; ret 0; returns eax): the production row of (kind, state54) gives kind; for state54 1 and
     * 4..6 the result adds 2 * distance(packed points +0x44, +0x48) * productId to it. The name is a guess. */
    int32_t StateProductionValue();

    /* 0x19804FD0 (thiscall, no arguments; ret 0; returns al = 1): vtable slot 57 of 0x1981609C; the result is a constant (the
     * name is a guess). */
    bool ReturnsTrueSlot57();

    /* 0x19805470 (thiscall, no arguments; ret 0; returns al = 1): vtable slot 66 of 0x1981609C; a constant (name a guess). */
    bool ReturnsTrueSlot66();

    /* 0x19805CC0 (thiscall, no arguments; ret 0; returns al = 1): vtable slot 72 of 0x1981609C; a constant (name a guess). */
    bool ReturnsTrueSlot72();

    /* 0x198034A0 (thiscall, no arguments; ret 0; returns al = 0; vtable slot 32 of 0x1981609C): adds a demand record built with
     * idAt0C and the kind id of 0x1980DDC0 to the storage, keeps the AddRecord result at +0x20 and sets phase14 to 1. The name is a
     * guess. Defined in EcoSectorAgent_AddDemandRecord.cpp. */
    bool AddDemandRecord();

    /* data members (offsets from the listings; names are guesses from their use) */
    void *vtable;                    /* +0x00: 0x1981609C */
    uint8_t unknown04[0x08];         /* +0x04 .. +0x0B: base record fields, not named */
    int32_t idAt0C;                  /* +0x0C: an id passed as the first value of the demand records (RecomputeCellRecords) */
    uint8_t unknown10[0x04];         /* +0x10 .. +0x13: base record fields, not named */
    int32_t phase14;                 /* +0x14: set to 3 by ChooseAction and UpdateEntries when a check fails */
    uint8_t unknown18[0x08];         /* +0x18 .. +0x1F: not named */
    int32_t valueAt20;               /* +0x20: a scratch dword of RecomputeCellRecords (zero when nothing was allocated) */
    uint8_t unknown24[0x04];         /* +0x24 .. +0x27: not named */
    EcoSectorStorage *storage;       /* +0x28: the storage object (owner of the records) */
    uint32_t key2C;                  /* +0x2C: 0 until UpdateEntries allocates an EcoAllocatedRecord and stores its address here;
                                      * ChooseAction passes this value on as the key of the storage's functions */
    int32_t modeAt30;                /* +0x30: the first dword of the vector of +0x34; compared as a mode (1 and 3) by ChooseAction */
    Entry *vectorBegin34;            /* +0x34: begin of the vector of 12-byte entries (vector B) */
    int32_t endOrCounter38;          /* +0x38: end of vector B in UpdateEntries; a counter in ChooseAction (decremented, set to 1) */
    uint32_t unknownAt3C;            /* +0x3C: not named */
    uint32_t resultAt40;             /* +0x40: the result of 0x19806930 stored by ChooseAction; the first dword of vector A */
    Entry *vectorABegin44;           /* +0x44: begin of vector A (UpdateEntries); the packed point of ChooseAction */
    Entry *vectorAEnd48;             /* +0x48: end of vector A */
    uint32_t unknownAt4C;            /* +0x4C: not named */
    int32_t valueAt50;               /* +0x50: the product id of the key2C search (RecomputeCellRecords) */
    union {
        int32_t state54;             /* +0x54: the planning state (ChooseAction switches on state - 1) */
        /* +0x54 in RecomputeCellRecords (table 0x198161F4): the record it owns. Only that function and the class's constructor
         * (0x19806DB0, stores 0) are known to write it. The two readings belong to different record classes (see the top). */
        EcoAllocatedRecord *ownedObject54;
    };
    /* +0x58: the dword UpdateEntries switches on (state + 6 is the case). ChooseAction uses its byte at +0x59 as flag59; the two
     * overlap in the original and are kept as one dword with an accessor for the byte. */
    int32_t state58;
    uint8_t &flag59()
    {
        return reinterpret_cast<uint8_t *>(&state58)[1];
    }
    int32_t flagAt5C;                /* +0x5C: a flag of RecomputeCellRecords (set to 1 or 0 by its count test) */
    int32_t mode60;                  /* +0x60: set to 0, then 2 by one case of ChooseAction */
    uint8_t unknown64[0x01];         /* +0x64: not named */
    uint8_t flag65;                  /* +0x65: set to 0 by ChooseAction's timer block */
    uint8_t unknown66[0x02];         /* +0x66 .. +0x67: not named */
    int32_t threshold68;             /* +0x68: distance limit of the estimates (UpdateEntries adds 0x28; +0x32 when nothing is added) */
    int32_t timer6C;                 /* +0x6C: countdown of ChooseAction (reset to 60 when its check passes) */
    uint8_t flag70;                  /* +0x70: 1 when the last dispatch used the vector of +0x44 (UpdateEntries) */
};

static_assert(offsetof(EcoSectorAgent, vtable) == 0x00, "EcoSectorAgent::vtable");
static_assert(offsetof(EcoSectorAgent, phase14) == 0x14, "EcoSectorAgent::phase14");
static_assert(offsetof(EcoSectorAgent, storage) == 0x28, "EcoSectorAgent::storage");
static_assert(offsetof(EcoSectorAgent, key2C) == 0x2C, "EcoSectorAgent::key2C");
static_assert(offsetof(EcoSectorAgent, modeAt30) == 0x30, "EcoSectorAgent::modeAt30");
static_assert(offsetof(EcoSectorAgent, vectorBegin34) == 0x34, "EcoSectorAgent::vectorBegin34");
static_assert(offsetof(EcoSectorAgent, endOrCounter38) == 0x38, "EcoSectorAgent::endOrCounter38");
static_assert(offsetof(EcoSectorAgent, resultAt40) == 0x40, "EcoSectorAgent::resultAt40");
static_assert(offsetof(EcoSectorAgent, vectorABegin44) == 0x44, "EcoSectorAgent::vectorABegin44");
static_assert(offsetof(EcoSectorAgent, vectorAEnd48) == 0x48, "EcoSectorAgent::vectorAEnd48");
static_assert(offsetof(EcoSectorAgent, state54) == 0x54, "EcoSectorAgent::state54");
static_assert(offsetof(EcoSectorAgent, state58) == 0x58, "EcoSectorAgent::state58");
static_assert(offsetof(EcoSectorAgent, mode60) == 0x60, "EcoSectorAgent::mode60");
static_assert(offsetof(EcoSectorAgent, flag65) == 0x65, "EcoSectorAgent::flag65");
static_assert(offsetof(EcoSectorAgent, threshold68) == 0x68, "EcoSectorAgent::threshold68");
static_assert(offsetof(EcoSectorAgent, timer6C) == 0x6C, "EcoSectorAgent::timer6C");
static_assert(offsetof(EcoSectorAgent, flag70) == 0x70, "EcoSectorAgent::flag70");
static_assert(offsetof(EcoSectorAgent::Entry, valueAt04) == 0x04, "EcoSectorAgent::Entry::valueAt04");
static_assert(offsetof(EcoSectorAgent::Entry, xAt06) == 0x06, "EcoSectorAgent::Entry::xAt06");
static_assert(offsetof(EcoSectorAgent::Entry, yAt08) == 0x08, "EcoSectorAgent::Entry::yAt08");
static_assert(sizeof(EcoSectorAgent::Entry) == 0x0C, "EcoSectorAgent::Entry size");

/* hook entry points (the original calling conventions and ret sizes) */
bool CC_THISCALL S4R_EcoSectorAgent_UpdateEntries(EcoSectorAgent *self);
bool CC_THISCALL S4R_EcoSectorAgent_ChooseAction(EcoSectorAgent *self);
bool CC_THISCALL S4R_EcoSectorAgent_RecomputeCellRecords(EcoSectorAgent *self);
bool CC_THISCALL S4R_EcoSectorAgent_StepEvaluatorWhenModeIsOne(EcoSectorAgent *self);
bool CC_THISCALL S4R_EcoSectorAgent_StepEvaluatorWhenKeyUnlisted(EcoSectorAgent *self);
bool CC_THISCALL S4R_EcoSectorAgent_RunStateStep(EcoSectorAgent *self);
bool CC_THISCALL S4R_EcoSectorAgent_AddGoalPlanWithoutKindSeven(EcoSectorAgent *self);
int32_t CC_THISCALL S4R_EcoSectorAgent_LookupKindEntry(EcoSectorAgent *self, int32_t key);
int32_t CC_THISCALL S4R_EcoSectorAgent_StateProductionValue(EcoSectorAgent *self);
bool CC_THISCALL S4R_EcoSectorAgent_ReturnsTrueSlot57(EcoSectorAgent *self);
bool CC_THISCALL S4R_EcoSectorAgent_ReturnsTrueSlot66(EcoSectorAgent *self);
bool CC_THISCALL S4R_EcoSectorAgent_ReturnsTrueSlot72(EcoSectorAgent *self);
bool CC_THISCALL S4R_EcoSectorAgent_AddDemandRecord(EcoSectorAgent *self);

static_assert(sizeof(EcoSectorAgent::Entry) == 0x0C, "EcoSectorAgent::Entry size");
static_assert(sizeof(EcoSectorAgent::EntryVector) == 0x10, "EcoSectorAgent::EntryVector size");

} /* namespace engine::economyai */

#endif
