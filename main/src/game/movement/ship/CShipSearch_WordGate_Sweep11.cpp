/* game/movement/ship/CShipSearch_WordGate_Sweep11.cpp - two ship search gates (0x526E00 and 0x526E40): the search runs on a cell
   only when the cell's word in CellWords() is nonzero. The argument is a packed position, y in the high word and x in the low word
   (game::map::MapPosition). The cell index is y * Size() + x, with the signed y. */
#include "msvc6.h"
#include "game/map/Landscape.hpp"
#include "game/movement/ship/CShipSearch.hpp"

namespace game {
namespace movement {
namespace ship {

namespace {

/* the cell index of a packed position (the original's sar 16, imul with the map size, and the add of the low word) */
uint32_t PackedPositionCellIndex(uint32_t position)
{
    const int32_t y = static_cast<int32_t>(position) >> 16;
    const uint32_t x = position & 0xFFFFu;
    return static_cast<uint32_t>(y) * static_cast<uint32_t>(game::map::Landscape::Get().Size()) + x;
}

}

/* 0x526E00 (cdecl, one argument: the position; plain ret; returns eax): RegisterAndMark(position) when the cell's word is nonzero;
   otherwise the argument with its low byte cleared (the original's xor al, al leaves the rest of eax) */
uint32_t CShipSearch::RegisterAndMarkWhenWordSet(uint32_t position)
{
    const uint16_t cellWord = game::map::Landscape::Get().CellWords()[PackedPositionCellIndex(position)];
    if (cellWord == 0) {
        return position & 0xFFFFFF00u;
    }
    return static_cast<uint32_t>(RegisterAndMark(game::map::MapPosition(static_cast<int>(position))));
}

/* 0x526E40 (cdecl, one argument: the position; plain ret; returns eax): RemoveAndRecompute(position) when the cell's word is nonzero;
   otherwise the argument with its low byte cleared */
uint32_t CShipSearch::RemoveAndRecomputeWhenWordSet(uint32_t position)
{
    const uint16_t cellWord = game::map::Landscape::Get().CellWords()[PackedPositionCellIndex(position)];
    if (cellWord == 0) {
        return position & 0xFFFFFF00u;
    }
    return static_cast<uint32_t>(RemoveAndRecompute(game::map::MapPosition(static_cast<int>(position))));
}

}
}
}

/* 0x526E00 (cdecl, one argument; plain ret; returns eax) */
uint32_t CC_CDECL S4R_ShipSearch_RegisterAndMarkWhenWordSet(uint32_t position)
{
    uint32_t result = game::movement::ship::CShipSearch::RegisterAndMarkWhenWordSet(position);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x526E40 (cdecl, one argument; plain ret; returns eax) */
uint32_t CC_CDECL S4R_ShipSearch_RemoveAndRecomputeWhenWordSet(uint32_t position)
{
    uint32_t result = game::movement::ship::CShipSearch::RemoveAndRecomputeWhenWordSet(position);
    S4R_NO_TAIL_JUMP();
    return result;
}
