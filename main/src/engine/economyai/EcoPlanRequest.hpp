/*
 * EcoPlanRequest.hpp - the second argument of EcoSectorPlanner::BuildKindRecords (0x198130D0) of EconomyAI.dll: a request
 * whose fields that function reads at +0x0C, +0x10, +0x14 and +0x18. The class name and the field names are guesses from
 * the reads (the callers are not ported); the size of the record is not known beyond +0x18.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOPLANREQUEST_HPP
#define S4R_ENGINE_ECONOMYAI_ECOPLANREQUEST_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine {
namespace economyai {

class EcoPlanRequest {
public:
    uint8_t unknownAt00[0x0C];  /* +0x00..+0x0B: not read by BuildKindRecords */
    int32_t key;                /* +0x0C: the key that the row and node searches use (guess) */
    int32_t firstValue;         /* +0x10: tested for zero; an id (guess) */
    int32_t secondValue;        /* +0x14: tested for zero only (guess) */
    int32_t thirdValue;         /* +0x18: a value passed on to the record constructors (guess) */
};

static_assert(offsetof(EcoPlanRequest, key) == 0x0C, "EcoPlanRequest::key");
static_assert(offsetof(EcoPlanRequest, firstValue) == 0x10, "EcoPlanRequest::firstValue");
static_assert(offsetof(EcoPlanRequest, secondValue) == 0x14, "EcoPlanRequest::secondValue");
static_assert(offsetof(EcoPlanRequest, thirdValue) == 0x18, "EcoPlanRequest::thirdValue");

} /* namespace economyai */
} /* namespace engine */

#endif
