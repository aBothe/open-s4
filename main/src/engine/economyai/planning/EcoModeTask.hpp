/*
 * EcoModeTask.hpp - an object of EconomyAI.dll with the vtable 0x198161C4 (slots 0 to 5 only: the next vtable, 0x198161DC, starts
 * right after it). Slot 0 is the scalar deleting destructor 0x19805F50, slot 3 the handler 0x19806600 (not rebuilt yet), slot 4
 * 0x198068D0, slot 5 0x19806900. The class and the member names are guesses. The constructor 0x19805F90 takes five arguments
 * and keeps the third one (+0x54) as a mode. Its meaning is not known. The base part is the one of vtable 0x198160D0 (the base
 * constructor 0x19802C90 sets that one first).
 * The owner at +0x28 is the EcoSectorStorage object (the record list at its +0x04 is the list of EcoNodeRegistry); its parent
 * at +0x24 has the evaluator object at +0x18, the "world" that the handlers call.
 * The handler 0x19806600 and the check 0x198069F0 are in EcoModeTask_Step.cpp.
 * Not rebuilt here: the body of the destructor 0x19806050.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOMODETASK_HPP
#define S4R_ENGINE_ECONOMYAI_ECOMODETASK_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoSectorStorage;

class EcoModeTask {
public:
    /* 0x19805F90 (thiscall, five arguments; ret 0x14; returns this): constructor. Calls the base constructor 0x19802C90 first.
     * The arguments: firstArgument (+0x2C), secondArgument (+0x30), mode (+0x54, the third argument), fourthArgument (+0x44
     * and +0x48) and fifthArgument (+0x3C). limitAt4C is 0x18 for the modes 0xE and 0xF, 0xB for 0x10 and 0x12, 9 for 0x11,
     * and 0 for any other mode; limitAt50 is 0 in every case. */
    EcoModeTask *Construct(int32_t firstArgument, int32_t secondArgument, int32_t mode, int32_t fourthArgument,
                           int32_t fifthArgument);

    /* 0x19805F70 (thiscall, no arguments; ret 0; returns this): the constructor without arguments. Calls the base constructor
     * 0x19802C90 and then sets the vtable 0x198161C4; the other fields are left as the base constructor set them. */
    EcoModeTask *ConstructWithoutArguments();

    /* 0x19805EC0 (thiscall, five arguments; ret 0x14; returns this): the base constructor and the vtable 0x198161C4 are set on
     * this (as ConstructWithoutArguments does); a temporary EcoModeTask is built from the five arguments (Construct), its body
     * 0x19806050 runs, and the temporary is dropped. The exception frame of the listing is not reproduced. */
    EcoModeTask *ConstructAndRunTemporary(int32_t firstArgument, int32_t secondArgument, int32_t mode, int32_t fourthArgument,
                                          int32_t fifthArgument);

    /* 0x19805F50 (thiscall, one argument: flags; ret 4; returns this): scalar deleting destructor. Calls the body 0x19806050,
     * then frees the object when bit 0 of flags is set. */
    void *DeletingDestructor(uint32_t flags);

    /* 0x198068D0 (thiscall, no arguments; ret 0; returns al): slot 4. Succeeds when secondArgument is 1. Otherwise asks the
     * evaluator object through its slot 76 (0x130) with firstArgument; when that fails, stateCode14 = 3. */
    bool CheckEvaluator();

    /* 0x19806900 (thiscall, no arguments; ret 0; returns al): slot 5. When stateAt5C is 1 or 2: clears recordIdAt20 and
     * unmappedByteAt59, counts counterAt68 down and returns true when the count is below 1. Otherwise sets counterAt68 = 5 and
     * returns false. */
    bool CountDown();

    /* 0x19806BC0 (thiscall, no arguments; ret 0; returns al): not a vtable slot. Calls 0x1980EAC0 on the owner with (mode,
     * fourthArgument, 0, 1); a result of 3 or more returns true. Otherwise the evaluator's slot 26 (0x68, stdcall: the object,
     * firstArgument) is called, stateCode14 = 3 and false is returned. */
    bool CheckModeThreshold();

    /* 0x19806600 (thiscall, no arguments; ret 0; returns al): slot 3. By the mode: asks the goal record for a code and adds a
     * demand record, releases the object (modes 4 and 6), or (modes 14 to 18) is false while stateAt60 is 2. */
    bool Step();

    /* 0x198069F0 (thiscall, no arguments; ret 0; returns al): not a vtable slot. Sends need messages; see the .cpp. */
    bool CheckSupply();

    void *vtable;                             /* +0x00: 0x198161C4 once the constructor has run */
    uint8_t unmappedBeforeRecordId[0x0C - sizeof(void *)];
    int32_t recordId;                         /* +0x0C: the record id (EcoSectorRecord::id) */
    int32_t initialCode10;                    /* +0x10: 2 after Construct, meaning unknown */
    int32_t stateCode14;                      /* +0x14: 2 after Construct, 3 when a check fails */
    uint8_t unmappedBeforeRecordIdAt20[0x20 - 0x18];
    int32_t recordIdAt20;                     /* +0x20: cleared by CountDown; a record id (the result of 0x1980B840) */
    int32_t unmappedWordAt24;                 /* +0x24 */
    EcoSectorStorage *owner;                  /* +0x28 */
    int32_t firstArgument;                    /* +0x2C */
    int32_t secondArgument;                   /* +0x30 */
    int32_t unmappedWordAt34;                 /* +0x34: zeroed by Construct */
    int32_t unmappedWordAt38;                 /* +0x38: 1 after Construct */
    int32_t fifthArgument;                    /* +0x3C */
    int32_t unmappedWordAt40;                 /* +0x40: zeroed by Construct */
    int32_t fourthArgument;                   /* +0x44 */
    int32_t fourthArgumentCopy;               /* +0x48: the fourth argument again */
    int32_t limitAt4C;                        /* +0x4C: 0x18, 9, 0xB or 0, chosen by the mode */
    int32_t limitAt50;                        /* +0x50: zeroed by Construct */
    int32_t mode;                             /* +0x54: the third argument of Construct */
    uint8_t unmappedBeforeByteAt59[0x59 - 0x58];
    uint8_t unmappedByteAt59;                 /* +0x59: zeroed by Construct and by CountDown */
    uint8_t unmappedBeforeStateAt5C[0x5C - 0x5A];
    int32_t stateAt5C;                        /* +0x5C: a state; CountDown counts only for 1 and 2 */
    int32_t stateAt60;                        /* +0x60: Step is false for the modes 14 to 18 while it is 2 */
    uint8_t unmappedByteAt64;                 /* +0x64: zeroed by Construct */
    uint8_t unmappedByteAt65;                 /* +0x65: zeroed by Construct */
    uint8_t unmappedBeforeCounterAt68[0x68 - 0x66];
    int32_t counterAt68;                      /* +0x68: counted down by CountDown */
};

static_assert(offsetof(EcoModeTask, vtable) == 0x00, "EcoModeTask::vtable");
static_assert(offsetof(EcoModeTask, recordId) == 0x0C, "EcoModeTask::recordId");
static_assert(offsetof(EcoModeTask, initialCode10) == 0x10, "EcoModeTask::initialCode10");
static_assert(offsetof(EcoModeTask, stateCode14) == 0x14, "EcoModeTask::stateCode14");
static_assert(offsetof(EcoModeTask, recordIdAt20) == 0x20, "EcoModeTask::recordIdAt20");
static_assert(offsetof(EcoModeTask, owner) == 0x28, "EcoModeTask::owner");
static_assert(offsetof(EcoModeTask, firstArgument) == 0x2C, "EcoModeTask::firstArgument");
static_assert(offsetof(EcoModeTask, secondArgument) == 0x30, "EcoModeTask::secondArgument");
static_assert(offsetof(EcoModeTask, fifthArgument) == 0x3C, "EcoModeTask::fifthArgument");
static_assert(offsetof(EcoModeTask, fourthArgument) == 0x44, "EcoModeTask::fourthArgument");
static_assert(offsetof(EcoModeTask, limitAt4C) == 0x4C, "EcoModeTask::limitAt4C");
static_assert(offsetof(EcoModeTask, limitAt50) == 0x50, "EcoModeTask::limitAt50");
static_assert(offsetof(EcoModeTask, mode) == 0x54, "EcoModeTask::mode");
static_assert(offsetof(EcoModeTask, unmappedByteAt59) == 0x59, "EcoModeTask::unmappedByteAt59");
static_assert(offsetof(EcoModeTask, stateAt5C) == 0x5C, "EcoModeTask::stateAt5C");
static_assert(offsetof(EcoModeTask, stateAt60) == 0x60, "EcoModeTask::stateAt60");
static_assert(offsetof(EcoModeTask, unmappedByteAt64) == 0x64, "EcoModeTask::unmappedByteAt64");
static_assert(offsetof(EcoModeTask, counterAt68) == 0x68, "EcoModeTask::counterAt68");

/* hook thunks of EcoModeTask (original calling convention, ret N as the listing) */
EcoModeTask *CC_THISCALL S4R_EcoModeTask_Construct(EcoModeTask *self, int32_t firstArgument, int32_t secondArgument,
                                                   int32_t mode, int32_t fourthArgument, int32_t fifthArgument);
void *CC_THISCALL S4R_EcoModeTask_DeletingDestructor(EcoModeTask *self, uint32_t flags);
bool CC_THISCALL S4R_EcoModeTask_Step(EcoModeTask *self);
bool CC_THISCALL S4R_EcoModeTask_CheckSupply(EcoModeTask *self);
bool CC_THISCALL S4R_EcoModeTask_CheckEvaluator(EcoModeTask *self);
bool CC_THISCALL S4R_EcoModeTask_CountDown(EcoModeTask *self);
bool CC_THISCALL S4R_EcoModeTask_CheckModeThreshold(EcoModeTask *self);
EcoModeTask *CC_THISCALL S4R_EcoModeTask_ConstructWithoutArguments(EcoModeTask *self);
EcoModeTask *CC_THISCALL S4R_EcoModeTask_ConstructAndRunTemporary(EcoModeTask *self, int32_t firstArgument,
                                                                  int32_t secondArgument, int32_t mode,
                                                                  int32_t fourthArgument, int32_t fifthArgument);

} /* namespace engine::economyai */

#endif
