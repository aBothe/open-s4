/* game/roles/SettlerSearchEntry.hpp - SettlerSearchEntry: the 8-byte entries that SettlerTypeEntry::recordAddress points to (the
   records of the job data of a settler type). Entry 0 holds the search callback of the work place; entry 1 the second callback
   (also the test of a cell a plant can go on) and the cell offsets from the footprint's cell to the settler's. */
#ifndef S4R_GAME_ROLES_SETTLERSEARCHENTRY_HPP
#define S4R_GAME_ROLES_SETTLERSEARCHENTRY_HPP

#include <stdint.h>
#include <stddef.h>

namespace game {
namespace roles {

struct SettlerSearchEntry {
    uint32_t callback;   /* +0: the address of the callback (cdecl x, y, argument); 0 for none */
    uint8_t byte04;      /* +4 */
    int8_t offsetX;      /* +5 */
    int8_t offsetY;      /* +6 */
    uint8_t byte07;      /* +7 */
};
static_assert(sizeof(SettlerSearchEntry) == 8, "a settler search entry is 8 bytes");
static_assert(offsetof(SettlerSearchEntry, offsetX) == 5, "offsetX");

}
}

#endif
