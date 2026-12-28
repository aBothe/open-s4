/*
 * EcoSectorContext.hpp - the context object that EcoSectorPlanner's constructor (0x19811490) copies its values from. Only the
 * offsets the constructor reads are known; the names are guesses. The object at +0x18 has a vtable (the constructor calls its
 * interface slot 34, offset 0x88).
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSECTORCONTEXT_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSECTORCONTEXT_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine {
namespace economyai {

class EcoSectorContext {
public:
    uint8_t unknownAt00[4];   /* +0x00: not read by the constructor */
    int32_t valueOne;         /* +0x04 (guess) */
    uint8_t unknownAt08[4];   /* +0x08: not read by the constructor */
    int32_t valueTwo;         /* +0x0C (guess) */
    int32_t valueThree;       /* +0x10 (guess) */
    int32_t valueFour;        /* +0x14 (guess) */
    void *childObject;        /* +0x18: object with a vtable (guess) */
};

static_assert(offsetof(EcoSectorContext, valueOne) == 0x04, "EcoSectorContext::valueOne");
static_assert(offsetof(EcoSectorContext, valueTwo) == 0x0C, "EcoSectorContext::valueTwo");
static_assert(offsetof(EcoSectorContext, valueThree) == 0x10, "EcoSectorContext::valueThree");
static_assert(offsetof(EcoSectorContext, valueFour) == 0x14, "EcoSectorContext::valueFour");
static_assert(offsetof(EcoSectorContext, childObject) == 0x18, "EcoSectorContext::childObject");
static_assert(sizeof(EcoSectorContext) == 0x1C, "EcoSectorContext size");

} /* namespace economyai */
} /* namespace engine */

#endif
