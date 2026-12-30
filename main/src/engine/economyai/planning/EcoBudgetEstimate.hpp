/*
 * EcoBudgetEstimate.hpp - a list node of five numbers that gives a budget estimate (EconomyAI.dll, vtable 0x19816188 of the
 * original). The class name and the member names are guesses from the score (slot 2, 0x198050A0), which is
 * amountC - 3 * countE + 1000.
 */
#ifndef S4R_ECONOMYAI_ECOBUDGETESTIMATE_HPP
#define S4R_ECONOMYAI_ECOBUDGETESTIMATE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoScoredNode.hpp"

namespace engine::economyai {

class EcoBudgetEstimate final : public EcoScoredNode {
public:
    /* 0x19805030 (thiscall, five arguments, ret 0x14; returns this) */
    EcoBudgetEstimate(int32_t amountA, int32_t amountB, int32_t amountC, int32_t amountD, int32_t countE);

    /* 0x198050A0 (slot 2, returns st0): amountC - 3 * countE + 1000 */
    double Score() const override;

    int32_t amountA;        /* +0x0C first argument of the constructor */
    int32_t amountB;        /* +0x10 second argument of the constructor */
    int32_t amountC;        /* +0x14 third argument, used by Score */
    int32_t amountD;        /* +0x18 fourth argument */
    int32_t countE;         /* +0x1C fifth argument, used by Score (times 3) */
};

static_assert(offsetof(EcoBudgetEstimate, amountA) == 0x0C, "EcoBudgetEstimate::amountA");
static_assert(offsetof(EcoBudgetEstimate, amountB) == 0x10, "EcoBudgetEstimate::amountB");
static_assert(offsetof(EcoBudgetEstimate, amountC) == 0x14, "EcoBudgetEstimate::amountC");
static_assert(offsetof(EcoBudgetEstimate, amountD) == 0x18, "EcoBudgetEstimate::amountD");
static_assert(offsetof(EcoBudgetEstimate, countE) == 0x1C, "EcoBudgetEstimate::countE");
static_assert(sizeof(EcoBudgetEstimate) == 0x20, "EcoBudgetEstimate size");

} /* namespace engine::economyai */

#endif
