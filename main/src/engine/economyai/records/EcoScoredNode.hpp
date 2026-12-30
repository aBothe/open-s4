/*
 * EcoScoredNode.hpp - the list nodes of EconomyAI.dll with a third virtual method that gives a score: EcoAllocatedRecord
 * orders its list by it. EcoBudgetEstimate, EcoRateRecord and EcoLinkedRecord are the three such classes. The class name is
 * a guess.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSCOREDNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSCOREDNODE_HPP

#include "engine/economyai/nodes/EcoListNode.hpp"

namespace engine::economyai {

class EcoScoredNode : public EcoListNode {
public:
    /* slot 2: the score, returned in st0 */
    virtual double Score() const = 0;
};

static_assert(sizeof(EcoScoredNode) == 0x0C, "EcoScoredNode size");

} /* namespace engine::economyai */

#endif
