/* HillTool.cpp - 0x41FD30 (see HillTool.hpp). Transcribed from the listing; the decompiled hint names the locals. The
 * hills are placed on a grid whose spacing is 11 - 4 * (0x46C8EC) with random jitter from the random sequence. */
#include "world/HillTool.hpp"

#include "Original.hpp"
#include "dialogs/EditorDialogGlobals.hpp"
#include "editing/EditingRandomSequence.hpp"
#include "objects/ObjectEntryLog.hpp"
#include "views/ViewGlobals.hpp"
#include "world/HeightRingSmoothing.hpp"
#include "world/MapGrids.hpp"
#include "world/MapTerrain.hpp"
#include "world/WorldBrushSupport.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor {
namespace world {

namespace {

/* 0x426560 (cdecl, the brush size and 0; not ported, guess: fills the (dx, dy) pattern of the size at 0x48DB78, which
 * ends with the pair (0, 0)). */
using FillBrushPatternFunction = void(CC_CDECL *)(int32_t size, int32_t zero);

int32_t SmallerOf(int32_t first, int32_t second) { return second < first ? second : first; }
int32_t LargerOf(int32_t first, int32_t second) { return second > first ? second : first; }

/* the step of the hill grid: the value plus the step, computed in unsigned words as the original does */
int32_t Advanced(int32_t value, int32_t step, uint32_t jitter) {
    return static_cast<int32_t>(static_cast<uint32_t>(value) + static_cast<uint32_t>(step) - jitter);
}

} // namespace

int32_t CC_CDECL HillTool::ApplyInRectangle(int32_t firstX, int32_t firstY, int32_t secondX, int32_t secondY) {
    int32_t mapWidth = MapWidth();
    int32_t startX = 0;
    int32_t startY = 0;
    int32_t endX = mapWidth;
    int32_t endY = mapWidth;
    if (firstX != -1 && dialogs::CommittedModeFlag() != 0) {
        int32_t smallestX = SmallerOf(firstX, secondX);
        int32_t smallestY = SmallerOf(firstY, secondY);
        int32_t largestX = LargerOf(firstX, secondX);
        int32_t largestY = LargerOf(firstY, secondY);
        if (smallestX > 0)
            startX = smallestX;
        if (smallestY > 0)
            startY = smallestY;
        if (largestX < mapWidth)
            endX = largestX;
        if (largestY < mapWidth)
            endY = largestY;
    }

    int32_t spacing = 11 - 4 * dialogs::CommittedRadioGroupB();
    int32_t heightScale = dialogs::CommittedRadioGroupA();
    auto fillBrushPattern = Original<FillBrushPatternFunction>(0x426560);

    for (int32_t x = startX; x < endX;) {
        for (int32_t y = startY; y < endY;) {
            if (InMap(x, y)) {
                int32_t cell = y * mapWidth + x;
                if (Ground()[cell].type > 8) {
                    /* the level of the hill: with the check box set it starts from the cell's own height */
                    uint32_t weight = dialogs::CommittedFirstCheckBox() == 0 ? 1u : Ground()[cell].height;
                    uint32_t jitterBound = static_cast<uint32_t>(heightScale * 16 + 10);
                    bool jitterBit = editing::S4R_RandomSequence_NextBit() != 0;
                    int32_t level;
                    if (!jitterBit || weight <= 1) {
                        level = heightScale * 16 + static_cast<int32_t>(weight) + 20 +
                                static_cast<int32_t>(editing::S4R_RandomSequence_NextBelow(jitterBound));
                    } else {
                        level = static_cast<int32_t>(weight) - 20 - heightScale * 16 -
                                static_cast<int32_t>(editing::S4R_RandomSequence_NextBelow(jitterBound));
                    }
                    if (level < 1)
                        level = 1;
                    else if (level > 0xE1)
                        level = 0xE1;

                    /* the brush size, jittered with the second check box, is kept within 1 to 16 */
                    int32_t brushSize = HillBrushSize();
                    if (dialogs::CommittedSecondCheckBox() != 0) {
                        uint32_t sizeBound = static_cast<uint32_t>(brushSize / 2 + 1);
                        bool sizeBit = editing::S4R_RandomSequence_NextBit() != 0;
                        uint32_t sizeJitter = editing::S4R_RandomSequence_NextBelow(sizeBound);
                        brushSize = sizeBit ? brushSize + static_cast<int32_t>(sizeJitter)
                                            : brushSize - static_cast<int32_t>(sizeJitter);
                        if (brushSize > 0x10)
                            brushSize = 0x10;
                        else if (brushSize < 1)
                            brushSize = 1;
                    }
                    fillBrushPattern(brushSize, 0);

                    /* the pattern ends with the pair (0, 0), which is applied too */
                    const int8_t *pattern = reinterpret_cast<const int8_t *>(views::StepPathBuffer());
                    for (int32_t pair = 0;; ++pair) {
                        int32_t deltaX = pattern[2 * pair];
                        int32_t deltaY = pattern[2 * pair + 1];
                        int32_t targetX = x + deltaX;
                        int32_t targetY = y + deltaY;
                        if (InMap(targetX, targetY)) {
                            int32_t target = targetY * mapWidth + targetX;
                            Ground()[target].height = static_cast<uint8_t>(level);
                            UpdateCell(target);
                            SmoothingMarks()[target] = static_cast<uint8_t>(SmoothingMarks()[target] | 0x02);
                        }
                        if (deltaX == 0 && deltaY == 0)
                            break;
                    }

                    HeightRingSmoothing::Smooth(x, y);
                    ClearSmoothingMarks();
                }
            }
            uint32_t yJitter = editing::S4R_RandomSequence_NextBelow(static_cast<uint32_t>(spacing / 2));
            y = Advanced(y, spacing, yJitter);
        }
        uint32_t xJitter = editing::S4R_RandomSequence_NextBelow(static_cast<uint32_t>(spacing / 2));
        x = Advanced(x, spacing, xJitter);
    }

    int32_t tooSteepOneSide = 0;
    int32_t tooSteepBothSides = 0;
    int32_t noRoom = 0;
    MapTerrain::SettleHeights(&tooSteepOneSide, &tooSteepBothSides, &noRoom);
    MapGrids::Fixup(mapWidth, 1);
    return static_cast<int32_t>(UndoLog()->Reset());
}

} // namespace world
} // namespace editor
