/*
 * EcoTransportJob.hpp - an object of EconomyAI.dll with the vtable 0x19816140 (base table 0x198160D0). The class name is a guess:
 * the constructor takes seven arguments and stores most of them. Their meaning is not known, so they are named by position.
 * Not mapped: the words the constructor does not write (padding). Only the constructor, the deleting destructor and the
 * destructor body are rebuilt; the other functions of the vtable are still the original's.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOTRANSPORTJOB_HPP
#define S4R_ENGINE_ECONOMYAI_ECOTRANSPORTJOB_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoTransportJob {
public:
    /* 0x19804040 (thiscall, seven arguments in the order of the parameters; ret 0x1C; returns this): constructor. Calls the base
     * constructor 0x19802C90 first, then stores the arguments; flagFromArgument6 is 1 when argument6 is not 0. */
    EcoTransportJob *Construct(int32_t argument1, int32_t argument2, int32_t argument3, int32_t argument4, int32_t argument5,
                               int32_t argument6, int32_t argument7);
    /* 0x198040B0 (thiscall, one argument: flags, bit 0 frees the block; ret 4; returns this): deleting destructor */
    void *DeletingDestructor(uint32_t flags);
    /* 0x198040D0 (thiscall, ret 0): destructor body; stores the base vtable 0x198160D0 */
    void DestructorBody();

    void *vtable;                               /* +0x00: 0x19816140 */
    uint8_t unmappedBeforeInitialCode10[0x10 - sizeof(void *)];
    int32_t initialCode10;                      /* +0x10: 9 after Construct, meaning unknown */
    int32_t initialCode14;                      /* +0x14: 2 after Construct, meaning unknown */
    uint8_t unmappedBeforeArgument1[0x2C - 0x18];
    int32_t argument1;                          /* +0x2C */
    int32_t argument6;                          /* +0x30 */
    int32_t argument7;                          /* +0x34 */
    int32_t fixedFour;                          /* +0x38: 4 after Construct, meaning unknown */
    int32_t argument3;                          /* +0x3C */
    int32_t argument4;                          /* +0x40 */
    int32_t argument5;                          /* +0x44 */
    int32_t argument2;                          /* +0x48 */
    int32_t unmappedWordAt4C;                   /* +0x4C: not written by Construct */
    int32_t zeroedWordAt50;                     /* +0x50: zeroed by Construct; meaning unknown */
    uint8_t flagFromArgument6;                  /* +0x54: 1 when argument6 is not 0 */
    uint8_t zeroedByteAt55;                     /* +0x55: zeroed by Construct; meaning unknown */
};

static_assert(offsetof(EcoTransportJob, vtable) == 0x00, "EcoTransportJob::vtable");
static_assert(offsetof(EcoTransportJob, initialCode10) == 0x10, "EcoTransportJob::initialCode10");
static_assert(offsetof(EcoTransportJob, initialCode14) == 0x14, "EcoTransportJob::initialCode14");
static_assert(offsetof(EcoTransportJob, argument1) == 0x2C, "EcoTransportJob::argument1");
static_assert(offsetof(EcoTransportJob, argument6) == 0x30, "EcoTransportJob::argument6");
static_assert(offsetof(EcoTransportJob, argument7) == 0x34, "EcoTransportJob::argument7");
static_assert(offsetof(EcoTransportJob, fixedFour) == 0x38, "EcoTransportJob::fixedFour");
static_assert(offsetof(EcoTransportJob, argument3) == 0x3C, "EcoTransportJob::argument3");
static_assert(offsetof(EcoTransportJob, argument4) == 0x40, "EcoTransportJob::argument4");
static_assert(offsetof(EcoTransportJob, argument5) == 0x44, "EcoTransportJob::argument5");
static_assert(offsetof(EcoTransportJob, argument2) == 0x48, "EcoTransportJob::argument2");
static_assert(offsetof(EcoTransportJob, zeroedWordAt50) == 0x50, "EcoTransportJob::zeroedWordAt50");
static_assert(offsetof(EcoTransportJob, flagFromArgument6) == 0x54, "EcoTransportJob::flagFromArgument6");
static_assert(offsetof(EcoTransportJob, zeroedByteAt55) == 0x55, "EcoTransportJob::zeroedByteAt55");

/* hook thunks of EcoTransportJob (original calling convention, ret N as the listing) */
EcoTransportJob *CC_THISCALL S4R_EcoTransportJob_Construct(EcoTransportJob *self, int32_t argument1, int32_t argument2,
                                                           int32_t argument3, int32_t argument4, int32_t argument5,
                                                           int32_t argument6, int32_t argument7);
void *CC_THISCALL S4R_EcoTransportJob_DeletingDestructor(EcoTransportJob *self, uint32_t flags);
void CC_THISCALL S4R_EcoTransportJob_DestructorBody(EcoTransportJob *self);

} /* namespace engine::economyai */

#endif
