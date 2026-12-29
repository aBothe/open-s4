/* game/statistics/PlayerCounterRecord.hpp - PlayerCounterRecord (namespace game::statistics): the per-player counter record of the
 * statistics and the AI, 0x90 bytes at 0x7D1B68 + 0x90 * player (player 1 at 0x7D1BF8; the name is a guess from the use).
 * The fields are read and written by CStatistic (0x4B72F0 to 0x4B7800), by CPriestRole::CastSpell, by CDarkTempleRole and by the
 * AI random table (0x4B7280). The values are coded: the mana is an EncodedMana, valueB is XOR 0x17A65B3C, and a slot word is XOR the
 * key (-1 - slot) * 0x6CB89CBB. The row of slot words is 36 dwords from +0x10 (Slot), so for slots of 8 and more it runs into the
 * next player's record; only the accessor reads it that way. */
#ifndef S4R_PLAYERCOUNTERRECORD_HPP
#define S4R_PLAYERCOUNTERRECORD_HPP

#include "game/CPlayerManager.hpp"
#include <stdint.h>
#include <stddef.h>
#include "game/statistics/EncodedMana.hpp"

namespace game::statistics {

struct PlayerCounterRecord {
    uint32_t flags00;        /* +0x00: bit 0 is set when a coded value of the record changes (its use is not known) */
    EncodedMana mana04;      /* +0x04: the mana of the priests */
    uint32_t statValueB;       /* +0x08: the second coded value (StatValueB, XOR 0x17A65B3C) */
    uint32_t reserved0C;     /* +0x0C: not used by the code that is rebuilt (its use is not known) */
    uint32_t slot10[8];      /* +0x10: the slot words (spell costs of CastSpell; coded with the key of the slot) */
    uint32_t spellCount30[8]; /* +0x30: the counters of the spells (CastSpell adds one to the spell's entry) */
    int32_t  cache50[8];     /* +0x50: the cached counts of SlotCount (-1 when not cached) */
    uint32_t reserved70[8];  /* +0x70: not used by the code that is rebuilt (its use is not known) */

    /* the record of player (the address is 0x7D1B68 + 0x90 * player; no range check, as the original) */
    static PlayerCounterRecord &Of(uint32_t player)
    {
        return *reinterpret_cast<PlayerCounterRecord *>(&::game::CPlayerManager::GameData(static_cast<int>(player)).keyBlock);
    }

    /* the dword at +0x10 + 4 * slot of the player's record: the row of slot words, 36 dwords a player from 0x7D1B78 (the
       slot index may be past the 8 slots of the record; it is a byte offset from the record) */
    static uint32_t &Slot(uint32_t player, uint32_t slot)
    {
        return *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(&Of(player)) + 0x10u + 4u * slot);
    }
};

static_assert(sizeof(PlayerCounterRecord) == 0x90, "PlayerCounterRecord is 0x90 bytes");
static_assert(offsetof(PlayerCounterRecord, mana04) == 0x04, "PlayerCounterRecord::mana04");
static_assert(offsetof(PlayerCounterRecord, statValueB) == 0x08, "PlayerCounterRecord::statValueB");
static_assert(offsetof(PlayerCounterRecord, slot10) == 0x10, "PlayerCounterRecord::slot10");
static_assert(offsetof(PlayerCounterRecord, spellCount30) == 0x30, "PlayerCounterRecord::spellCount30");
static_assert(offsetof(PlayerCounterRecord, cache50) == 0x50, "PlayerCounterRecord::cache50");

} /* namespace game::statistics */

#endif
