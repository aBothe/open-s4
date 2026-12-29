/* util/PointAcceptedForKind.cpp - 0x46C1F0 (PointAcceptedForKind.hpp). The original keeps the x and y tests on the map width,
   the index dispatch through a jump table at 0x46C2B8 (indices 0 to 5; index 0 gives 0, 1 to 3 the call of 0x526D40, 4 and 5
   the layer test) and the answer in al. */
#include "game/map/TileRecord.hpp"
#include "game/map/CTiling.hpp"
#include "s4.h"
#include "game/map/Landscape.hpp"
#include "game/movement/WalkTables.hpp"
#include "msvc6.h"
#include "game/movement/ship/CShipSearch.hpp"
#include "util/PointAcceptedForKind.hpp"

namespace util {

uint8_t CC_STDCALL PointAcceptedForKind(uint32_t x, uint32_t y, uint32_t index)
{
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    if (!(x < width && y < width))
        return 0;

    switch (index) {
    case 0:
        return 0;
    case 1:
    case 2:
    case 3: {
        /* the packed point: y in the high word, x in the low word (the original adds x to y << 16) */
        const uint32_t packed = (y << 16) + x;
        return static_cast<uint8_t>(game::movement::ship::CShipSearch::CanRegister(game::map::MapPosition(static_cast<int>(packed))));
    }
    case 4:
    case 5: {
        const uint32_t cell = width * y + x;
        const uint16_t *const shape = game::map::CTiling::TileIdGrid(1);
        uint32_t entry = shape[cell];
        if (entry >= 0x8000u)
            entry = 0;
        /* the first word of the 20-byte record of the entry must not be zero */
        const game::map::TileRecord &recordWord = game::map::TileRecord::At(entry);
        if (recordWord.Sector() == 0)
            return 0;
        const uint16_t *const cells = game::map::Landscape::Get().CellWords();
        if (cells[cell] != 0)
            return 0;
        for (uintptr_t addr = reinterpret_cast<uintptr_t>(game::movement::WalkTables::NearOffsets()); addr < reinterpret_cast<uintptr_t>(game::movement::WalkTables::NearOffsets() + 6); addr += 4u) {
            const uint32_t layer = *reinterpret_cast<const uint32_t *>(addr);
            if (cells[layer + cell] != 0)
                return 0;
        }
        return 1;
    }
    default:
        return 0;
    }
}

} /* namespace util */

/* the hook entry of util::PointAcceptedForKind (0x46C1F0, stdcall, three stack arguments; ret 0xC) */
uint32_t CC_STDCALL S4R_PointAcceptedForKind46C1F0(uint32_t x, uint32_t y, uint32_t index)
{
    const uint32_t result = util::PointAcceptedForKind(x, y, index);
    S4R_NO_TAIL_JUMP();
    return result;
}
