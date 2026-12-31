/* RandomMapParameters.hpp - the 0xB8 bytes that the dialogs pass by value to 0x424490 and on to MapGenerator.dll. Only the
 * fields 0x424490 writes are named; the names are guesses. */
#ifndef S4E_VIEWS_RANDOMMAPPARAMETERS_HPP
#define S4E_VIEWS_RANDOMMAPPARAMETERS_HPP

#include <stddef.h>
#include <stdint.h>

namespace editor {
namespace views {

struct RandomMapParameters {
    struct Player {
        int32_t size;       /* +0: always 0x10 */
        int32_t firstValue; /* +4: the slot's first value of the random map table (guess: the race) */
        int32_t isComputer; /* +8: 1 when the slot's first cell of row 0 has second byte 2 (guess) */
        int32_t unknown0C;
    };
    uint8_t unknown00[0x20];
    int32_t playerCount; /* +0x20 */
    uint8_t unknown24[4];
    Player players[9];   /* +0x28 */
};

static_assert(sizeof(RandomMapParameters) == 0xB8, "RandomMapParameters size");
static_assert(offsetof(RandomMapParameters, playerCount) == 0x20, "RandomMapParameters::playerCount");

} // namespace views
} // namespace editor

#endif
