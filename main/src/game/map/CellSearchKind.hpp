/* game/map/CellSearchKind.hpp - one 16-byte record of the table at 0x629228 (guess: no RTTI; the name is from the use). The
   settler types' "search" items are built from it (CSettlers::LoadXml): the roles call the function on a cell. */
#ifndef S4R_GAME_MAP_CELLSEARCHKIND_HPP
#define S4R_GAME_MAP_CELLSEARCHKIND_HPP

#include <stddef.h>
#include <stdint.h>

namespace game::map {

struct CellSearchKind {
    const void *find;        /* cdecl (x, y), two of them (x, y, flags); nonzero accepts the cell */
    int32_t     unknown04;   /* 0 or 1; no reader known */
    int32_t     cellOffsetX; /* the low byte is read: from the settler's cell to the found one */
    int32_t     cellOffsetY;
};
static_assert(sizeof(CellSearchKind) == 0x10, "a cell search kind is 16 bytes");
static_assert(offsetof(CellSearchKind, cellOffsetX) == 0x08, "cellOffsetX");
static_assert(offsetof(CellSearchKind, cellOffsetY) == 0x0C, "cellOffsetY");

} /* namespace game::map */

#endif
