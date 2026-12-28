/*
 * EcoNodeGroup.hpp - the record that EcoNode::group48 and EcoNode::group64 point to (EconomyAI.dll). Only the field the
 * ported functions read is declared; the name mode24 is a guess from its use (compared with 3).
 */
#ifndef S4R_ECONOMYAI_ECONODEGROUP_HPP
#define S4R_ECONOMYAI_ECONODEGROUP_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine::economyai {

struct EcoNodeGroup {
    uint8_t unknown00[0x24];
    int32_t mode24; /* +0x24 */
};

static_assert(offsetof(EcoNodeGroup, mode24) == 0x24, "EcoNodeGroup::mode24");

} /* namespace engine::economyai */

#endif
