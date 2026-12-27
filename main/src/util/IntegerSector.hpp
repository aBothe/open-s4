/* util/IntegerSector.hpp - the sector of an integer vector (a free helper: no class owns it). The name is a guess from the result:
   0 for (0, 0), otherwise 0..5 for the vector folded into a half plane. The callers are not identified yet. */
#ifndef S4R_UTIL_INTEGERSECTOR_HPP
#define S4R_UTIL_INTEGERSECTOR_HPP

#include "msvc6.h"

namespace util {

struct IntegerSector {
    /* 0x51BA40 (cdecl, two arguments: x, y; plain ret; returns eax): 0 for (0, 0). Otherwise the vector is negated when y < 0 or
       when y == 0 and x < 0 (that flag adds 3), then 1 is added when x <= y and 1 more when x <= 0. Negation wraps as in the original. */
    static int32_t Of(int32_t x, int32_t y);
};

} /* namespace util */

/* the hook entry (cdecl, plain ret) */
int32_t CC_CDECL S4R_IntegerSector_Of_51BA40(int32_t x, int32_t y); /* 0x51BA40 (cdecl, plain ret) */

#endif
