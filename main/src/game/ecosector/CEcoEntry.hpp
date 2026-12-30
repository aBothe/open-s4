/* game/ecosector/CEcoEntry.hpp - CEcoEntry: an entry of the economy tables that CEcoManager's slots 32 (Field8Of, 0x4FBB60) and
   33 (Field4Of, 0x4F77A0) read. Only the two dwords they read are known: +0x04 (field4, read by slot 33) and +0x08 (field8,
   read by slot 32). Bytes +0x00..+0x03 and the rest of the entry are not known and are not read by these functions. The name
   and the layout are provisional until the owners of the entries are rebuilt. Namespace game::ecosector. */
#ifndef S4R_CECOENTRY_HPP
#define S4R_CECOENTRY_HPP

#include "msvc6.h"

namespace game::ecosector {

struct CEcoEntry {
    uint8_t unknown00[4];  /* +0x00: not known */
    int32_t field4;        /* +0x04: read by CEcoManager::Field4Of (slot 33) */
    int32_t field8;        /* +0x08: read by CEcoManager::Field8Of (slot 32) */
    uint8_t unknown0C[0x12]; /* +0x0C..+0x1D: not known */
    /* +0x1E: the byte limitMargin of CEcoSector (the same entry: slots 79 and 80 read it through IndexedEntry as a CEcoSector).
       SetByte1E (0x49DB70) writes it clamped to 0..99, slot 79 (0x4FBD10) reads it. */
    uint8_t limitMargin;

    /* 0x49DB70 (thiscall, one stack argument, ret 4): clamps the value to 0..99, stores it at +0x1E and returns it */
    uint32_t SetByte1E(int32_t value);
};

static_assert(offsetof(CEcoEntry, field4) == 0x04, "CEcoEntry::field4");
static_assert(offsetof(CEcoEntry, field8) == 0x08, "CEcoEntry::field8");
static_assert(offsetof(CEcoEntry, limitMargin) == 0x1E, "CEcoEntry::limitMargin");

} /* namespace game::ecosector */

/* the hook entries (GameStart.cpp) */
uint32_t CC_THISCALL S4R_CEcoEntry_SetByte1E(game::ecosector::CEcoEntry *self, int32_t value);

#endif
