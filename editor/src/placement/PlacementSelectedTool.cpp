/* PlacementSelectedTool.cpp - the paths of 0x4182F0 for the tool keys 0x197 to 0x19C, 0x19D to 0x19F and 0x2711 to 0x2713 (see
 * the header). Listing of the function: 0x4182F0 to 0x418479 (setup, cdecl, nine arguments), 0x418479 to 0x4185B6 (keys
 * 0x19D to 0x19F), 0x4185B7 to 0x4186C6 (keys 0x2711 to 0x2713), 0x41882A to 0x418919 (the general loop of the footprint),
 * 0x41A47F to 0x41A83E (the switch of keys 0x197 to 0x19C, table 0x41B41C) and 0x41AA2C to 0x41AB44 (the exit).
 * Stack arguments of the listing (entry esp + 4 * n): mapX 0x168, mapY 0x16C, key 0x170, stateByteB 0x174, stateDword 0x178,
 * stateByteA 0x17C, controlFlag 0x180, leftButtonDown 0x184, shiftFlag 0x188. */

#include "placement/PlacementSelectedTool.hpp"

#include <stdint.h>
#include <string.h>

#include "editing/EditingRandomSequence.hpp"
#include "info/PointPairCursor.hpp"
#include "objects/ObjectGlobals.hpp"
#include "Original.hpp"
#include "placement/PlacementShared.hpp"
#include "tools/ToolEntryList6.hpp"
#include "tools/ToolEntryList8.hpp"
#include "views/BrushSpiralPattern.hpp"
#include "views/ViewGlobals.hpp"
#include "world/WorldBrushSupport.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor {
namespace placement {

namespace {

/* the constant tables of the scatter paths (the bytes of S4Editor.exe at 0x445868, 0x445894, 0x4458C0 and 0x4458EC) */
#include "world/ScatterAmountTables.inc"

/* the tool keys of the paths; the general keys are 0x197 to 0x19C (switch 0x41A7CA) */
constexpr int32_t kFirstGeneralKey = 0x197;
constexpr int32_t kLastGeneralKey = 0x19C;
constexpr uint32_t kGoodsKeyFew = 0x19D;
constexpr uint32_t kGoodsKeyMedium = 0x19E;
constexpr uint32_t kGoodsKeyMany = 0x19F;
constexpr uint32_t kSettlersKeyFirst = 0x2711;
constexpr uint32_t kSettlersKeyLast = 0x2713;
constexpr int32_t kBrushKeyStepPath = 1;

/* the result of every handled key: -1 (or eax, 0xFFFFFFFF in the listing) */
constexpr int32_t kResultNone = -1;

/* the loops of the scatter paths: 0x1388 (5000) draws at most */
constexpr int32_t kScatterAttemptLimit = 0x1388;

/* the goods table: 43 bytes, the kinds are 1 to 42 (index 0 is never placed); the settlers table: 201 bytes, 67 kinds in 3 lanes */
constexpr uint32_t kGoodsTableSize = 43;
constexpr uint32_t kSettlerKindCount = 0x43;
constexpr uint32_t kSettlersTableSize = 201;

/* the largest amount that one cell of the goods scatter takes (0x41856B clamps the byte to 8) */
constexpr int32_t kGoodsAmountLimit = 8;

/* the footprint: the step count of the walk is 6 minus a quarter of arg6 (the draw is 0x4285D0 below this bound) */
constexpr uint32_t kFootprintDrawBase = 6;

/* the global addresses of the paths (the names are guesses from their use) */
constexpr uintptr_t kPointPairCursorAddress = 0x46CEE8;
constexpr uintptr_t kFootprintBufferAddress = 0x48DB44;
constexpr uintptr_t kToolEntryList6Address = 0x48DAF8;
constexpr uintptr_t kToolEntryList8Address = 0x48DAFC;

/* 0x4571AC: the cell value under the left button, set by the setup (1 when the cell is empty or off the map; guess) */
int32_t &LeftPressCellValue() { return LastCellGround(); }

/* 0x4899F0 and 0x4858E0: the map cell of the undo mark that the setup writes (names are guesses) */
int32_t &UndoMarkX() { return OriginalGlobal<int32_t>(0x4899F0); }
int32_t &UndoMarkY() { return OriginalGlobal<int32_t>(0x4858E0); }

/* 0x46CEE8: the cursor of the random offsets (0x425550 restarts it, 0x425560 gives the next one) */
info::PointPairCursor *OffsetCursor() { return reinterpret_cast<info::PointPairCursor *>(OriginalAddress(kPointPairCursorAddress)); }

/* 0x48DB44: the footprint buffer of the walk (two bytes per step, a pair of zero bytes ends it) */
uint8_t *FootprintBuffer() { return reinterpret_cast<uint8_t *>(OriginalAddress(kFootprintBufferAddress)); }

/* 0x48DAF8 and 0x48DAFC: the two tool lists (ToolEntryList6 and ToolEntryList8) */
tools::ToolEntryList6 *EntryList6() { return OriginalGlobal<tools::ToolEntryList6 *>(kToolEntryList6Address); }
tools::ToolEntryList8 *EntryList8() { return OriginalGlobal<tools::ToolEntryList8 *>(kToolEntryList8Address); }

/* 0x4285D0 (NextBelow, cdecl, one argument) and 0x428610 (NextBit, cdecl, no argument): one draw each of the random sequence */
uint32_t DrawBelow(uint32_t bound) { return editing::RandomSequence::NextBelow(bound); }
int32_t DrawBit() { return editing::RandomSequence::NextBit(); }

/* the two offsets of a placed kind: the first draw is the x offset, the second the y offset (0x425560 twice, in this order) */
int32_t NextOffsetX(int32_t mapX) { return OffsetCursor()->NextValue() + mapX; }
int32_t NextOffsetY(int32_t mapY) { return OffsetCursor()->NextValue() + mapY; }

/* the three bit draws that accept a scatter cell (0x428610 three times; the first zero skips the rest, as the listing does) */
bool ScatterCellAccepted() {
    return DrawBit() != 0 && DrawBit() != 0 && DrawBit() != 0;
}

/* 0x418356 to 0x4183D0: the footprint of the walk. The draws are in the listing's order: the bound of the count first, then
 * for each step the two bytes of the pair, each from one draw below the bound (the half of the bound is the base of both).
 * stepCount is argument six, stepBound is 4 * argument four + 1. The buffer ends with two zero bytes. */
void BuildFootprint(int32_t stepCount, int32_t stepBound) {
    uint8_t *cursor = FootprintBuffer();
    const uint32_t countBound = kFootprintDrawBase - static_cast<uint32_t>(stepCount / 4);
    const bool skipSteps = DrawBelow(countBound) != 0 || stepCount <= 0;
    if (!skipSteps) {
        const int32_t halfBound = stepBound >> 1;
        for (int32_t remaining = stepCount; remaining > 0; remaining--) {
            cursor[0] = static_cast<uint8_t>(halfBound - static_cast<int32_t>(DrawBelow(static_cast<uint32_t>(stepBound))));
            cursor[1] = static_cast<uint8_t>(halfBound - static_cast<int32_t>(DrawBelow(static_cast<uint32_t>(stepBound))));
            /* the first byte gets the signed half of the second byte (movsx, cdq, sar 1: the quotient by two) */
            const int32_t secondSigned = static_cast<int8_t>(cursor[1]);
            const int32_t halfOfSecond = (secondSigned + (secondSigned < 0 ? 1 : 0)) >> 1;
            cursor[0] = static_cast<uint8_t>(cursor[0] + static_cast<uint8_t>(halfOfSecond));
            cursor += 2;
        }
    }
    cursor[0] = 0;
    cursor[1] = 0;
}

/* 0x41A47F to 0x41A7CA and the table 0x41B41C: the change of the tool list 8 at the cell for the keys 0x197 to 0x19C */
void ChangeCellOfGeneralKey(int32_t toolKey, int32_t x, int32_t y) {
    switch (toolKey) {
    case 0x197:
        EntryList8()->SetValueAt(x, y, 6);
        break;
    case 0x198:
        EntryList8()->SetValueAt(x, y, 7);
        break;
    case 0x199:
        EntryList8()->SetValueAt(x, y, 8);
        break;
    case 0x19A:
        EntryList8()->RandomizeValueAt(x, y);
        break;
    case 0x19B:
        EntryList8()->IncrementValueAt(x, y);
        break;
    case 0x19C:
        EntryList8()->DecrementValueAt(x, y);
        break;
    default:
        break;
    }
}

/* 0x418491 to 0x4185B6: keys 0x19D to 0x19F. The table (43 bytes, copied) gives one amount per kind; for each draw that is
 * accepted, the amount of the kind (at most 8) is added to the tool list 8, and the amount is taken off the table. */
int32_t ScatterGoods(int32_t mapX, int32_t mapY, uint32_t toolKey) {
    const uint8_t *table = kScatterGoodsMany;
    if (toolKey == kGoodsKeyFew) {
        table = kScatterGoodsFew;
    } else if (toolKey == kGoodsKeyMedium) {
        table = kScatterGoodsMedium;
    }
    uint8_t amounts[kGoodsTableSize];
    memcpy(amounts, table, kGoodsTableSize);

    OffsetCursor()->Rewind();
    for (int32_t attempt = 0; attempt < kScatterAttemptLimit; attempt++) {
        uint32_t kind = 1;
        while (kind < kGoodsTableSize && amounts[kind] == 0) {
            kind++;
        }
        if (kind >= kGoodsTableSize) {
            return kResultNone;
        }
        const int32_t x = NextOffsetX(mapX);
        const int32_t y = NextOffsetY(mapY);
        if (!ScatterCellAccepted() || !world::InMap(x, y)) {
            continue;
        }
        const uint8_t original = amounts[kind];
        const int32_t amount = original > kGoodsAmountLimit ? kGoodsAmountLimit : original;
        const int32_t added = EntryList8()->Add(x, y, static_cast<int32_t>(kind), amount, 0, 0);
        if (added != 0) {
            amounts[kind] = static_cast<uint8_t>(original - amount);
        }
    }
    return kResultNone;
}

/* 0x4185CF to 0x4186C6: keys 0x2711 to 0x2713. The table (201 bytes, copied) has three lanes of 67 kinds; the lane of the key
 * is key - 0x2711, and the kind is the index in the lane. For each accepted draw the cell gets the kind in the tool list 6
 * with the selected party as value, and the table entry goes down by one. */
int32_t ScatterSettlers(int32_t mapX, int32_t mapY, uint32_t toolKey) {
    uint8_t lanes[kSettlersTableSize];
    memcpy(lanes, kScatterSettlers, kSettlersTableSize);

    OffsetCursor()->Rewind();
    const uint32_t lane = toolKey - kSettlersKeyFirst;
    for (int32_t attempt = 0; attempt < kScatterAttemptLimit; attempt++) {
        uint32_t kind = 0;
        while (kind < kSettlerKindCount && lanes[lane + 3 * kind] == 0) {
            kind++;
        }
        if (kind >= kSettlerKindCount) {
            return kResultNone;
        }
        const int32_t x = NextOffsetX(mapX);
        const int32_t y = NextOffsetY(mapY);
        if (!ScatterCellAccepted() || !world::InMap(x, y)) {
            continue;
        }
        const int32_t added = EntryList6()->Add(x, y, static_cast<int32_t>(kind), world::SelectedParty(), 0);
        if (added != 0) {
            lanes[lane + 3 * kind] = static_cast<uint8_t>(lanes[lane + 3 * kind] - 1);
        }
    }
    return kResultNone;
}

/* 0x41882A to 0x41AA49 (and 0x41AA2C to 0x41AB44 for the exit): the walk over the footprint for the keys 0x197 to 0x19C.
 * stepCursor is the footprint (or the brush pattern of 0x48DB78 when the spray switch is off), stateDword is argument five.
 * Each step reads a pair (dx, dy); the pair may move by the random walk when the brush jitter option is set. */
int32_t WalkGeneralKey(int32_t mapX, int32_t mapY, int32_t toolKey, uint8_t *stepCursor, int32_t stateDword) {
    while (true) {
        uint8_t deltaX = stepCursor[0];
        uint8_t deltaY = stepCursor[1];
        stepCursor += 2;
        /* the end of the pairs with a flag: the exit at 0x41AA49 */
        if (stateDword != 0 && deltaX == 0 && deltaY == 0) {
            break;
        }
        /* the random walk (0x418854 to 0x4188C4): the byte 54 of the setup is zero for these keys */
        if (world::BrushJitterOption() != 0 && (deltaX != 0 || deltaY != 0)) {
            do {
                if (DrawBit() != 0) {
                    if (DrawBit() != 0) {
                        if (DrawBit() != 0) {
                            deltaX++;
                        } else {
                            deltaX--;
                        }
                    } else {
                        if (DrawBit() != 0) {
                            deltaY++;
                        } else {
                            deltaY--;
                        }
                    }
                }
            } while (deltaX == 0 && deltaY == 0);
        }
        const int32_t x = mapX + static_cast<int8_t>(deltaX);
        const int32_t y = mapY + static_cast<int8_t>(deltaY);
        if (world::InMap(x, y)) {
            ChangeCellOfGeneralKey(toolKey, x, y);
        }
        /* the tail (0x41AA2C): a pair that moved goes on while the tool did not fail */
        if ((deltaX != 0 || deltaY != 0) && world::ToolFailed() == 0) {
            continue;
        }
        break;
    }
    /* 0x41AB17: the counter of the scatter loops is zero here; the undo buffer is released when the tool failed */
    if (world::ToolFailed() != 0) {
        world::UndoLog()->ReleaseBuffer();
    }
    return kResultNone;
}

} // namespace

/* 0x4182F0 for the handled keys (cdecl, nine arguments, the caller pops them, plain ret; returns eax = -1). Setup, then the
 * path of the key: 0x19D to 0x19F ScatterGoods, 0x2711 to 0x2713 ScatterSettlers, 0x197 to 0x19C WalkGeneralKey. */
int32_t PlaceSelectedTool(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                          int32_t stateByteA, int32_t controlFlag, int32_t leftButtonDown, int32_t shiftFlag) {
    static_cast<void>(shiftFlag);

    const bool generalKey = toolKey >= kFirstGeneralKey && toolKey <= kLastGeneralKey;
    const bool goodsKey = toolKey >= static_cast<int32_t>(kGoodsKeyFew) && toolKey <= static_cast<int32_t>(kGoodsKeyMany);
    const bool settlersKey = toolKey >= static_cast<int32_t>(kSettlersKeyFirst) && toolKey <= static_cast<int32_t>(kSettlersKeyLast);
    if (!generalKey && !goodsKey && !settlersKey) {
        return kResultNone;
    }

    /* 0x4182F0 to 0x418333: the flag of the failed tool is cleared; the brush pattern of radius stateByteB (not forced: the
     * byte 54 of the listing is zero for these keys, so the force flag is zero) */
    world::ToolFailed() = 0;
    views::BrushSpiralPattern::Fill(stateByteB, 0);

    /* 0x41834F: the bound of the draws is 4 * stateByteB + 1 */
    const int32_t stepBound = 4 * stateByteB + 1;

    /* 0x418343 to 0x4183D0: the footprint for the walk is built only with the spray switch and a key other than 1; otherwise
     * the walk reads the brush pattern of 0x48DB78 (the step path buffer) */
    uint8_t *stepCursor = views::StepPathBuffer();
    /* stateDword is the spray switch: 0x418343 reads [esp+0x180] with the two arguments of 0x426560 still pushed, so it is
     * argument five, not the control flag */
    if (stateDword != 0 && toolKey != kBrushKeyStepPath) {
        BuildFootprint(stateByteA, stepBound);
        stepCursor = FootprintBuffer();
    }

    /* 0x4183D5 to 0x418441: the left button writes the cell value of the map and resets the undo buffer; the mouse move does
     * nothing here (byte 54 is zero for these keys) */
    if (leftButtonDown != 0) {
        int32_t cellValue = 1;
        if (world::InMap(mapX, mapY)) {
            const int32_t cell = mapY * tools::MapWidthGlobal() + mapX;
            const int32_t groundKind = objects::GroundGrid()[4 * cell];
            if (groundKind != 0) {
                cellValue = groundKind;
            }
        }
        LeftPressCellValue() = cellValue;
        world::UndoLog()->Reset();
    }

    /* 0x418462 to 0x418474: the undo mark of the position, then the buffer is marked */
    UndoMarkX() = mapX;
    UndoMarkY() = mapY;
    world::UndoLog()->MarkBufferedAtNextIndex();

    /* 0x418479 to 0x4186CD: the dispatch of the key */
    if (goodsKey) {
        return ScatterGoods(mapX, mapY, static_cast<uint32_t>(toolKey));
    }
    if (settlersKey) {
        return ScatterSettlers(mapX, mapY, static_cast<uint32_t>(toolKey));
    }
    return WalkGeneralKey(mapX, mapY, toolKey, stepCursor, stateDword);
}

} // namespace placement
} // namespace editor
