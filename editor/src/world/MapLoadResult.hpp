/* MapLoadResult.hpp - what 0x41BC20 returns. The names are guesses from the place each value is returned at. */
#ifndef S4E_WORLD_MAPLOADRESULT_HPP
#define S4E_WORLD_MAPLOADRESULT_HPP

#include <stdint.h>

namespace editor {
namespace world {

enum MapLoadResult : int32_t {
    kMapLoaded = 0,
    kMapChecksumWrong = 1,
    kMapOutOfMemory = 2,
    kMapDamaged = 3,
    kMapWrongVersion = 4,
    kMapNotOpened = 5,
    kMapNotEditable = 6 /* a data chunk without the editor marker chunk before it */
};

} // namespace world
} // namespace editor

#endif
