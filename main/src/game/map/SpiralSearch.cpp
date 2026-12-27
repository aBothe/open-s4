/* game/map/SpiralSearch.cpp - SpiralSearch::Init (0x46A8C0), SpiralSearch::Step (0x51E280) and the cell test
   SpiralSearch::CellObjectId (0x51E360: the object id of a cell whose object has kind 1 through 0x402D70, else 0), with
   their hook thunks. The object table is 0x738A4C (one pointer per id). */
#include "game/map/SpiralSearch.hpp"
#include "game/map/CFogging.hpp"
#include "game/map/Landscape.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectFlags.hpp"

namespace game::map {

namespace {

/* the step table: 4 bytes per step, the signed dx and dy first (0x66E6EC, the table of WalkTables::Spiral); the name is by use */
inline int8_t &StepDx(uint32_t step) { return GAME_VAR(int8_t, 0x0066E6ECu + 4u * step); }
inline int8_t &StepDy(uint32_t step) { return GAME_VAR(int8_t, 0x0066E6ECu + 4u * step + 1u); }
/* the count table: a word per kind, 4 bytes apart (0x66E5BE, the table that CFogging::SightRingCount also reads); name by use */
inline uint16_t &CountForKind(uint32_t kind) { return CFogging::SightRingCount(kind); }

} /* namespace */

/* 0x46A8C0 */
void SpiralSearch::Init(int32_t startX, int32_t startY, uint32_t kind)
{
    index = 0;
    x = startX;
    y = startY;
    count = CountForKind(kind);
}

/* 0x51E360 (cdecl, one stack argument; plain ret): the word of the cell is the object id; the id when that object is
   a settler (KindOneIdOrZero), else 0. A zero word gives 0 without the call. */
uint32_t SpiralSearch::CellObjectId(int32_t cell)
{
    const uint32_t word = Landscape::Get().CellWords()[cell];
    if (word == 0)
        return 0;
    return game::simulation::CObjectList::KindOneIdOrZero(word);
}

/* 0x51E280 */
uint32_t SpiralSearch::Step(game::simulation::ObjectBase **found)
{
    for (;;) {
        /* the top of the search: stop once the index is past the last step */
        if (index > count)
            return static_cast<uint32_t>(count) & ~0xFFu;
        const int32_t startX = x;
        const int32_t startY = y;
        const int32_t size = game::map::Landscape::Get().Size();

        /* take steps until the cell is on the map (both coordinates below the size, as unsigned) */
        int32_t cellX = 0;
        int32_t cellY = 0;
        for (;;) {
            const int32_t step = index;
            cellX = startX + StepDx(static_cast<uint32_t>(step));
            cellY = startY + StepDy(static_cast<uint32_t>(step));
            index = step + 1;
            if (static_cast<uint32_t>(cellX) < static_cast<uint32_t>(size) &&
                static_cast<uint32_t>(cellY) < static_cast<uint32_t>(size))
                break;
            if (step + 1 > count)
                return static_cast<uint32_t>(size) & ~0xFFu;
        }

        foundX = cellX;
        foundY = cellY;
        const int32_t cell = size * cellY + cellX;
        const uint32_t id = CellObjectId(cell);
        if (id == 0)
            continue;

        game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[id];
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
        return (static_cast<uint32_t>(reinterpret_cast<uintptr_t>(obj)) & ~0xFFu) | 1u;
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
uint32_t CC_THISCALL S4R_SpiralSearch_Step(game::map::SpiralSearch *self, game::simulation::ObjectBase **found)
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
