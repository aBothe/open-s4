/* CellVariants.hpp - the variant byte of each cell (CellInformation()[cell].unknown3), set from the landscape type (0x41FB50).
 * The names are guesses from use. */
#ifndef S4E_WORLD_CELLVARIANTS_HPP
#define S4E_WORLD_CELLVARIANTS_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace world {

class CellVariants {
public:
    /* 0x41FB50 (cdecl, one argument: randomized; ret; no value in eax). First clears the counter of the building list
     * (0x415C80). Without the argument, every cell gets the variant 0 and its mark is updated (0x423E20). With it, the
     * types 0..7 and 96..99 get 1 + a random value below 15, the types 32 and 34 get a group value (0x10, 0x20, 0x30, 0x40
     * or 0x50, chosen by a random value below 11) plus 1 + a random value below 15, and all other types get 0. */
    static void CC_CDECL Assign(int32_t randomized);
};

} // namespace world
} // namespace editor

#endif
