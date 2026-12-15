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
};

static_assert(offsetof(CEcoEntry, field4) == 0x04, "CEcoEntry::field4");
static_assert(offsetof(CEcoEntry, field8) == 0x08, "CEcoEntry::field8");

} /* namespace game::ecosector */

#endif
