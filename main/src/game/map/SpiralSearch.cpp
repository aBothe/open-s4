/* game/map/SpiralSearch.cpp - SpiralSearch::Init (0x46A8C0), SpiralSearch::Step (0x51E280) and the cell test
   SpiralSearch::CellObjectId (0x51E360: the object id of a cell whose object has kind 1 through 0x402D70, else 0), with
   their hook thunks. The object table is 0x738A4C (one pointer per id). */
#include "game/map/SpiralSearch.hpp"
#include "game/map/Landscape.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectFlags.hpp"

namespace game::map {

namespace {

/* the step table: 4 bytes per step, the signed dx and dy first (0x66E6EC) */
constexpr uint32_t kStepTable = 0x0066E6ECu;
/* the count table: a word per kind, 4 bytes apart (0x66E5BE) */
constexpr uint32_t kCountTable = 0x0066E5BEu;
/* the object table: a pointer per object id (0x738A4C) */
constexpr uint32_t kObjectTable = 0x00738A4Cu;
/* the word table of the cells: a pointer, then one word per cell (0x681E08); read by CellObjectId (0x51E360) */
constexpr uint32_t kCellWordTable = 0x00681E08u;

} /* namespace */

/* 0x46A8C0 */
void SpiralSearch::Init(int32_t startX, int32_t startY, uint32_t kind)
{
    index = 0;
    x = startX;
    y = startY;
    count = GAME_VAR(uint16_t, kCountTable + 4u * kind);
}

/* 0x51E360 (cdecl, one stack argument; plain ret): the word of the cell is the object id; the id when that object is
   a settler (KindOneIdOrZero), else 0. A zero word gives 0 without the call. */
uint32_t SpiralSearch::CellObjectId(int32_t cell)
{
    const uint16_t *const words = GAME_VAR(const uint16_t *, kCellWordTable);
    const uint32_t word = words[cell];
    if (word == 0)
        return 0;
    return game::simulation::CObjectList::KindOneIdOrZero(word);
}

/* 0x51E280 */
bool SpiralSearch::Step(game::simulation::ObjectBase **found)
{
    for (;;) {
        /* the top of the search: stop once the index is past the last step */
        if (index > count)
            return false;
        const int32_t startX = x;
        const int32_t startY = y;
        const int32_t size = game::map::Landscape::Get().Size();

        /* take steps until the cell is on the map (both coordinates below the size, as unsigned) */
        int32_t cellX = 0;
        int32_t cellY = 0;
        for (;;) {
            const int32_t step = index;
            cellX = startX + GAME_VAR(int8_t, kStepTable + 4u * static_cast<uint32_t>(step));
            cellY = startY + GAME_VAR(int8_t, kStepTable + 4u * static_cast<uint32_t>(step) + 1u);
            index = step + 1;
            if (static_cast<uint32_t>(cellX) < static_cast<uint32_t>(size) &&
                static_cast<uint32_t>(cellY) < static_cast<uint32_t>(size))
                break;
            if (step + 1 > count)
                return false;
        }

        foundX = cellX;
        foundY = cellY;
        const int32_t cell = size * cellY + cellX;
        const uint32_t id = CellObjectId(cell);
        if (id == 0)
            continue;

        game::simulation::ObjectBase *const obj =
            reinterpret_cast<game::simulation::ObjectBase *const *>(static_cast<uintptr_t>(kObjectTable))[id];
        /* the object must have the flag bit 25 */
        if (!obj->HasFlag(game::simulation::ObjectFlags::Bit25))
            continue;
        /* the class nibble of its flags must be in limit */
        const uint32_t classBit = 1u << obj->FlagClass();
        if ((limit & classBit) == 0)
            continue;
        /* the owner's bit in mask: (1 << player) >> 1, as the original's shl and sar */
        const int32_t playerBit = static_cast<int32_t>(1u << obj->Player()) >> 1;
        if ((mask & static_cast<uint32_t>(playerBit)) == 0)
            continue;

        *found = obj;
        return true;
    }
}

} /* namespace game::map */

/* 0x46A8C0 (thiscall, three stack arguments; ret 0xC): the constructor; the original returns this in eax */
game::map::SpiralSearch *CC_THISCALL S4R_SpiralSearch_Construct(game::map::SpiralSearch *self, int32_t x, int32_t y,
                                                              uint32_t kind)
{
    self->Init(x, y, kind);
    return self;
}

/* 0x51E280 (thiscall, one stack argument; ret 4) */
bool CC_THISCALL S4R_SpiralSearch_Step(game::map::SpiralSearch *self, game::simulation::ObjectBase **found)
{
    return self->Step(found);
}

/* 0x51E360 (cdecl, one stack argument; plain ret) */
uint32_t CC_CDECL S4R_SpiralSearch_CellObjectId(int32_t cell)
{
    const uint32_t result = game::map::SpiralSearch::CellObjectId(cell);
    S4R_NO_TAIL_JUMP();
    return result;
}
