/* game/map/MapFlag.hpp - MapFlag */
#ifndef S4R_GAME_MAPFLAG_HPP
#define S4R_GAME_MAPFLAG_HPP

#include "msvc6.h"

namespace game::map {

/* The bits of the map flags (the third value of MA_GetMapData, read in CGameSettings::LoadMap). Each one is named
 * after the field it sets; the meaning of the bit is known only where the field's use is known. The test maps have
 * the flags 0. */
enum MapFlag : unsigned {
    MAP_FLAG_316        = 0x001, /* m_316 (only with a map data value of 1) */
    MAP_FLAG_317        = 0x002, /* m_317 */
    MAP_FLAG_318        = 0x004, /* m_318 (inverted; only with a map data value of 1) */
    MAP_FLAG_NO_PREVIEW = 0x008, /* m_315 is the inverse: the preview of the map is not made when set */
    MAP_FLAG_310        = 0x010, /* m_310 (only when the map has more than one team) */
    MAP_FLAG_311        = 0x020, /* m_311 (only when the map has more than one team) */
    MAP_FLAG_4AF        = 0x040, /* m_4af (overwrites map property 2, see LoadMap) */
    MAP_FLAG_80         = 0x080, /* not named: with mode 8 or this bit, m_30c is 1 */
    MAP_FLAG_4B0        = 0x100, /* m_4b0 (the savegame header keeps it in bit 20) */
    MAP_FLAG_4B1        = 0x200, /* m_4b1 (the savegame header keeps it in bit 21) */
};

} /* namespace game::map */

#endif
