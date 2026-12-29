/* game/roles/SettlerTables.hpp - the settler type data that was at 0x72E0B4..0x731D90 of the exe: the flag and class bytes
   of the types, the 350 settler type entries and the values CSettlers::LoadXml derives from them. One block, because readers
   index past the end of the entries into the values behind them. */
#ifndef S4R_GAME_ROLES_SETTLERTABLES_HPP
#define S4R_GAME_ROLES_SETTLERTABLES_HPP

#include <stddef.h>
#include "msvc6.h"
#include "game/roles/SettlerTypeEntry.hpp"

namespace game {
namespace roles {

struct SettlerTables {
    static constexpr unsigned kTypeCount = 0x46;
    static constexpr unsigned kEntryCount = 5 * kTypeCount;

    uint8_t typeFlags[kTypeCount];        /* 0x72E0B4: by type number */
    uint8_t pad046[2];
    uint8_t classBytes[kTypeCount];       /* 0x72E0FC */
    uint8_t pad08E[2];
    uint32_t sabotageChance;              /* 0x72E144 */
    SettlerTypeEntry entries[kEntryCount]; /* 0x72E148: index = type + 70 * race */
    uint32_t scaledPercents[3];           /* 0x731D70 */
    uint32_t raceDamageScale[5];          /* 0x731D7C */

    static SettlerTables &Instance() { alignas(4) static uint8_t storage[0x3CDC]; return *reinterpret_cast<SettlerTables *>(storage); }
};

static_assert(sizeof(SettlerTables) == 0x3CDC, "the settler tables are 0x72E0B4..0x731D90");
static_assert(offsetof(SettlerTables, classBytes) == 0x48, "class bytes");
static_assert(offsetof(SettlerTables, sabotageChance) == 0x90, "sabotage chance");
static_assert(offsetof(SettlerTables, entries) == 0x94, "entries");
static_assert(offsetof(SettlerTables, raceDamageScale) == 0x3CC8, "race damage scale");

}
}

#endif
