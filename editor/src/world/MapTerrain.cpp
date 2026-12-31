/* MapTerrain.cpp - 0x41DD00, 0x41DE20, 0x41DF50, 0x41E140 and 0x41F010 (see MapTerrain.hpp). The height comparisons are
 * unsigned bytes. */
#include "world/MapTerrain.hpp"

#include "Original.hpp"

#include "tools/ToolGlobals.hpp"
#include "world/MapFixup.hpp"
#include "world/MapGrids.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor {
namespace world {

namespace {

bool InMap(int32_t coordinate) { return coordinate >= 0 && coordinate < tools::MapWidthGlobal(); }

uint8_t Height(int32_t cell) { return Ground()[cell].height; }

void Raise(uint8_t *highest, int32_t cell) {
    if (Height(cell) > *highest)
        *highest = Height(cell);
}

void Lower(uint8_t *lowest, int32_t cell) {
    if (Height(cell) < *lowest)
        *lowest = Height(cell);
}

/* a height that changed by settling: never below 0, stored as a byte */
void StoreHeight(int32_t cell, int32_t height) {
    if (height < 0)
        height = 0;
    Ground()[cell].height = static_cast<uint8_t>(height);
    UpdateWorldPosition()(Engine(), cell);
}

} // namespace

void CC_CDECL MapTerrain::NeighbourHeightRanges(int32_t cell, int32_t x, int32_t y, uint8_t *highestAbove,
                                                uint8_t *lowestAbove, uint8_t *highestBelow, uint8_t *lowestBelow) {
    *highestAbove = 0;
    *lowestAbove = 0xE1;
    *highestBelow = 0;
    *lowestBelow = 0xE1;

    bool found = false;
    if (InMap(x - 1) && InMap(y - 1)) {
        found = true;
        int32_t neighbour = cell - tools::MapWidthGlobal() - 1;
        Raise(highestAbove, neighbour);
        Lower(lowestAbove, neighbour);
    }
    if (InMap(x) && InMap(y - 1)) {
        int32_t neighbour = cell - tools::MapWidthGlobal();
        Raise(highestAbove, neighbour);
        Lower(lowestAbove, neighbour);
    } else if (!found) {
        *highestAbove = Height(cell);
        *lowestAbove = Height(cell);
    }

    found = false;
    if (InMap(x) && InMap(y + 1)) {
        found = true;
        int32_t neighbour = cell + tools::MapWidthGlobal();
        Raise(highestBelow, neighbour);
        Lower(lowestBelow, neighbour);
    }
    if (InMap(x + 1) && InMap(y + 1)) {
        int32_t neighbour = cell + tools::MapWidthGlobal() + 1;
        Raise(highestBelow, neighbour);
        Lower(lowestBelow, neighbour);
    } else if (!found) {
        *highestBelow = Height(cell);
        *lowestBelow = Height(cell);
    }
}

void CC_CDECL MapTerrain::LowestNeighbourHeights(int32_t cell, int32_t x, int32_t y, uint8_t *lowestAbove,
                                                 uint8_t *lowestBelow) {
    *lowestBelow = 0xE1;
    *lowestAbove = 0xE1;

    bool found = false;
    if (InMap(x - 1) && InMap(y - 1)) {
        found = true;
        Lower(lowestAbove, cell - tools::MapWidthGlobal() - 1);
    }
    if (InMap(x) && InMap(y - 1))
        Lower(lowestAbove, cell - tools::MapWidthGlobal());
    else if (!found)
        *lowestAbove = Height(cell);

    found = false;
    if (InMap(x) && InMap(y + 1)) {
        found = true;
        Lower(lowestBelow, cell + tools::MapWidthGlobal());
    }
    if (InMap(x + 1) && InMap(y + 1))
        Lower(lowestBelow, cell + tools::MapWidthGlobal() + 1);
    else if (!found)
        *lowestBelow = Height(cell);
}

void CC_CDECL MapTerrain::HighestNeighbourHeights(int32_t cell, int32_t x, int32_t y, uint8_t *highestAbove,
                                                  uint8_t *highestBelow) {
    *highestAbove = 0;
    *highestBelow = 0;

    bool found = false;
    if (InMap(x - 1) && InMap(y - 1)) {
        found = true;
        Raise(highestAbove, cell - tools::MapWidthGlobal() - 1);
    }
    if (InMap(x) && InMap(y - 1))
        Raise(highestAbove, cell - tools::MapWidthGlobal());
    else if (!found)
        *highestAbove = Height(cell);

    found = false;
    if (InMap(x) && InMap(y + 1)) {
        found = true;
        Raise(highestBelow, cell + tools::MapWidthGlobal());
    }
    if (InMap(x + 1) && InMap(y + 1))
        Raise(highestBelow, cell + tools::MapWidthGlobal() + 1);
    else if (!found)
        *highestBelow = Height(cell);
}

void CC_CDECL MapTerrain::SettleHeights(int32_t *tooSteepOneSide, int32_t *tooSteepBothSides, int32_t *noRoom) {
    *noRoom = 0;
    *tooSteepBothSides = 0;
    *tooSteepOneSide = 0;
    for (int32_t cell = 0; cell < tools::MapWidthGlobal() * tools::MapWidthGlobal(); ++cell) {
        if (Ground()[cell].type <= 8) {
            Ground()[cell].height = 0;
            UpdateWorldPosition()(Engine(), cell);
        } else if (Ground()[cell].height == 0) {
            Ground()[cell].height = 1;
            UpdateWorldPosition()(Engine(), cell);
        }
    }

    int32_t changes;
    do {
        changes = 0;
        for (int32_t y = 0; y < tools::MapWidthGlobal(); ++y) {
            for (int32_t x = 0; x < tools::MapWidthGlobal(); ++x) {
                int32_t cell = tools::MapWidthGlobal() * y + x;
                uint8_t highestAbove, lowestAbove, highestBelow, lowestBelow;
                NeighbourHeightRanges(cell, x, y, &highestAbove, &lowestAbove, &highestBelow, &lowestBelow);
                int32_t height = Ground()[cell].height;
                /* how far the cell may still go down (against the highest neighbours) and up (against the lowest) */
                int32_t downRoom = height - highestAbove + 7;
                int32_t downRoomBelow = height - highestBelow + 5;
                if (downRoomBelow < downRoom)
                    downRoom = downRoomBelow;
                int32_t upRoom = lowestAbove - height + 5;
                int32_t upRoomBelow = lowestBelow - height + 7;
                if (upRoomBelow < upRoom)
                    upRoom = upRoomBelow;
                if (upRoom >= 0 && downRoom >= 0)
                    continue;
                ++*tooSteepOneSide;
                if (upRoom + downRoom >= 0) {
                    if (upRoom < 0)
                        height += upRoom;
                    StoreHeight(cell, height);
                    ++*tooSteepBothSides;
                } else {
                    if (upRoom < downRoom)
                        height -= upRoom < 0 ? -upRoom : upRoom;
                    StoreHeight(cell, height);
                    ++*noRoom;
                }
                ++changes;
            }
        }
    } while (changes != 0);

    if (SettlerList() != nullptr)
        SettlerList()->RemoveUnsupportedEntries();
    MapGrids::Fixup(tools::MapWidthGlobal(), 1);
}

int32_t CC_CDECL MapTerrain::CanExtendRiver(int32_t x, int32_t y, int32_t cell) {
    constexpr int32_t kNeighbourCount = 6;
    /* the landscape types of the neighbours, clockwise; -1 outside the map */
    int16_t type[kNeighbourCount] = {-1, -1, -1, -1, -1, -1};
    const GroundCell *ground = Ground();
    int32_t width = tools::MapWidthGlobal();
    auto inMap = [width](int32_t coordinate) { return coordinate >= 0 && coordinate < width; };
    if (inMap(y - 1)) {
        if (inMap(x - 1))
            type[0] = ground[cell - width - 1].type;
        if (inMap(x))
            type[1] = ground[cell - width].type;
    }
    if (inMap(y) && inMap(x + 1))
        type[2] = ground[cell + 1].type;
    if (inMap(y + 1)) {
        if (inMap(x + 1))
            type[3] = ground[cell + width + 1].type;
        if (inMap(x))
            type[4] = ground[cell + width].type;
    }
    if (inMap(y) && inMap(x - 1))
        type[5] = ground[cell - 1].type;

    int32_t *isRiver = reinterpret_cast<int32_t *>(OriginalAddress(uintptr_t(0x474C0C)));
    int32_t riverCount = 0;
    for (int32_t index = 0; index < kNeighbourCount; ++index) {
        if (type[index] >= 0x60 && type[index] <= 0x63) {
            isRiver[index] = 1;
            ++riverCount;
        } else {
            isRiver[index] = 0;
        }
    }
    bool adjacent = false;
    int32_t previous = -3;
    for (int32_t index = 0; index < kNeighbourCount; ++index) {
        if (isRiver[index] == 0)
            continue;
        if (previous == index - 1)
            adjacent = true;
        previous = index;
    }
    if (isRiver[0] != 0 && isRiver[kNeighbourCount - 1] != 0)
        adjacent = true;
    return riverCount < 3 && !adjacent ? 1 : 0;
}

} // namespace world
} // namespace editor
