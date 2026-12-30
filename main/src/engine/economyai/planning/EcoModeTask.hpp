/*
 * EcoModeTask.hpp - the record of kind 2 of EconomyAI.dll (vtable 0x198161C4 of the original). The class and the member names
 * are guesses. The constructor takes five arguments and keeps the third one (+0x54) as a mode; its meaning is not known.
 * Review and the helpers that only it calls are in EcoModeTask_Choose.cpp, Execute and CheckSupply in EcoModeTask_Step.cpp.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOMODETASK_HPP
#define S4R_ENGINE_ECONOMYAI_ECOMODETASK_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorRecord.hpp"

namespace engine::economyai {

class EcoModeTask final : public EcoSectorRecord {
public:
    /* 0x19805F90 (thiscall, five arguments; ret 0x14; returns this): constructor. firstArgument (+0x2C), secondArgument
     * (+0x30), mode (+0x54, the third argument), fourthArgument (+0x44 and +0x48) and fifthArgument (+0x3C). limitAt4C is 0x18
     * for the modes 0xE and 0xF, 0xB for 0x10 and 0x12, 9 for 0x11, and 0 for any other mode; limitAt50 is 0 in every case. */
    EcoModeTask(int32_t firstArgument, int32_t secondArgument, int32_t mode, int32_t fourthArgument, int32_t fifthArgument);

    /* 0x19806060 (slot 2, returns al): the planning step. Uses the kind 3 record of the storage (goal slots), the timer, the
     * step counter and the state's case (43 states, 11 cases). True only for the cases that succeed. */
    bool Review() override;
    /* 0x19806600 (slot 3): by the mode: asks the goal record for a code and adds a demand record, releases the object (modes 4
     * and 6), or (modes 14 to 18) is false while stateAt60 is 2. */
    bool Execute() override;
    /* 0x198068D0 (slot 4): succeeds when secondArgument is 1. Otherwise asks the evaluator's slot 76 with firstArgument; when
     * that fails, the sub kind becomes 3. */
    bool IsReadyToStart() override;
    /* 0x19806900 (slot 5): when stateAt5C is 1 or 2: clears storedValue and byteAt59, counts counterAt68 down and returns true
     * when the count is below 1. Otherwise sets counterAt68 = 5 and returns false. */
    bool TryStart() override;

    /* 0x19806BC0 (thiscall, no arguments; ret 0; returns al): calls 0x1980EAC0 on the owner with (mode, fourthArgument, 0, 1);
     * a result of 3 or more returns true. Otherwise the evaluator's slot 26 is called with firstArgument, the sub kind becomes
     * 3 and false is returned. */
    bool CheckModeThreshold();

    /* 0x198069F0 (thiscall, no arguments; ret 0; returns al): sends need messages; see the .cpp. */
    bool CheckSupply();

    /* 0x19806930 (thiscall, no arguments; ret 0; returns eax): the production row of (kind, mode) gives unknown30; for the
     * modes 1 and 4..6 the result adds 2 * distance(fourthArgument, fourthArgumentCopy) * unknown34. The name is a guess. */
    int32_t StateProductionValue() const;

    int32_t firstArgument;                    /* +0x2C */
    int32_t secondArgument;                   /* +0x30 */
    int32_t unmappedWordAt34;                 /* +0x34: zeroed by Construct */
    int32_t stepCounter;                      /* +0x38: 1 after the constructor; counted down by Review */
    int32_t fifthArgument;                    /* +0x3C */
    int32_t productionValue;                  /* +0x40: Review stores StateProductionValue here */
    int32_t fourthArgument;                   /* +0x44 */
    int32_t fourthArgumentCopy;               /* +0x48: the fourth argument again */
    int32_t limitAt4C;                        /* +0x4C: 0x18, 9, 0xB or 0, chosen by the mode */
    int32_t limitAt50;                        /* +0x50: zeroed by Construct */
    int32_t mode;                             /* +0x54: the third argument of Construct */
    uint8_t unmappedBeforeByteAt59[0x59 - 0x58];
    uint8_t byteAt59;                         /* +0x59: a flag of Review and Execute, cleared by TryStart */
    uint8_t unmappedBeforeStateAt5C[0x5C - 0x5A];
    int32_t stateAt5C;                        /* +0x5C: a state; CountDown counts only for 1 and 2 */
    int32_t stateAt60;                        /* +0x60: Step is false for the modes 14 to 18 while it is 2 */
    uint8_t isCollected;                      /* +0x64: a mark of the storage scans */
    uint8_t isCounted;                        /* +0x65: set by EcoGoalSlots::Update, cleared by Review */
    uint8_t unmappedBeforeCounterAt68[0x68 - 0x66];
    int32_t counterAt68;                      /* +0x68: counted down by TryStart */
    int32_t timer;                            /* +0x6C: countdown of Review; the constructor does not write it */
};

static_assert(offsetof(EcoModeTask, firstArgument) == 0x2C, "EcoModeTask::firstArgument");
static_assert(offsetof(EcoModeTask, secondArgument) == 0x30, "EcoModeTask::secondArgument");
static_assert(offsetof(EcoModeTask, fifthArgument) == 0x3C, "EcoModeTask::fifthArgument");
static_assert(offsetof(EcoModeTask, fourthArgument) == 0x44, "EcoModeTask::fourthArgument");
static_assert(offsetof(EcoModeTask, limitAt4C) == 0x4C, "EcoModeTask::limitAt4C");
static_assert(offsetof(EcoModeTask, limitAt50) == 0x50, "EcoModeTask::limitAt50");
static_assert(offsetof(EcoModeTask, mode) == 0x54, "EcoModeTask::mode");
static_assert(offsetof(EcoModeTask, byteAt59) == 0x59, "EcoModeTask::byteAt59");
static_assert(offsetof(EcoModeTask, stateAt5C) == 0x5C, "EcoModeTask::stateAt5C");
static_assert(offsetof(EcoModeTask, stateAt60) == 0x60, "EcoModeTask::stateAt60");
static_assert(offsetof(EcoModeTask, isCollected) == 0x64, "EcoModeTask::isCollected");
static_assert(offsetof(EcoModeTask, counterAt68) == 0x68, "EcoModeTask::counterAt68");

static_assert(sizeof(EcoModeTask) == 0x70, "EcoModeTask size");

} /* namespace engine::economyai */

#endif
