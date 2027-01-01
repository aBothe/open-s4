/** @file AIDiffCellSearch.cpp
 * @brief the differential self-test of the cell search 0x51CAE0 (S4R_AIMapCell_Search_51CAE0): the rebuilt one and the original
 *   on centres taken from live objects, so that the block walk finds candidates, with radii on both sides of the best distance
 */
#ifdef S4R_TESTS

#include "game/ai/AIMaskTables.hpp"
#include "msvc6.h"
#include "util/Log.hpp"
#include "ai/AIDiffGroups.hpp"
#include "ai/AIDiffShared.hpp"
#include "ai/OriginalBytes.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/map/BlockList.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/map/Landscape.hpp"

namespace game::ai {

namespace {

constexpr uintptr_t kCellSearchAddr = 0x0051CAE0;
const uint8_t kCellSearchBytes[5] = {0x81, 0xEC, 0xF0, 0x00, 0x00};
using CellSearchFn = int32_t(CC_CDECL *)(int32_t, int32_t, int32_t, uint32_t, uint32_t);

/* the packed positions of the objects that head a block chain (the sector table at 0x9A4690, 20 bytes a sector, the head id a
   word at +0): these are the objects the block walk can reach, so the centres on them give candidates */
int ChainHeadPositions(uint32_t *out, int max)
{
    simulation::CObjectList &list = simulation::CObjectList::Instance();
    int n = 0;
    for (unsigned sector = 0; sector < 64u * 64u && n < max; ++sector) {
        const uint16_t head = *reinterpret_cast<const uint16_t *>(0x009A4690 + 20 * sector);
        if (head == 0)
            continue;
        const uint8_t *obj = reinterpret_cast<const uint8_t *>(list[head]);
        if (obj != nullptr)
            out[n++] = *reinterpret_cast<const uint32_t *>(obj + 0x18);
    }
    return n;
}

int TestCellSearch51CAE0()
{
    const int32_t width = game::map::Landscape::Get().Size();
    uint32_t positions[256];
    const int live = ChainHeadPositions(positions, 256);

    int mismatches = 0;
    int blocksEmpty = 0;   /* the window has no block */
    int found = 0;         /* blocks found and a candidate within the radius */
    int tooFar = 0;        /* blocks found but no candidate within the radius */
    const int trials = 400;
    for (int t = 0; t < trials; ++t) {
        int32_t x;
        int32_t y;
        if (live > 0 && (NextRandom() & 3u) != 0) {
            const uint32_t pos = positions[NextRandom() % static_cast<uint32_t>(live)];
            x = static_cast<int32_t>(pos & 0xFFFF);
            y = static_cast<int32_t>(pos) >> 16;
        } else {
            x = static_cast<int32_t>(NextRandom() % static_cast<uint32_t>(width));
            y = static_cast<int32_t>(NextRandom() % static_cast<uint32_t>(width));
        }
        const int32_t radius = static_cast<int32_t>(NextRandom() % 41u);
        /* half the trials take every kind, so that the candidates pass the kind test; the flag masks are the table entries
           (some pass the flag test for each object), all ones, or random */
        const uint32_t kindMask = (NextRandom() % 2u == 0u) ? 0xFFFFFFFFu : NextRandom();
        const uint32_t flagMode = NextRandom() % 3u;
        const uint32_t flagMask = flagMode == 0u ? 0xFFFFFFFFu : (flagMode == 1u ? game::ai::AIMaskTables::SearchMasks()[NextRandom() % 16u] : NextRandom());

        game::map::BlockList blocks;
        blocks.Collect(x, y, radius);
        const bool anyBlock = blocks.count > 0;

        const int32_t r = S4R_AIMapCell_Search_51CAE0(x, y, radius, kindMask, flagMask);
        int32_t o = 0;
        {
            OriginalBytes swap(kCellSearchAddr, kCellSearchBytes);
            o = reinterpret_cast<CellSearchFn>(kCellSearchAddr)(x, y, radius, kindMask, flagMask);
        }
        if (r != o) {
            if (mismatches++ == 0)
                S4R_Log("aidiff: 0x51CAE0 first mismatch at (%d,%d,r=%d) kind %08X flag %08X: rebuilt %d original %d",
                        (int)x, (int)y, (int)radius, (unsigned)kindMask, (unsigned)flagMask, (int)r, (int)o);
        }
        if (!anyBlock)
            ++blocksEmpty;
        else if (r != -1)
            ++found;
        else
            ++tooFar;
    }
    S4R_Log("aidiff: 0x51CAE0 cell search %d trials, %d mismatches (chain heads %d; no block %d, found %d, none in radius %d)",
            trials, mismatches, live, blocksEmpty, found, tooFar);
    return mismatches;
}

} /* namespace */

int AIDiffCellSearch51CAE0()
{
    return TestCellSearch51CAE0();
}

} /* namespace game::ai */

#endif
