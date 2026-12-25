/* game/ecosector/EcoSectorKeyScan.hpp - the scan of the eco sector registry for the next sector whose tile has a given key
   (0x5098F0, cdecl, two arguments: the key and the previous sector id; plain ret; returns the id or 0). The name is a guess from
   the code: the scan is through the tiling object's slot 11 (CTiling::PositionOfEcoSector, 0x522DF0). Namespace game::ecosector. */
#ifndef S4R_GAME_ECOSECTOR_ECOSECTORKEYSCAN_HPP
#define S4R_GAME_ECOSECTOR_ECOSECTORKEYSCAN_HPP

#include "msvc6.h"

namespace game::ecosector {
/* 0x5098F0: returns 0 when prev is 0 or not below the registry count (0x779898, signed). Else the scan starts at prev + 1 (or 1 when
   prev is negative) and runs to the count: a sector id below 0x4000 with a sector pointer (0x7798A4 + 4 * id) gets its tile's packed
   position from the tiling object (vtable slot 11, one argument); the cell is y * W + x (W at 0x7D8948); the cell's word of table A
   (0x9A4124) selects a 20-byte record at 0x9040FC whose low word must equal the key. The first such id is returned; else 0. */
int FindSectorIdByKey(unsigned key, int prev);
}

/* the hook entry (cdecl, two arguments; plain ret) */
int CC_CDECL S4R_FindSectorIdByKey(unsigned key, int prev); /* 0x5098F0 */

#endif
