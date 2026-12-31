/* crt/DecimalDigits.hpp - a double as MSVCRT.DLL converts it to decimal digits (its _fltout2 and $I10_OUTPUT). */
#pragma once

namespace crt {

struct DecimalDigits {
    static constexpr int kCount = 17; /* what msvcrt converts a double to */

    char digits[kCount + 2]; /* filled up with '0' to kCount, then NUL */
    int  point;              /* the value is 0.d1 d2 d3.. * 10^point */
    bool negative;

    explicit DecimalDigits(double value);
};

} /* namespace crt */
