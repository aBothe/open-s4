/* ToolCellFunctions.cpp - the free functions of ToolCellFunctions.hpp: 0x411310, 0x411340, 0x4113A0, 0x4113E0, 0x4114E0,
 * 0x411A40 and 0x413410. */
#include "tools/ToolCellFunctions.hpp"

#include "Original.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "tools/MapObjectCells.hpp"
#include "world/MapGrids.hpp"
#include "tools/ToolGlobals.hpp"

namespace editor {
namespace tools {

namespace {

constexpr int32_t kTripleValueHigh = 0x64;
constexpr int32_t kTripleValueFull = 0xFF;

} // namespace

/* 0x411310: the argument is popped by the stdcall return; the map width and 2 are passed to 0x41D1F0. */
int32_t CC_STDCALL S4R_ToolCallWithMapWidth(int32_t ignored) {
    (void)ignored;
    world::MapGrids::Fixup(MapWidthGlobal(), 2); /* 0x41D1F0; eax of the original is not a result (see the doubts) */
    return 0;
}

/* 0x411340: three calls with the map width and the second arguments 0x4000, 8 and 0x1400. */
int32_t CC_CDECL S4R_ToolCallWithMapWidthThrice() {
    world::MapGrids::Fixup(MapWidthGlobal(), 0x4000);
    world::MapGrids::Fixup(MapWidthGlobal(), 8);
    world::MapGrids::Fixup(MapWidthGlobal(), 0x1400);
    return 0;
}

/* 0x4113A0: the object at 0x48DAF4 is the thiscall object; with no object the result is 0 (al). The original passes the
 * arguments as first, second, third and then 0. */
bool CC_STDCALL S4R_ToolTryAddEntry(int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument) {
    void *list = EntryListGlobal();
    if (list == nullptr) {
        return false;
    }
    int32_t result = static_cast<MapObjectCells *>(list)->AddObject(firstArgument, secondArgument, thirdArgument, 0);
    return result > 0;
}

/* 0x4113E0: the two calls take the random map setup object (0x485580) as thiscall object; 0x4245B0 takes no arguments and
 * its eax is the result. */
int32_t CC_STDCALL S4R_ToolRunSetupSteps(int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument) {
    mapsupport::S4R_RandomMapSetup_SetSlotSecondValue(reinterpret_cast<mapsupport::RandomMapSetup *>(RandomMapSetupObject()), firstArgument, secondArgument);
    mapsupport::S4R_RandomMapSetup_SetSlotThirdValue(reinterpret_cast<mapsupport::RandomMapSetup *>(RandomMapSetupObject()), firstArgument, thirdArgument);
    mapsupport::RandomMapSetup::StampSlotsIntoMinimap();
    /* 0x4245B0 leaves the SlotCount of its last call in eax (the loop's compare) */
    return mapsupport::RandomMapSetup::Instance().SlotCount();
}

/* 0x4114E0: the width's square is stored as a dword; eax keeps the width. */
int32_t CC_CDECL S4R_ToolStoreMapCellCount() {
    int32_t width = MapWidthGlobal();
    MapCellCountGlobal() = static_cast<uint32_t>(width) * static_cast<uint32_t>(width);
    return width;
}

/* 0x411A40: the cell word 0 means no triple (null). The kind comes from the high nibble (0xF000). */
int32_t *CC_FASTCALL S4R_ToolTripleForCellWord(uint32_t cellIndex) {
    uint32_t cellWord = CellWordsGlobal()[cellIndex];
    if (cellWord == 0) {
        return nullptr;
    }
    uint32_t kind = cellWord >> 12;
    if (kind > 3) {
        return &TripleFirstGlobal();
    }
    switch (kind) {
    case 0:
        if (KindEnabledFlag0() == 0) {
            return nullptr;
        }
        TripleThirdGlobal() = kTripleValueHigh;
        TripleSecondGlobal() = kTripleValueHigh;
        TripleFirstGlobal() = kTripleValueHigh;
        break;
    case 1:
        if (KindEnabledFlag1() == 0) {
            return nullptr;
        }
        TripleThirdGlobal() = 0;
        TripleSecondGlobal() = kTripleValueFull;
        TripleFirstGlobal() = kTripleValueFull;
        break;
    case 2:
        if (KindEnabledFlag2() == 0) {
            return nullptr;
        }
        TripleThirdGlobal() = kTripleValueFull;
        TripleSecondGlobal() = kTripleValueFull;
        TripleFirstGlobal() = kTripleValueFull;
        break;
    case 3:
        if (KindEnabledFlag3() == 0) {
            return nullptr;
        }
        TripleThirdGlobal() = 0;
        TripleSecondGlobal() = 0;
        TripleFirstGlobal() = kTripleValueFull;
        break;
    }
    return &TripleFirstGlobal();
}

/* 0x413410: scans the cell info grid (4 bytes per cell) for a nonzero byte 0 equal to the argument. */
int32_t CC_STDCALL S4R_ToolAnyCellInfoEquals(int32_t value) {
    uint32_t width = static_cast<uint32_t>(MapWidthGlobal());
    int32_t cellCount = static_cast<int32_t>(width * width);
    uint8_t *cellInfo = CellInfoGlobal();
    for (int32_t cell = 0; cell < cellCount; ++cell) {
        uint8_t byteZero = cellInfo[cell * 4];
        if (byteZero != 0 && static_cast<int32_t>(byteZero) == value) {
            return 1;
        }
    }
    return 0;
}

/* 0x411270 and 0x411430: the factor 1.65 (float 0x445698 and 0x445764) times 256 (float 0x4455A0) is exact in a float, and
 * the original's _ftol (0x44455C) truncates it to an int32, which static_cast does too. */
namespace {
constexpr float kScaleFactor = 1.65f;
constexpr float kScaleBase = 256.0f;
} // namespace

int32_t CC_CDECL S4R_ToolStoreScaledValueA() {
    ScaledValueAGlobal() = static_cast<int32_t>(kScaleFactor * kScaleBase);
    return ScaledValueAGlobal();
}

int32_t CC_CDECL S4R_ToolStoreScaledValueB() {
    ScaledValueBGlobal() = static_cast<int32_t>(kScaleFactor * kScaleBase);
    return ScaledValueBGlobal();
}

/* 0x411380: the ground grid pointer, read after the switch of the moved data (see MovedData.hpp). */
uint8_t *CC_CDECL S4R_HostGroundGridPointer() { return OriginalGlobal<uint8_t *>(0x48DB18); }

/* 0x411390: the cell info grid pointer. */
uint8_t *CC_CDECL S4R_HostCellInfoGridPointer() { return OriginalGlobal<uint8_t *>(0x48DB1C); }

} // namespace tools
} // namespace editor
