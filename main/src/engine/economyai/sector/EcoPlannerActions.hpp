/*
 * EcoPlannerActions.hpp - three functions of EcoSectorPlanner (vtable 0x19816298) of EconomyAI.dll: the rating of a request
 * (virtual slot 1, 0x198138A0, with its helper 0x198140D0) and the step that queues a job (virtual slot 7, 0x19813D00).
 * They are static members here, apart from EcoSectorPlanner; thiscall with the planner as this. The class name and the
 * function names are guesses.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOPLANNERACTIONS_HPP
#define S4R_ENGINE_ECONOMYAI_ECOPLANNERACTIONS_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine {
namespace economyai {

class EcoPlanRequest;
class EcoSectorPlanner;

class EcoPlannerActions {
public:
    /* 0x198138A0 (thiscall, four arguments of which the last two are not read; ret 0x10; returns st0) */
    static double RateRequest(EcoSectorPlanner &planner, int32_t code, const EcoPlanRequest *request, int32_t unused,
                              int32_t unusedLast);

    /* 0x198140D0 (thiscall, four arguments; ret 0x10; returns st0): scores the kind B node of nodeId with the storage's
     * 0x1980E350; only the low byte of flagWord counts */
    static double ScoreNode(EcoSectorPlanner &planner, int32_t code, int32_t nodeId, int32_t otherNodeId, uint32_t flagWord);

    /* 0x19813D00 (thiscall, two arguments: step, request; ret 8; returns eax): step 1 queues a job for the request and
     * returns the id that AddRecord gives; any other step returns step - 1 */
    static int32_t QueueRequestJob(EcoSectorPlanner &planner, int32_t step, EcoPlanRequest *request);
};

/* hook thunks: the original calling convention and ret N */
double CC_THISCALL S4R_EcoPlannerActions_RateRequest(EcoSectorPlanner *self, int32_t code, const EcoPlanRequest *request,
                                                     int32_t unused, int32_t unusedLast);
double CC_THISCALL S4R_EcoPlannerActions_ScoreNode(EcoSectorPlanner *self, int32_t code, int32_t nodeId, int32_t otherNodeId,
                                                   uint32_t flagWord);
int32_t CC_THISCALL S4R_EcoPlannerActions_QueueRequestJob(EcoSectorPlanner *self, int32_t step, EcoPlanRequest *request);

} /* namespace economyai */
} /* namespace engine */

#endif
