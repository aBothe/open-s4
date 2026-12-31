#ifndef S4R_MSVC6_STRINGINTPAIR_HPP
#define S4R_MSVC6_STRINGINTPAIR_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace msvc6 {

/* std::pair<const std::string, int>: the element of the string-keyed maps */
struct StringIntPair {
    MsvcString key;
    int32_t    value;
};

static_assert(sizeof(StringIntPair) == 0x14, "msvc6::StringIntPair");

} /* namespace msvc6 */

#endif
