#ifdef S4R_TESTS

#ifndef S4R_AI_VISITSTATE_HPP
#define S4R_AI_VISITSTATE_HPP

#include <stdint.h>
#include "ai/VisitPlan.hpp"

namespace game::ai {

struct VisitState {
    uint8_t head[0x28];
    uint8_t words[0x2000];
    uint32_t recCount;
    uint64_t recs[8];
    uint32_t idsN;
    uint32_t ids[8];
    uint32_t secondN;
    uint32_t second[8];
    uint32_t searchN;
    uint32_t search[8];
    uint32_t cellsN;
    uint32_t cells[8];
    uint8_t table2[0x2000];
};

} /* namespace game::ai */

#endif
#endif
