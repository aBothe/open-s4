/* game/objects/FerryEntry.hpp - FerryEntry: one of the 24-byte entries of CFerryShip (the vector at +0xB0). The names are
   guesses. */
#ifndef S4R_GAME_OBJECTS_FERRYENTRY_HPP
#define S4R_GAME_OBJECTS_FERRYENTRY_HPP

#include <stdint.h>

namespace game::simulation {

struct FerryEntry {
    uint32_t kind;       /* +0x00 */
    uint32_t subkind;    /* +0x04 */
    int32_t  count;      /* +0x08: live while above zero */
    uint32_t objectId;   /* +0x0C */
    uint32_t packed;     /* +0x10: (cellB << 16) + cellA */
    uint8_t  marked;     /* +0x14: set by MarkEntry */
    uint8_t  flag;       /* +0x15 */
    uint8_t  pad16[2];   /* +0x16 */
};
static_assert(sizeof(FerryEntry) == 24, "FerryEntry is 24 bytes");

} /* namespace game::simulation */

#endif
