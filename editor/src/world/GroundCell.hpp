/* GroundCell.hpp - one cell of the landscape grid at 0x48DB18 (four bytes; the map is width * width cells). The member
 * names are guesses from the functions of src\world\ that read and write them. */
#ifndef S4E_WORLD_GROUNDCELL_HPP
#define S4E_WORLD_GROUNDCELL_HPP

#include <stdint.h>

namespace editor {
namespace world {

struct GroundCell {
    uint8_t height; /* +0 (guess) */
    uint8_t type;   /* +1: the landscape type (guess; up to 8: water) */
    uint8_t flags;  /* +2 (guess) */
    uint8_t state;  /* +3 (guess) */
};

static_assert(sizeof(GroundCell) == 4, "GroundCell is four bytes");

} // namespace world
} // namespace editor

#endif
