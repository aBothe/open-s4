/*
 * EcoTransportJob.hpp - an object of EconomyAI.dll with the vtable 0x19816140 (base table 0x198160D0). The class name is a guess:
 * the constructor takes seven arguments and stores most of them. The field names are guesses from the two callers of the
 * constructor and from Step. It is a record of kind 9 (the first words are those of EcoSectorRecord). Slot 3 of the vtable is
 * EcoSectorAgent::RunStateStep in this rebuild. Not mapped: the words the constructor does not write (padding).
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOTRANSPORTJOB_HPP
#define S4R_ENGINE_ECONOMYAI_ECOTRANSPORTJOB_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoSectorStorage;

class EcoTransportJob {
public:
    /* 0x19804040 (thiscall, seven arguments in the order of the parameters; ret 0x1C; returns this): constructor. Calls the base
     * constructor 0x19802C90 first, then stores the arguments; modeTaskChecked is 1 when argument6 is not 0. */
    EcoTransportJob *Construct(int32_t argument1, int32_t argument2, int32_t argument3, int32_t argument4, int32_t argument5,
                               int32_t argument6, int32_t argument7);
    /* 0x198040B0 (thiscall, one argument: flags, bit 0 frees the block; ret 4; returns this): deleting destructor */
    void *DeletingDestructor(uint32_t flags);
    /* 0x198040D0 (thiscall, ret 0): destructor body; stores the base vtable 0x198160D0 */
    void DestructorBody();
    /* 0x198040E0 (thiscall, no arguments; ret 0; returns al): vtable slot 2. Adds the mode task once, then by the step asks
     * the goal slots whether the job goes on, counts down, or gives the job up. */
    bool Step();

    void *vtable;                               /* +0x00: 0x19816140 */
    uint8_t unmappedBeforeId[0x0C - sizeof(void *)];
    int32_t id;                                 /* +0x0C: the record id (EcoSectorStorage::AddRecord) */
    int32_t kind;                               /* +0x10: 9 after Construct */
    int32_t subKind;                            /* +0x14: 2 after Construct, 3 when the job is given up */
    uint8_t unmappedBeforeOwner[0x28 - 0x18];
    EcoSectorStorage *owner;                    /* +0x28 */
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

static_assert(offsetof(EcoTransportJob, vtable) == 0x00, "EcoTransportJob::vtable");
static_assert(offsetof(EcoTransportJob, id) == 0x0C, "EcoTransportJob::id");
static_assert(offsetof(EcoTransportJob, kind) == 0x10, "EcoTransportJob::kind");
static_assert(offsetof(EcoTransportJob, subKind) == 0x14, "EcoTransportJob::subKind");
static_assert(offsetof(EcoTransportJob, owner) == 0x28, "EcoTransportJob::owner");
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

/* hook thunks of EcoTransportJob (original calling convention, ret N as the listing) */
EcoTransportJob *CC_THISCALL S4R_EcoTransportJob_Construct(EcoTransportJob *self, int32_t argument1, int32_t argument2,
                                                           int32_t argument3, int32_t argument4, int32_t argument5,
                                                           int32_t argument6, int32_t argument7);
void *CC_THISCALL S4R_EcoTransportJob_DeletingDestructor(EcoTransportJob *self, uint32_t flags);
void CC_THISCALL S4R_EcoTransportJob_DestructorBody(EcoTransportJob *self);
bool CC_THISCALL S4R_EcoTransportJob_Step(EcoTransportJob *self);

} /* namespace engine::economyai */

#endif
