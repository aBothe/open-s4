/* util/FloatSectorCode.hpp - a table code of a float pair (a free helper: no class owns it; the name is a guess). The code is a byte of
   the game's table at 0x5F8000, read at run time, so the table's values stay the game's. */
#ifndef S4R_UTIL_FLOATSECTORCODE_HPP
#define S4R_UTIL_FLOATSECTORCODE_HPP

#include "msvc6.h"

namespace util {

struct FloatSectorCode {
    /* the codes, indexed by 0..7 (0x5F8000 of the original); HexDirection reads the same table */
    static constexpr uint8_t kCodes[8] = {0, 1, 2, 2, 5, 3, 4, 3};

    /* 0x51BC20 (cdecl, two float arguments: a, b; plain ret; returns eax): the index is 4 when -b > a, plus 2 when 2a <= b, plus 1 when
       2b >= a; each compare is exact (doubling and negation do not round). A NaN gives the x87 unordered result (the test sees C0 set):
       2b >= a is then 0, 2a <= b and -b <= a are then 1. */
    static uint32_t Of(float a, float b);
};

} /* namespace util */

/* the hook entry (cdecl, plain ret) */
uint32_t CC_CDECL S4R_FloatSectorCode_Of_51BC20(float a, float b); /* 0x51BC20 (cdecl, plain ret) */

#endif
