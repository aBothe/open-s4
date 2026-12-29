/* game/ecosector/SectorKeyEntry.hpp - one entry of the key tables of CEcoSector (0x64FFB0 and 0x64FFE0): a key and a slot.
   The name is a guess from the uses (KeyValueByte, KeyedSectorByte, ProcessPendingKinds, ProcessKindFlags). */
#ifndef S4R_GAME_ECOSECTOR_SECTORKEYENTRY_HPP
#define S4R_GAME_ECOSECTOR_SECTORKEYENTRY_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::ecosector {

struct SectorKeyEntry {
    uint32_t key;  /* +0x00: the key; some scans end the table at a zero key */
    uint32_t slot; /* +0x04: the index of the sector's byte for the key (keyedSectorBytes or keyValueSectorBytes); -1 for none */
};
static_assert(sizeof(SectorKeyEntry) == 8, "SectorKeyEntry");
static_assert(offsetof(SectorKeyEntry, slot) == 4, "SectorKeyEntry::slot");

} /* namespace game::ecosector */

#endif
