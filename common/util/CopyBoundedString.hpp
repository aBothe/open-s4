/* util/CopyBoundedString.hpp - BB_Support.dll's bounded string copy */
#ifndef S4R_COPYBOUNDEDSTRING_HPP
#define S4R_COPYBOUNDEDSTRING_HPP

#include <stdint.h>

namespace util {

/* copies at most size - 1 characters and terminates; nothing when destination is NULL or size is 0 */
inline void CopyBoundedString(char *destination, const char *source, uint32_t size)
{
    if (destination == nullptr || size == 0)
        return;
    uint32_t i = 0;
    if (source != nullptr) {
        for (; i < size - 1 && source[i] != 0; ++i)
            destination[i] = source[i];
    }
    destination[i] = 0;
}

} /* namespace util */

#endif
