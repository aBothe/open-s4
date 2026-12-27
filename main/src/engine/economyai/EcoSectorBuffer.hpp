/*
 * EcoSectorBuffer.hpp - a block owned by an object of EconomyAI.dll at +0x40, with two counters after it. The class name is a
 * guess; the object's fields before +0x40 are not known (kept as bytes) and the counters are named after their position.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSECTORBUFFER_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSECTORBUFFER_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoSectorBuffer {
public:
    /* 0x1980EA00 (thiscall, no arguments; ret 0): frees the block with EconomyDelete, then zeroes the block pointer
     * and both counters. */
    void ReleaseBlock();

    uint8_t unknownBeforeBlock[0x40]; /* +0x00: fields not known */
    void *block;                      /* +0x40 */
    uint32_t blockCountA;             /* +0x44: reset with the block (meaning not known) */
    uint32_t blockCountB;             /* +0x48: reset with the block (meaning not known) */
};

static_assert(offsetof(EcoSectorBuffer, block) == 0x40, "EcoSectorBuffer::block");
static_assert(offsetof(EcoSectorBuffer, blockCountA) == 0x44, "EcoSectorBuffer::blockCountA");
static_assert(offsetof(EcoSectorBuffer, blockCountB) == 0x48, "EcoSectorBuffer::blockCountB");

/* hook thunk of EcoSectorBuffer::ReleaseBlock (0x1980EA00) */
void CC_THISCALL S4R_EcoSectorBuffer_ReleaseBlock(EcoSectorBuffer *self);

} /* namespace engine::economyai */

#endif
