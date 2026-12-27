/**
 * @file FloatSectorCode.cpp
 * @brief util::FloatSectorCode (FloatSectorCode.hpp): a table code of a float pair.
 */
#include "s4.h"
#include "util/FloatSectorCode.hpp"

namespace util {

/* 0x51BC20 (cdecl, two float arguments: a, b; plain ret; returns eax). Listing: x87 fcomp on 2b against a, 2a against b and -b against a;
   the status word bits C0 and C3 decide. Doubling and negation are exact, so double compares give the same result as the x87 ones. */
uint32_t FloatSectorCode::Of(float a, float b)
{
    const bool isUnordered = (a != a) || (b != b);
    const double twiceA = 2.0 * static_cast<double>(a);
    const double twiceB = 2.0 * static_cast<double>(b);
    const double first = static_cast<double>(a);
    const double second = static_cast<double>(b);

    const uint32_t upperHalfFlag = (isUnordered || twiceB < first) ? 0u : 1u;
    const uint32_t lowerHalfFlag = (isUnordered || twiceA <= second) ? 1u : 0u;
    const bool isNegatedSecondAboveFirst = !isUnordered && (-second > first);

    const uint32_t index = (isNegatedSecondAboveFirst ? 4u : 0u) + 2u * lowerHalfFlag + upperHalfFlag;
    return *reinterpret_cast<const uint8_t *>(kTableAddress + index);
}

} /* namespace util */

uint32_t CC_CDECL S4R_FloatSectorCode_Of_51BC20(float a, float b)
{
    const uint32_t code = util::FloatSectorCode::Of(a, b);
    S4R_NO_TAIL_JUMP(); /* keeps the plain ret of this function */
    return code;
}
