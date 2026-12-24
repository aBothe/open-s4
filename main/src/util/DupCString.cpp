/* util/DupCString.cpp - 0x59F0B0: the copy of a C string on the game's heap (see DupCString.hpp).
 * As the original: no check for a NULL argument or a failed allocation. */
#include "util/DupCString.hpp"
#include "util/GameHeap.hpp"

namespace util {

char *DupCString(const char *s)
{
    size_t n = 1;
    while (s[n - 1])
        n++;
    char *d = (char *)::operator new(n);
    for (size_t i = 0; i < n; i++)
        d[i] = s[i];
    return d;
}

}

/* hook entry point */
char *CC_CDECL S4R_DupCString(const char *s) { return util::DupCString(s); }
