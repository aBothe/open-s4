/*
 * EcoBudgetEstimate.hpp - a record of five numbers that gives a budget estimate (EconomyAI.dll, vtable 0x19816188, image
 * base 0x19800000). The class name and the member names are guesses from the one virtual body of the class (slot 2,
 * 0x198050A0), which returns amountC - 3 * countE + 1000.
 */
#ifndef S4R_ECONOMYAI_ECOBUDGETESTIMATE_HPP
#define S4R_ECONOMYAI_ECOBUDGETESTIMATE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoBudgetEstimate {
public:
    /* 0x19805030 (thiscall, five arguments, ret 0x14; returns this): base constructor, then the five fields and the vtable */
    EcoBudgetEstimate *Construct(int32_t amountA, int32_t amountB, int32_t amountC, int32_t amountD, int32_t countE);
    /* 0x19805070 (thiscall, one argument, ret 4; returns this): steps down to the base vtable, frees the block if bit 0 is set */
    EcoBudgetEstimate *DeletingDestructor(int32_t deleteFlags);
    /* 0x19805090 (thiscall, ret 0): stores the base vtable (see StepDownToBaseRecordVtable) */
    void ResetToBaseVtable();
    /* 0x198050A0 (thiscall, ret 0; the result is in st0): slot 2 of the vtable, amountC - 3 * countE + 1000 */
    double EstimateValue() const;

    /* the vtable of this class (slot 0 = 0x19805070, slot 1 = 0x19802CB0, slot 2 = 0x198050A0) */
    static constexpr uint32_t kVtable = 0x19816188u;

    /* data members (public so the layout asserts below can check them) */
    uint32_t vtable;        /* +0x00 */
    uint32_t baseWord4;     /* +0x04 base record field, zeroed by the base constructor */
    int32_t baseCount8;     /* +0x08 base record count (slot 1 of the base reads it as a float) */
    int32_t amountA;        /* +0x0C first argument of the constructor */
    int32_t amountB;        /* +0x10 second argument of the constructor */
    int32_t amountC;        /* +0x14 third argument, used by EstimateValue */
    int32_t amountD;        /* +0x18 fourth argument */
    int32_t countE;         /* +0x1C fifth argument, used by EstimateValue (times 3) */
};

static_assert(offsetof(EcoBudgetEstimate, vtable) == 0x00, "EcoBudgetEstimate::vtable");
static_assert(offsetof(EcoBudgetEstimate, baseWord4) == 0x04, "EcoBudgetEstimate::baseWord4");
static_assert(offsetof(EcoBudgetEstimate, baseCount8) == 0x08, "EcoBudgetEstimate::baseCount8");
static_assert(offsetof(EcoBudgetEstimate, amountA) == 0x0C, "EcoBudgetEstimate::amountA");
static_assert(offsetof(EcoBudgetEstimate, amountB) == 0x10, "EcoBudgetEstimate::amountB");
static_assert(offsetof(EcoBudgetEstimate, amountC) == 0x14, "EcoBudgetEstimate::amountC");
static_assert(offsetof(EcoBudgetEstimate, amountD) == 0x18, "EcoBudgetEstimate::amountD");
static_assert(offsetof(EcoBudgetEstimate, countE) == 0x1C, "EcoBudgetEstimate::countE");
static_assert(sizeof(EcoBudgetEstimate) == 0x20, "EcoBudgetEstimate size");

/* hook thunks: keep the calling convention and the ret N of each original entry */
EcoBudgetEstimate *CC_THISCALL S4R_EcoBudgetEstimate_Construct(EcoBudgetEstimate *self, int32_t amountA, int32_t amountB,
                                                               int32_t amountC, int32_t amountD, int32_t countE);
EcoBudgetEstimate *CC_THISCALL S4R_EcoBudgetEstimate_DeletingDestructor(EcoBudgetEstimate *self, int32_t deleteFlags);
void CC_THISCALL S4R_EcoBudgetEstimate_ResetToBaseVtable(EcoBudgetEstimate *self);
double CC_THISCALL S4R_EcoBudgetEstimate_EstimateValue(EcoBudgetEstimate *self);

} /* namespace engine::economyai */

#endif
