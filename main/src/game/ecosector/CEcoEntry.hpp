/* game/ecosector/CEcoEntry.hpp - CEcoEntry: the view of a CEcoSector that SetByte1E (0x49DB70) is called on (CEcoManager's slot
   80). Only the byte it writes is used; the name is provisional. Namespace game::ecosector. */
#ifndef S4R_CECOENTRY_HPP
#define S4R_CECOENTRY_HPP

#include "msvc6.h"

namespace game::ecosector {

struct CEcoEntry {
    uint8_t unknown00[0x1E]; /* +0x00..+0x1D: see CEcoSector */
    /* +0x1E: the byte limitMargin of CEcoSector (the same entry: slots 79 and 80 read it through IndexedEntry as a CEcoSector).
       SetByte1E (0x49DB70) writes it clamped to 0..99, slot 79 (0x4FBD10) reads it. */
    uint8_t limitMargin;

    /* 0x49DB70 (thiscall, one stack argument, ret 4): clamps the value to 0..99, stores it at +0x1E and returns it */
    uint32_t SetByte1E(int32_t value);
};

static_assert(offsetof(CEcoEntry, limitMargin) == 0x1E, "CEcoEntry::limitMargin");

} /* namespace game::ecosector */

/* the hook entries (GameStart.cpp) */
uint32_t CC_THISCALL S4R_CEcoEntry_SetByte1E(game::ecosector::CEcoEntry *self, int32_t value);

#endif
