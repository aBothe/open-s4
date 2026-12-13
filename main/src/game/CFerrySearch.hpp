/* game/CFerrySearch.hpp - the search for a ferry ship next to a cell (a guess: no RTTI class of its own; the ferry ship's
   class is not rebuilt yet). */
#ifndef S4R_CFERRYSEARCH_HPP
#define S4R_CFERRYSEARCH_HPP

#include "msvc6.h"

namespace game {

class CFerrySearch {
public:
    /* 0x46C610 (cdecl, two arguments x and y; ret 0): scans the neighbour offsets (the table at 0x66E6ED, count in the
       word at 0x66E5C6, inclusive) for an occupied cell (its object id in the cell word table 0x681E08) and returns that
       object cast to the ferry ship type (__RTDynamicCast, the original import 0x5B03B0), or null. The scan stops at the
       first occupied cell, even when the cast fails. */
    static void *Find(int x, int y);
};

}

/* the hook entry (cdecl; ret 0) */
void *CC_CDECL S4R_CFerrySearch_Find(int x, int y);

#endif
