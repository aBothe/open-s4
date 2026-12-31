/* MapData.hpp - creation and release of the two objects that hold the map's data: the one at 0x48DB04 (0x51B98 bytes,
 * constructor 0x425820) and the object catalog at 0x48DB08 (0x494 bytes, constructor 0x4255A0). Static: no object. The
 * name of the class is a guess. */
#ifndef EDITOR_TOOLS_MAPDATA_HPP
#define EDITOR_TOOLS_MAPDATA_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace tools {

class MapData {
public:
    /* 0x417C70 (cdecl, no arguments; ret; returns 0 on failure, else what 0x41B790(map width) returns) */
    static int32_t CC_CDECL Create();

    /* 0x417DB0 (cdecl, no arguments; returns what 0x41BAA0 returns): frees both objects, then 0x41BAA0. */
    static int32_t CC_CDECL Release();
};

} // namespace tools
} // namespace editor

#endif
