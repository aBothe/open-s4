/*
 * EcoTransportJob.hpp - the record of kind 9 of EconomyAI.dll (vtable 0x19816140 of the original). The class name is a guess:
 * the constructor takes seven arguments and stores most of them. The field names are guesses from the two callers of the
 * constructor and from Review. Not mapped: the words the constructor does not write (padding).
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOTRANSPORTJOB_HPP
#define S4R_ENGINE_ECONOMYAI_ECOTRANSPORTJOB_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorRecord.hpp"

namespace engine::economyai {

class EcoTransportJob final : public EcoSectorRecord {
public:
    /* 0x19804040 (thiscall, seven arguments in the order of the parameters; ret 0x1C; returns this): constructor.
     * modeTaskChecked is 1 when argument6 is not 0. */
    EcoTransportJob(int32_t argument1, int32_t argument2, int32_t argument3, int32_t argument4, int32_t argument5,
                    int32_t argument6, int32_t argument7);

    /* 0x198040E0 (slot 2, returns al): adds the mode task once, then by the step asks the goal slots whether the job goes on,
     * counts down, or gives the job up. */
    bool Review() override;
    /* 0x19804300 (slot 3, returns al = 1): one step of the state machine kept in step (1..7): calls the evaluator (slot 25 or
     * 69) or the storage's ReplaceKind2Keys, then sets the next step. */
    bool Execute() override;
    /* 0x198043E0 (slot 4): true when buildingState is 1; else the evaluator's slot 76 of buildingId, and the sub kind becomes 3
     * when it refuses */
    bool IsReadyToStart() override;
    /* 0x19804410 (slot 5): the evaluator's slot 9 with the product and the packed point */
    bool TryStart() override;

    int32_t productId;                          /* +0x2C: argument1 */
    int32_t buildingId;                         /* +0x30: argument6; Step puts the job's own id here (guess) */
    int32_t buildingState;                      /* +0x34: argument7; 1 while there is no building (guess) */
    int32_t step;                               /* +0x38: 4 after Construct; the case of Step */
    int32_t cellX;                              /* +0x3C: argument3 */
    int32_t cellY;                              /* +0x40: argument4 */
    int32_t packedPoint;                        /* +0x44: argument5 */
    int32_t argument2;                          /* +0x48 */
    int32_t unmappedWordAt4C;                   /* +0x4C: not written by Construct */
    int32_t countdown;                          /* +0x50: zeroed by Construct; counted down by Step */
    uint8_t modeTaskChecked;                    /* +0x54: 1 when argument6 is not 0, or once Step has seen to the mode task */
    uint8_t shortfallAsked;                     /* +0x55: set by EcoGoalSlots::AcceptTransportJob */
};

static_assert(offsetof(EcoTransportJob, productId) == 0x2C, "EcoTransportJob::productId");
static_assert(offsetof(EcoTransportJob, buildingId) == 0x30, "EcoTransportJob::buildingId");
static_assert(offsetof(EcoTransportJob, buildingState) == 0x34, "EcoTransportJob::buildingState");
static_assert(offsetof(EcoTransportJob, step) == 0x38, "EcoTransportJob::step");
static_assert(offsetof(EcoTransportJob, cellX) == 0x3C, "EcoTransportJob::cellX");
static_assert(offsetof(EcoTransportJob, cellY) == 0x40, "EcoTransportJob::cellY");
static_assert(offsetof(EcoTransportJob, packedPoint) == 0x44, "EcoTransportJob::packedPoint");
static_assert(offsetof(EcoTransportJob, argument2) == 0x48, "EcoTransportJob::argument2");
static_assert(offsetof(EcoTransportJob, countdown) == 0x50, "EcoTransportJob::countdown");
static_assert(offsetof(EcoTransportJob, modeTaskChecked) == 0x54, "EcoTransportJob::modeTaskChecked");
static_assert(offsetof(EcoTransportJob, shortfallAsked) == 0x55, "EcoTransportJob::shortfallAsked");

static_assert(sizeof(EcoTransportJob) == 0x58, "EcoTransportJob size");

} /* namespace engine::economyai */

#endif
