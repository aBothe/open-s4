/* game/ecosector/KeySlot.hpp - one entry of the key table at 0x627FF8 (8-byte entries; the list ends with the key 0). The key
   is a kind or a good key of the sector's byte table (CEcoSector::bytes358, at +0x358), the slot is a byte offset from +0x358
   (a guess from the uses: AddToBytes358, the ecosector sums and the barrack's step). */
#ifndef S4R_GAME_ECOSECTOR_KEYSLOT_HPP
#define S4R_GAME_ECOSECTOR_KEYSLOT_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::ecosector {

struct KeySlot {
    uint32_t key;  /* +0: the key; 0 ends the list */
    int32_t  slot; /* +4: the byte offset from bytes358 (-1 for the terminator) */

    /* 0x627FF8: the key table */
    static const KeySlot *Table();
};

static_assert(sizeof(KeySlot) == 8, "KeySlot size");
static_assert(offsetof(KeySlot, slot) == 4, "KeySlot::slot");

#include "KeySlot_Table.inc"

inline const KeySlot *KeySlot::Table() { return kKeySlots; }

} /* namespace game::ecosector */

#endif
