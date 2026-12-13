/*
 * game/astar/AStarTilingEnumerate.cpp - EnumeratePath (0x519F80): the path search, then the callback for the
 * start and for each cell of the path (see AStarTiling.hpp).
 *
 * The result buffer of the search is 0x58 bytes: the count at +0xC, the ring index at +0x10 and the ring of 16 positions
 * from +0x14. The callback is stdcall (ret 8) with the x part (the low word) and the y part (the high word) of each position.
 * Until FindPath (0x518730) is rebuilt it is called at its address.
 */
#include "s4.h"
#include "game/MapPosition.hpp"
#include "game/astar/AStarTiling.hpp"

namespace game::astar {

namespace {

typedef int(CC_CDECL *FindPathProc)(unsigned start, unsigned goal, uint8_t *result, unsigned flags);
/* the callback pops its two arguments (ret 8, e.g. 0x43DA20): the original pushes them and never adds esp, 8 */
typedef void(CC_STDCALL *PositionProc)(int x, int y);

}

/* 0x519F80 (cdecl, four arguments: the start, the goal, the callback and the flags; ret 0) */
int EnumeratePath(game::MapPosition start, game::MapPosition goal, void *callback, unsigned flags)
{
    uint8_t buffer[0x58];
    FindPathProc findPath = S4R_AStarTiling_FindPath;
    int found = findPath(static_cast<unsigned>(static_cast<int>(start)), static_cast<unsigned>(static_cast<int>(goal)), buffer, flags);
    if (found <= 0)
        return 0;

    PositionProc position = reinterpret_cast<PositionProc>(callback);
    const game::MapPosition startAt = start;
    position(startAt.FineX(), startAt.FineY());
    int count = *reinterpret_cast<int *>(buffer + 0xC);
    int ring = *reinterpret_cast<int *>(buffer + 0x10);
    while (count > 0) {
        uint32_t entry = *reinterpret_cast<uint32_t *>(buffer + 0x14 + ring * 4);
        count--;
        ring = (ring - 1) & 0xF;
        *reinterpret_cast<int *>(buffer + 0xC) = count;
        *reinterpret_cast<int *>(buffer + 0x10) = ring;
        const game::MapPosition entryAt(static_cast<int>(entry));
        position(entryAt.FineX(), entryAt.FineY());
    }
    return 1;
}

}

int CC_CDECL S4R_EnumeratePath(unsigned start, unsigned goal, void *callback, unsigned flags)
{
    return game::astar::EnumeratePath(game::MapPosition(static_cast<int>(start)), game::MapPosition(static_cast<int>(goal)), callback, flags);
}
