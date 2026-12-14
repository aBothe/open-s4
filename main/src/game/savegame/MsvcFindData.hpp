/* game/savegame/MsvcFindData.hpp - MsvcFindData */
#ifndef S4R_GAME_SAVEGAME_MSVCFINDDATA_HPP
#define S4R_GAME_SAVEGAME_MSVCFINDDATA_HPP

#include "msvc6.h"

namespace msvc6 {

struct MsvcFindData { unsigned attrib; int32_t timeCreate, timeAccess, timeWrite; uint32_t size; char name[260]; };

} /* namespace msvc6 */

#endif
