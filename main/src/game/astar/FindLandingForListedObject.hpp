/* game/astar/FindLandingForListedObject.hpp - chooses one object of a list of ids and runs the landing search from its position
   (0x4679E0, cdecl, three arguments: the id list (ObjectIdVector), the goal as a packed position, the output of four dwords;
   plain ret; returns eax: 0, or the result of FindPathLandingCell).
   The choice: the first id whose object has type 0x2C and kind byte bit 0 set; when there is none, the first id of the list.
   The name is a guess: no caller of 0x4679E0 was found in S4_Main.exe (no direct call, no stored pointer). Namespace game::astar. */
#ifndef S4R_GAME_ASTAR_FINDLANDINGFORLISTEDOBJECT_HPP
#define S4R_GAME_ASTAR_FINDLANDINGFORLISTEDOBJECT_HPP

#include "msvc6.h"
#include "game/astar/ObjectIdVector.hpp"

namespace game::astar {
/* 0x4679E0: an empty list (null begin or no ids) clears the output and returns 0; otherwise the chosen object's position (dword +0x18)
   is the start of FindPathLandingCell (0x467AA0) with the goal and the output. */
int FindLandingForListedObject(const ObjectIdVector *ids, unsigned goal, int32_t *out);
}

/* the hook entry (cdecl, three arguments; plain ret) */
int CC_CDECL S4R_FindLandingForListedObject(const game::astar::ObjectIdVector *ids, unsigned goal, int32_t *out); /* 0x4679E0 */

#endif
