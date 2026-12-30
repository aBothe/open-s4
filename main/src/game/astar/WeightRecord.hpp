/* game/astar/WeightRecord.hpp - the record that S4R_WeightPolynomials_Sum reads its weights from: its class is not known */
#ifndef S4R_WEIGHTRECORD_HPP
#define S4R_WEIGHTRECORD_HPP

#include "s4.h"

namespace game::astar {

struct WeightRecord {
    uint8_t  unknown00[0x10];
    uint16_t weights[1]; /* +0x10: one per term */
};
static_assert(offsetof(WeightRecord, weights) == 0x10, "weights");

}

#endif
