/* MapMarks.cpp - 0x423E20, 0x423F70 and 0x424640; see MapMarks.hpp. */
#include "views/MapMarks.hpp"

#include <string.h>

#include "Original.hpp"
#include "info/PointPairCursor.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "tools/ToolCellFunctions.hpp"
#include "objects/ObjectEntryLog.hpp"
#include "objects/ObjectRecordList.hpp"
#include "views/MapViewGlobals.hpp"
#include "views/ViewCellNeighbours.hpp"
#include "imports/GfxEngineImports.hpp"

namespace editor {
namespace views {

namespace {

/* 0x448284: the number of offsets that the search walks (copied from the exe) */
constexpr int32_t kNearestOffsetCount = 91;

constexpr uint16_t kVariantGraphicBase = 0x5024;
constexpr uint8_t kFillValue = 0x63;

using UpdateWorldPositionFunction = void(CC_STDCALL *)(void *engine, int32_t cell);
using SetColorCallbackFunction = void(CC_STDCALL *)(void *engine, uintptr_t callback);
using RefreshMiniMapFunction = void(CC_STDCALL *)(void *engine);
using ThisFunction = void(CC_THISCALL *)(void *self);

/* the graphic of a mark kind (the high nibble of the mark byte, 0 to 0x50), or 0 for a value that is no kind */
uint32_t MarkGraphic(uint32_t kind) {
    switch (kind) {
    case 0x00: return 0x16;
    case 0x10: return 0x13;
    case 0x20: return 0x12;
    case 0x30: return 0x11;
    case 0x40: return 0x15;
    case 0x50: return 0x14;
    default: return 0;
    }
}

void StoreMark(int32_t cell, uint32_t graphic, int32_t diagonal) {
    uint16_t phase = static_cast<uint16_t>((diagonal % 16) << 8);
    ViewMarkGraphics()[cell] = static_cast<uint16_t>(graphic + phase);
    uint8_t variant = ViewMarkCells()[cell * 4 + 3] & 0xF;
    ViewMarkVariantGraphics()[cell] = static_cast<uint16_t>(variant + phase + kVariantGraphicBase);
}

uint8_t CellValue(int32_t cell) { return ViewGroundCells()[cell * 4 + 1]; }

objects::ObjectEntryLog *EntryLog() { return OriginalGlobal<objects::ObjectEntryLog *>(0x48DB0C); }

/* notes the old value of the cell, clears it and tells the engine */
void ClearCell(int32_t cell) {
    objects::S4R_ObjectEntryLog_Append(EntryLog(), cell, 1, CellValue(cell));
    ViewGroundCells()[cell * 4 + 1] = 0;
    ::editor::imports::gfxengine::UpdateWorldPosition()(ViewGfxEngine(), cell);
}

bool InsideMap(int32_t x, int32_t y) {
    int32_t size = ViewMapSize();
    return x >= 0 && x < size && y >= 0 && y < size;
}

/* the value at step / count of the way back from `from`, rounded */
int32_t LinePoint(int32_t from, int32_t delta, int32_t step, float slope) {
    double offset = static_cast<double>(step) * slope;
    double value = delta < 0 ? offset + from : from - offset;
    return static_cast<int32_t>(value + 0.5);
}

void CallFirstSlot(uintptr_t address) {
    void *object = OriginalGlobal<void *>(address);
    if (object != nullptr)
        (*static_cast<ThisFunction **>(object))[0](object);
}

} // namespace

void CC_CDECL S4R_UpdateCellMark(int32_t cell) {
    if (ViewMarksShown() == 0)
        return;
    int32_t size = ViewMapSize();
    int32_t x = cell % size;
    int32_t y = cell / size;
    uint8_t mark = ViewMarkCells()[cell * 4 + 3];
    if (mark != 0) {
        /* a value that is no kind gives graphic 0, still with the phase */
        StoreMark(cell, MarkGraphic(mark & 0xF0), x + y);
    } else {
        ViewMarkVariantGraphics()[cell] = 0;
        ViewMarkGraphics()[cell] = 0;
    }
}

void CC_CDECL S4R_ClearLineToNearestMarkedCell(int32_t x, int32_t y) {
    info::PointPairCursor *offsets = reinterpret_cast<info::PointPairCursor *>(OriginalAddress(0x46CEE8));
    offsets->Rewind();
    const int32_t count = kNearestOffsetCount;

    /* the nearest cell of the fill value with exactly one neighbour of the matching kinds */
    int32_t fromX = 0;
    int32_t fromY = 0;
    bool found = false;
    for (int32_t i = 0; i < count; ++i) {
        fromX = offsets->NextValue() + x;
        fromY = offsets->NextValue() + y;
        if (!InsideMap(fromX, fromY))
            continue;
        int32_t cell = ViewMapSize() * fromY + fromX;
        if (CellValue(cell) == kFillValue && CountMatchingNeighbours(fromX, fromY, cell) == 1) {
            found = true;
            break;
        }
    }
    if (!found)
        return;

    /* the nearest cell of value 0 */
    offsets->Rewind();
    int32_t toX = 0;
    int32_t toY = 0;
    bool free = false;
    int32_t tried = 0;
    do {
        toX = offsets->NextValue() + x;
        toY = offsets->NextValue() + y;
        if (InsideMap(toX, toY) && CellValue(ViewMapSize() * toY + toX) == 0) {
            free = true;
            break;
        }
        ++tried;
    } while (tried < count);
    if (!free)
        return;

    const int32_t dx = toX - fromX;
    const int32_t dy = toY - fromY;
    const int32_t width = dx < 0 ? -dx : dx;
    const int32_t height = dy < 0 ? -dy : dy;
    float slope = 0.0f;
    /* walk from the free cell back to the marked one, two cells a step so that the line has no diagonal gaps */
    if ((width > height ? width : height) == width) {
        if (dy != 0)
            slope = static_cast<float>(static_cast<double>(height) / width);
        int32_t column = toX;
        int32_t line = toY;
        for (int32_t step = 1; step <= width;) {
            ClearCell(line * ViewMapSize() + column);
            line = LinePoint(toY, dy, step, slope);
            ClearCell(ViewMapSize() * line + column);
            ++step;
            if (dx >= 0)
                --column;
            else
                ++column;
        }
    } else {
        if (dx != 0)
            slope = static_cast<float>(static_cast<double>(width) / height);
        int32_t column = toX;
        int32_t line = toY;
        for (int32_t step = 1; step <= height;) {
            ClearCell(ViewMapSize() * line + column);
            column = LinePoint(toX, dx, step, slope);
            ClearCell(ViewMapSize() * line + column);
            ++step;
            if (dy >= 0)
                --line;
            else
                ++line;
        }
    }
}

void CC_CDECL S4R_RefreshMapMarks(int32_t size, uint8_t force) {
    int32_t shown = ViewMarksShown();
    int32_t &lastShown = OriginalGlobal<int32_t>(0x48DB34);
    if (shown == lastShown && force == 0)
        return;
    if (ViewMarkGraphics() == nullptr || ViewMarkVariantGraphics() == nullptr)
        return;
    lastShown = shown;
    uint32_t bytes = static_cast<uint32_t>(size * size) * 2u;
    memset(ViewMarkGraphics(), 0, bytes);
    memset(ViewMarkVariantGraphics(), 0, bytes);

    if (ViewMarksShown() != 0) {
        void *engine = ViewGfxEngine();
        if (engine != nullptr) {
            ::editor::imports::gfxengine::SetMiniMapColorCallback()(engine, 0);
            ::editor::imports::gfxengine::ForceMiniMapRefresh()(ViewGfxEngine());
        }
        int32_t cell = 0;
        for (int32_t row = 0; row < size; ++row) {
            for (int32_t x = 0; x < size; ++x, ++cell) {
                ViewGroundCells()[cell * 4 + 3] &= 0x7F;
                uint8_t mark = ViewMarkCells()[cell * 4 + 3];
                if (mark == 0)
                    continue;
                uint32_t kind = mark & 0xF0;
                if (kind > 0x50 || MarkGraphic(kind) == 0)
                    continue;
                StoreMark(cell, MarkGraphic(kind), row + x);
            }
        }
    } else {
        CallFirstSlot(0x48DAF4);
        objects::ObjectRecordList *records = OriginalGlobal<objects::ObjectRecordList *>(0x48DB00);
        if (records != nullptr)
            records->MarkBorderCells();
        CallFirstSlot(0x48DAF8);
        CallFirstSlot(0x48DAFC);
        records = OriginalGlobal<objects::ObjectRecordList *>(0x48DB00);
        if (records != nullptr)
            records->StampRecordCells();
        mapsupport::RandomMapSetup::StampSlotsIntoMinimap();
        void *engine = ViewGfxEngine();
        if (engine != nullptr) {
            ::editor::imports::gfxengine::SetMiniMapColorCallback()(engine, reinterpret_cast<uintptr_t>(&tools::S4R_ToolTripleForCellWord));
            ::editor::imports::gfxengine::ForceMiniMapRefresh()(ViewGfxEngine());
        }
    }
}

} // namespace views
} // namespace editor
