/*
 * game/movement/ship/CShipSearch.cpp - the ship's path search and its checks (CShipSearch):
 *  - RemoveAndRecompute (0x526D90, cdecl, the cell): when the registry removes the cell (CShipRegistryLeaves::RemoveCell),
 *    the coast is recomputed (CShipCoast::Recompute, 0x526BB0); the result is 1 then, else 0. The original ignores this
 *    result in the search (its bl is overwritten), so the search does not use it.
 *  - RegisterAndMark (0x526CF0, cdecl, the cell): when the cell's ship word has (word & 0xCB00) == 0xC000 and the registry
 *    registers the cell (RegisterCell), the cell is marked (CShipMark::MarkCell, 0x526AE0) and the result is 1, else 0.
 *    The search ignores it too.
 *  - Search (0x525490, thiscall, three arguments start, goal, out; ret 0xC; slot 17 of the ship vtable): RemoveAndRecompute on
 *    the start, the CAStar64 search of the ship object (0x8079D8) with the arguments, RegisterAndMark on the start, and the
 *    search's result.
 * Names are by use; verified by reading only (the walk save does not reach the ship search's registry branches).
 */
#include "game/map/Landscape.hpp"
#include "msvc6.h"
#include "game/movement/ship/CShipSearch.hpp"
#include "game/movement/ship/CWalkingShip.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/movement/ship/CShipRegistryLeaves.hpp"
#include "game/movement/ship/CShipCoast.hpp"
#include "game/movement/ship/CShipMark.hpp"
#include "game/movement/CAStar64Ship.hpp"

namespace game {
namespace movement {
namespace ship {

/* 0x526D90 */
int CShipSearch::RemoveAndRecompute(game::map::MapPosition cell)
{
    if (CShipRegistryLeaves::RemoveCell(cell) == 0)
        return 0;
    CShipCoast::Recompute(cell);
    return 1;
}

/* 0x526CF0 */
int CShipSearch::RegisterAndMark(game::map::MapPosition cell)
{
    int W = game::map::Landscape::Get().Size();
    int c = (int)cell.y * W + (int)cell.x;
    uint16_t *words = game::map::Landscape::Get().ShipWords();
    if ((words[c] & 0xCB00) != 0xC000)
        return 0;
    if (CShipRegistryLeaves::RegisterCell(cell) == 0)
        return 0;
    CShipMark::MarkCell(cell);
    return 1;
}

/* 0x526D40 (cdecl, one argument: the cell; returns 1 or 0; the name is a guess, see CShipSearch.hpp) */
int CShipSearch::CanRegister(game::map::MapPosition cell)
{
    int W = game::map::Landscape::Get().Size();
    int c = (int)cell.y * W + (int)cell.x;
    uint16_t *words = game::map::Landscape::Get().ShipWords();
    if ((words[c] & 0xCB00) != 0xC000)
        return 0;
    return CShipRegistryLeaves::FindFreeSlot(cell) != nullptr ? 1 : 0;
}

/* 0x526DC0 (cdecl, two arguments: to, from; the caller pops 8): RemoveAndRecompute(from), then RegisterAndMark(to);
   when that fails and the removal succeeded, RegisterAndMark(from) restores the old cell. Returns true when the
   registration of to succeeded. The name is a guess. */
bool CShipSearch::RemoveAndRegister(game::map::MapPosition to, game::map::MapPosition from)
{
    const int removed = RemoveAndRecompute(from);
    if (RegisterAndMark(to))
        return true;
    if (removed)
        RegisterAndMark(from);
    return false;
}

/* 0x525490 */
int CShipSearch::Search(game::map::MapPosition start, game::map::MapPosition goal, uint8_t *out)
{
    RemoveAndRecompute(start);
    int ok = CAStar64Ship::Instance().Search(start, goal, out) ? 1 : 0;
    RegisterAndMark(start);
    return ok;
}

}
}
}

int game::movement::ship::CWalkingShip::Search(int start, int goal, uint8_t *out)
{
    return game::movement::ship::CShipSearch::Search(game::map::MapPosition(start), game::map::MapPosition(goal), out);
}

int CC_THISCALL S4R_CWalkingShip_Search(game::movement::CWalking *self, int start, int goal, uint8_t *out)
{
    return static_cast<game::movement::ship::CWalkingShip *>(self)->CWalkingShip::Search(start, goal, out);
}

int CC_CDECL S4R_ShipSearch_RemoveAndRecompute(uint32_t cell)
{
    return game::movement::ship::CShipSearch::RemoveAndRecompute(game::map::MapPosition(cell));
}
int CC_CDECL S4R_ShipSearch_RegisterAndMark(uint32_t cell)
{
    return game::movement::ship::CShipSearch::RegisterAndMark(game::map::MapPosition(cell));
}
int CC_CDECL S4R_ShipSearch_CanRegister(uint32_t cell)
{
    int r = game::movement::ship::CShipSearch::CanRegister(game::map::MapPosition(cell));
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
int CC_CDECL S4R_ShipSearch_RemoveAndRegister(uint32_t to, uint32_t from)
{
    return game::movement::ship::CShipSearch::RemoveAndRegister(game::map::MapPosition(to), game::map::MapPosition(from)) ? 1 : 0;
}
