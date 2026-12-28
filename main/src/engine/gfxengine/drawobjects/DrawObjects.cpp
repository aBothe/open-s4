/*
 * DrawObjects.cpp - GfxEngine.dll 0x18C11BB0: the loops over rows and cells, and what stands between the pieces
 * (Pieces.hpp): the delayed draw of a cell (0x18C12D92..0x18C12DEA), the column advance, the row's extra list
 * (0x18C12E15..0x18C12F74), the row advance and the single object after the map (0x18C12F92..0x18C13010).
 */
#include "game/cheats/PlayerManacoptersFlag.hpp"
#include "engine/gfxengine/ObjectProcSlot.hpp"
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxObjectBlock.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include <stdint.h>
#include "engine/gfxengine/CellFlagTable.hpp"
#include "engine/gfxengine/ExportGlobals.hpp"
#include "engine/gfxengine/GfxHardwareState.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/drawobjects/DrawObjects.hpp"
#include "engine/gfxengine/drawobjects/ExtraList.hpp"
#include "engine/gfxengine/drawobjects/Pieces.hpp"
#include "engine/gfxengine/GfxLayerAccess.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot0.hpp"

namespace engine::gfxengine::drawobjects {

namespace {

/* the draws of slots 0 and 1, of slot 2 and of slot 3 */
using DrawProc = uint8_t(CC_CDECL *)(uint32_t shadeFactor, int32_t x, int32_t y, const void *record);
using SingleDrawProc = uint8_t(CC_CDECL *)(uint32_t shadeFactor, int32_t x, int32_t y, const void *record, ListDraw *next,
                                          int32_t *count);
constexpr uint32_t kMinVisibility = 0x3B;
constexpr uint8_t kKindSlot0 = 1, kTopLevel = 0xC0;

template <class Proc> Proc Slot(ObjectProcSlot slot) { return reinterpret_cast<Proc>(GfxHardwareState::ObjectProc(slot)); }

void DrawDelayed(Frame &f)
{
    const int32_t x = f.column + f.parity;
    const uint8_t index = f.columnMap[x];
    if (index >= Frame::kNoDelayed)
        return;
    f.columnMap[x] = Frame::kNoDelayed;
    const DelayedDraw &d = f.delayed[index];
    const void *record = ExportGlobals::ObjectInfoProc()(d.id, -1);
    Slot<DrawProc>(ObjectProcSlot::Ship)(d.shadeFactor, d.x, d.y, record);
}

/* fld value; fsub [bias]; fmul [0x18C39060]; fistp */
int32_t ExtraCoordinate(const float &value, const float &bias)
{
    int64_t result;
    __asm__ __volatile__("flds %1\n\tfsubs %2\n\tfmuls _S4R_viewState+112\n\tfistpll %0"
                         : "=m"(result) : "m"(value), "m"(bias) : "st");
    return static_cast<int32_t>(result);
}

uint32_t Visibility(const GfxMapCell &cell)
{
    const uint32_t layer = static_cast<uint32_t>(landscape::CornerPhase());
    const uint32_t index = (cell.flags3 >> 3 & 7u) + ((layer << 7) + (cell.flags3 & 7u)) * 8u;
    return CellFlagTable::EntryWord(index * 8u) & 0xFFu;
}

void DrawExtras(Frame &f)
{
    ExtraList *const list = ExtraList::Current();
    if (list == NULL)
        return;
    const GfxMapCell *const rowCells = reinterpret_cast<GfxMapCell *>(static_cast<uintptr_t>(GfxLayerAccess::Cells())) + GfxLayerAccess::MapSize() * f.row;
    ObjectRecord *record = list->First(f.row);
    if (record == NULL)
        return;
    f.m70 = f.halfViewWidth >> 16;
    for (; record != NULL; record = list->Next()) {
        const int32_t y = ExtraCoordinate(record->y, constants::kScreenRowFactor) - MapViewGeometry::ScrollFracY() - f.originY;
        const int32_t x = ExtraCoordinate(record->x, constants::kScreenColumnFactor) - f.m70 - MapViewGeometry::ScrollFracX() - f.originX
                          + MapViewGeometry::LeftGuiBorderWidth();
        const uint32_t visibility = Visibility(rowCells[record->cellOffset]);
        if (visibility <= kMinVisibility)
            continue;
        const int32_t fixedX = static_cast<int32_t>(static_cast<uint32_t>(x) << 16);
        const int32_t fixedY = static_cast<int32_t>(static_cast<uint32_t>(y) << 16);
        if (record->kind == kKindSlot0) {
            Slot<DrawProc>(ObjectProcSlot::Settler)(visibility, fixedX, fixedY, record);
        } else if (record->level >= kTopLevel) {
            if (f.topCount < Frame::kTop) {
                TopDraw &top = f.top[f.topCount++];
                top.stream = record->stream;
                top.xy = static_cast<uint32_t>(fixedY) + static_cast<uint32_t>(x);
                top.data = record->data;
                top.shadeFactor = visibility;
            }
        } else {
            Slot<DrawProc>(ObjectProcSlot::MapObject)(visibility, fixedX, fixedY, record);
        }
#if S4R_PLAYER_MANACOPTERS
        /* not in the original: these draws queue no selection mark, which the player's manacopters have */
        objectdraw::ObjectDrawSlot0::QueueSelectionMark(record, fixedX, fixedY);
#endif
    }
}

/* the one object of the block that SetGfxObject fills, at its map position */
void DrawSingle(Frame &f)
{
    const uint32_t *const block = GfxObjectBlock::Instance().dwords;
    /* block[0]: negative without an object; the low byte of block[0xB7] (+0x2DC): draw it */
    if (static_cast<int32_t>(block[0]) < 0 || static_cast<uint8_t>(block[0xB7]) == 0)
        return;
    const uint8_t *const state = reinterpret_cast<const uint8_t *>(GfxDevice::Current());
    if (state[0x740] != 0 || state[0x768] != 0)
        return;
    /* the two origin slots are reused for the screen position */
    RebuiltGfxEngine::GetScreenOffsetsByMapIndices(static_cast<int32_t>(block[1]), static_cast<int32_t>(block[2]),
                                                   f.originY, f.originX);
    Slot<SingleDrawProc>(ObjectProcSlot::Building)(0xFF, static_cast<int32_t>(static_cast<uint32_t>(f.originY) << 16),
                            static_cast<int32_t>(static_cast<uint32_t>(f.originX) << 16),
                            block + 3, &f.list[f.listCount], &f.listCount);
}

Step DrawRowCells(Frame &f)
{
    do {
        Step step = Pieces::Ground(f);
        if (step == Step::RowExtras || step == Step::NextRow)
            return step;
        if (step == Step::Objects) {
            Pieces::CellObjects(f);
            step = Step::CellDone;
        }
        if (step == Step::CellDone)
            DrawDelayed(f);
        f.screenX += f.viewWidth;
        f.column++;
        f.rowCellIndex++;
    } while (f.column < f.m70);
    return Step::RowExtras;
}

} /* namespace */

uint8_t CC_CDECL DrawObjects::Run(uint32_t cameraView)
{
    /* about 25 KB, as the original's frame (it probes the stack as well) */
    Frame f;
    Status status = Pieces::Setup(f);
    if (status != Status::Continue)
        return status == Status::Done;
    if (f.row < f.lastRow) {
        do {
            Step step = Pieces::RowHead(f);
            if (step == Step::Cells)
                step = DrawRowCells(f);
            if (step == Step::RowExtras)
                DrawExtras(f);
            f.screenY += f.viewHeight;
            f.row++;
        } while (f.row < f.lastRow);
    }
    DrawSingle(f);
    Pieces::Lists(f);
    const bool finalRows = Pieces::Fill(f);
    return Pieces::Finish(f, static_cast<uint8_t>(cameraView), finalRows) == Status::Done;
}

} /* namespace engine::gfxengine::drawobjects */
