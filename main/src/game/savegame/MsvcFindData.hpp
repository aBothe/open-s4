/* game/savegame/MsvcFindData.hpp - MsvcFindData */
#pragma once

#include "msvc6.h"

namespace msvc6 {

struct MsvcFindData { unsigned attrib; int32_t timeCreate, timeAccess, timeWrite; uint32_t size; char name[260]; };

} /* namespace msvc6 */
