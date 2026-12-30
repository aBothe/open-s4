/*
 * EcoCandidateArea.hpp - the object that 0x1980E240 of EconomyAI.dll takes its candidate points from (its second argument).
 * The class name is a guess; only the fields that function reads are declared.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOCANDIDATEAREA_HPP
#define S4R_ENGINE_ECONOMYAI_ECOCANDIDATEAREA_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine::economyai {

struct EcoCandidateArea {
    /* one element of the point vector: 8 bytes */
    struct Point {
        int32_t packedPoint;      /* +0x00 */
        int8_t value;             /* +0x04: passed to the scoring, sign extended */
        uint8_t unknown05[3];
    };

    uint32_t x;                   /* +0x00: the first argument of the evaluator's slot 65 */
    uint32_t y;                   /* +0x04: the second one */
    uint8_t unknown08[0x38];      /* +0x08 .. +0x3F */
    Point *pointsBegin;           /* +0x40 */
    Point *pointsEnd;             /* +0x44 */
};

static_assert(sizeof(EcoCandidateArea::Point) == 8, "EcoCandidateArea::Point size");
static_assert(offsetof(EcoCandidateArea, pointsBegin) == 0x40, "EcoCandidateArea::pointsBegin");
static_assert(offsetof(EcoCandidateArea, pointsEnd) == 0x44, "EcoCandidateArea::pointsEnd");

} /* namespace engine::economyai */

#endif
