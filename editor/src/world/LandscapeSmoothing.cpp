/* LandscapeSmoothing.cpp - 0x41E2E0, 0x41E840 and 0x41EEA0 (see LandscapeSmoothing.hpp). */
#include "world/LandscapeSmoothing.hpp"

#include "editing/EditingRandomSequence.hpp"
#include "views/HexSpiral.hpp"
#include "world/WorldBrushSupport.hpp"
#include "world/WorldRecords.hpp"

namespace editor {
namespace world {

namespace {

#include "world/LandscapeGroupTables.inc"

/* the lists of ChooseType stay in the exe's memory, as in the original */
uint8_t *FixedNeighbourTypes() { return &OriginalGlobal<uint8_t>(0x4899E8); } /* six bytes */
uint8_t *FreeNeighbourTypes() { return &OriginalGlobal<uint8_t>(0x48524C); }  /* six bytes */
uint8_t *CandidateTypes() { return &OriginalGlobal<uint8_t>(0x48D9F4); }
uint8_t *CandidateCosts() { return &OriginalGlobal<uint8_t>(0x4858E4); }

/* the word lists at 0x4576FC: 256 lists of 32 bytes; a list that starts with -1 is unused */
constexpr uintptr_t kWordLists = 0x4576FC;

struct NeighbourTypes {
    int32_t fixedCount = 0;
    int32_t freeCount = 0;

    void Add(int32_t cell) {
        bool fixed = (SmoothingMarks()[cell] & 0xC) != 0;
        uint8_t type = Ground()[cell].type;
        if (fixed)
            FixedNeighbourTypes()[fixedCount++] = type;
        else
            FreeNeighbourTypes()[freeCount++] = type;
    }
};

} // namespace

int32_t CC_CDECL LandscapeSmoothing::Spread(int32_t x, int32_t y, int32_t *heightLowered) {
    if (heightLowered != nullptr)
        *heightLowered = 0;

    int32_t ring = 1;
    int32_t ringCells = 6;
    for (;;) {
        int32_t offsetX;
        int32_t offsetY;
        views::S4R_NextSpiralOffset(&offsetX, &offsetY, ring);
        int32_t changed = 0;
        int32_t holdsToolCells = 0;

        for (int32_t i = 0; i < ringCells; ++i) {
            views::S4R_NextSpiralOffset(&offsetX, &offsetY, 0);
            int32_t cellX = offsetX + x;
            int32_t cellY = y + offsetY;
            if (!InMap(cellX, cellY))
                continue;
            int32_t cell = cellY * MapWidth() + offsetX + x;

            if ((CellInformation()[cell].flags & 8) != 0 || CellInformation()[cell].object > 0 || CellFlags()[cell] != 0) {
                UndoLog()->ReleaseBuffer();
                UndoLog()->MarkBufferedAtNextIndex();
                return 0;
            }
            uint8_t marks = SmoothingMarks()[cell];
            if ((marks & 8) != 0)
                holdsToolCells = 1;
            if ((marks & 0xC) != 0)
                continue;
            if (NeighboursFit(cellX, cellY, cell, Ground()[cell].type) != 0) {
                SmoothingMarks()[cell] |= 4;
                continue;
            }
            int32_t type = ChooseType(x + offsetX, offsetY + y, cell);
            if (type == -1) {
                UndoLog()->ReleaseBuffer();
                UndoLog()->MarkBufferedAtNextIndex();
                return 0;
            }

            UndoLog()->Append(cell, 3, CellInformation()[cell].flags);
            CellInformation()[cell].flags = static_cast<uint8_t>((tools::GroundTypeFlagByte(static_cast<uint8_t>(type)) >> 4) & 1);
            UndoLog()->Append(cell, 7, CellInformation()[cell].unknown3);
            CellInformation()[cell].unknown3 = 0;
            UndoLog()->Append(cell, 1, Ground()[cell].type);
            Ground()[cell].type = static_cast<uint8_t>(type);
            UpdateCellAndNeighbours(cell);
            changed = 1;
            SmoothingMarks()[cell] |= 4;

            RemoveDarkLand(cell, Ground()[cell].type);

            uint8_t height = Ground()[cell].height;
            if (height == 0) {
                if (type <= 8)
                    continue;
                UndoLog()->Append(cell, 0, 0);
                Ground()[cell].height = 1;
                UpdateCellAndNeighbours(cell);
            } else {
                if (type > 8)
                    continue;
                UndoLog()->Append(cell, 0, height);
                Ground()[cell].height = 0;
                UpdateCellAndNeighbours(cell);
                SmoothingMarks()[cell] |= 2;
                if (heightLowered != nullptr)
                    *heightLowered = 1;
            }
        }

        ++ring;
        ringCells += 6;
        if (changed != 1 && holdsToolCells != 1)
            return 1;
    }
}

int32_t CC_CDECL LandscapeSmoothing::ChooseType(int32_t x, int32_t y, int32_t cell) {
    NeighbourTypes neighbours;

    /* only one coordinate of each neighbour is checked where the original checks only one */
    if (InMap(x - 1))
        neighbours.Add(cell - 1);
    if (InMap(x + 1))
        neighbours.Add(cell + 1);
    if (InMap(y - 1)) {
        if (InMap(x - 1))
            neighbours.Add(cell - MapWidth() - 1);
        neighbours.Add(cell - MapWidth());
    }
    if (InMap(y + 1)) {
        if (InMap(x + 1))
            neighbours.Add(cell + MapWidth() + 1);
        neighbours.Add(cell + MapWidth());
    }

    int32_t fixedCount = neighbours.fixedCount;
    int32_t freeCount = neighbours.freeCount;
    if (static_cast<uint32_t>(fixedCount) > 6)
        return -1;

    int32_t candidateCount = 0;
    for (int32_t type = 0; type < 256; ++type) {
        uintptr_t list = kWordLists + 32 * type;
        if (*reinterpret_cast<const int16_t *>(list) == -1)
            continue;
        if (list >= 0x4582FC && list <= 0x45835C) /* the types 0x60..0x63 are never chosen */
            continue;
        int32_t i = 0;
        while (i < fixedCount && S4R_ListContainsWord(type, FixedNeighbourTypes()[i]) != 0)
            ++i;
        if (i == fixedCount)
            CandidateTypes()[candidateCount++] = static_cast<uint8_t>(type);
    }
    if (candidateCount == 0)
        return -1;

    for (int32_t i = 0; i < candidateCount; ++i) {
        CandidateCosts()[i] = 0;
        for (int32_t j = 0; j < freeCount; ++j) {
            uint8_t candidateGroup = kLandscapeGroupOfType[CandidateTypes()[i]];
            uint8_t neighbourGroup = kLandscapeGroupOfType[FreeNeighbourTypes()[j]];
            CandidateCosts()[i] = static_cast<uint8_t>(CandidateCosts()[i] + kLandscapeGroupDistance[neighbourGroup][candidateGroup]);
        }
    }

    int32_t best = 0;
    int32_t bestCost = 0x3E8;
    for (int32_t i = 0; i < candidateCount; ++i) {
        if (CandidateCosts()[i] < bestCost) {
            bestCost = CandidateCosts()[i];
            best = i;
        }
    }

    /* with scattering on, one time in four a candidate that a fixed neighbour has already */
    if (BrushJitterOption() != 0 && fixedCount > 0 && editing::S4R_RandomSequence_NextBit() != 0 &&
        editing::S4R_RandomSequence_NextBit() != 0) {
        for (int32_t i = 0; i < candidateCount; ++i)
            for (int32_t j = 0; j < fixedCount; ++j)
                if (CandidateTypes()[i] == FixedNeighbourTypes()[j])
                    return CandidateTypes()[i];
    }
    return CandidateTypes()[best];
}

int32_t CC_CDECL LandscapeSmoothing::NeighboursFit(int32_t x, int32_t y, int32_t cell, int32_t type) {
    int32_t aboveLeft = -1;
    int32_t above = -1;
    int32_t left = -1;
    int32_t right = -1;
    int32_t below = -1;
    int32_t belowRight = -1;

    if (InMap(y - 1)) {
        if (InMap(x - 1))
            aboveLeft = Ground()[cell - MapWidth() - 1].type;
        if (InMap(x))
            above = Ground()[cell - MapWidth()].type;
    }
    if (InMap(y + 1)) {
        if (InMap(x))
            below = Ground()[cell + MapWidth()].type;
        if (InMap(x + 1))
            belowRight = Ground()[cell + MapWidth() + 1].type;
    }
    if (InMap(y)) {
        if (InMap(x - 1))
            left = Ground()[cell - 1].type;
        if (InMap(x + 1))
            right = Ground()[cell + 1].type;
    }

    if (S4R_ListContainsWord(type, aboveLeft) != 0 && S4R_ListContainsWord(type, above) != 0 &&
        S4R_ListContainsWord(type, left) != 0 && S4R_ListContainsWord(type, right) != 0 &&
        S4R_ListContainsWord(type, below) != 0 && S4R_ListContainsWord(type, belowRight) != 0)
        return 1;
    return 0;
}

} // namespace world
} // namespace editor
