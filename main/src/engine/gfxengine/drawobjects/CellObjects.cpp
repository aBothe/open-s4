/*
 * CellObjects.cpp - Pieces::CellObjects (0x18C12481..0x18C12D91): the two object layers of one cell.
 *
 * The cell's layer 2 (0x18C39058, the id b) is drawn first. Then the layer 1 (0x18C39054, the id a, kept in Frame::m58)
 * is drawn, if a is not zero. Every path ends at 0x18C12D92; the caller does the rest of the cell.
 *
 * Memory of the original that this piece writes and the caller may read: cellIndex (the height as a temporary), cellX
 * (the lift), cell (the screen y after a record is read), m24 (the flag), m44 (the height offset), m4C (the screen x),
 * listCount, mark, columnMap, list and delayed. Frame::top is not used here.
 *
 * The offsets of the record that ObjectRecord does not name yet are GUESSes (see the constants below).
 */
#include "engine/gfxengine/ObjectProcSlot.hpp"
#include "engine/gfxengine/GfxImports.hpp"
#include "s4.h"
#include "engine/gfxengine/CellFlagTable.hpp"
#include "engine/gfxengine/ExportGlobals.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxHardwareState.hpp"
#include "engine/gfxengine/ObjectLayers.hpp"
#include "engine/gfxengine/drawobjects/Math.hpp"
#include "engine/gfxengine/drawobjects/ObjectRecord.hpp"
#include "engine/gfxengine/drawobjects/Pieces.hpp"

namespace engine::gfxengine::drawobjects {

namespace {

/* the flags of the cell (CellFlagTable): layer 2 needs more than 0x11, layer 1 more than 0x3B (GUESS: the names) */
constexpr uint32_t kLayerTwoFlagMin = 0x11;
constexpr uint32_t kDrawFlagMin = 0x3B;

/* the kind byte of the record (1-based) that RouteOfKind routes to a variant table or a draw */
constexpr uint32_t kKindRouteCount = 0x80;
enum KindRoute : uint8_t {
    kRouteVariantC = 0, /* kind 1: the variant table C, drawn through slot 0 */
    kRouteQueue = 1,    /* kinds 2 and 4: the variant table A, queued to the list or the delayed entries */
    kRouteList = 2,     /* kind 8: slot 3 with the list, then the record is cleared */
    kRouteVariantB = 3, /* kind 0x80: the variant table B, drawn through slot 1 */
    kRouteDirect = 4    /* the others: slot 1 at (x, y - height offset) */
};

/* the route of a kind index (kind - 1, below kKindRouteCount): the byte table the original keeps at 0x18C15B64 */
uint8_t RouteOfKind(uint32_t kindIndex)
{
    switch (kindIndex + 1) {
    case 1:
        return kRouteVariantC;
    case 2:
    case 4:
        return kRouteQueue;
    case 8:
        return kRouteList;
    case 0x80:
        return kRouteVariantB;
    default:
        return kRouteDirect;
    }
}
/* the slot of the direct draw (route 4, and the kinds outside the table) */
constexpr ObjectProcSlot kDirectSlot = ObjectProcSlot::MapObject;

/* the kinds that the code compares */
constexpr uint8_t kKindQueue = 2;
constexpr uint8_t kKindList = 8;
constexpr uint8_t kKindLayerTwoSkip = 0x10;

/* the record bytes that ObjectRecord does not name (GUESS: the names come from their uses) */
constexpr uint32_t kRecordDwordC = 0x0C;   /* cleared with the queued record */
constexpr uint32_t kRecordByte14 = 0x14;   /* cleared with the queued record */
constexpr uint32_t kRecordByte15 = 0x15;   /* cleared with the queued record */
constexpr uint32_t kRecordByte16 = 0x16;   /* cleared with the queued record */
constexpr uint32_t kRecordDword5C = 0x5C;  /* cleared with the queued record */
constexpr uint32_t kRecordScaleX = 0x18;   /* int32: scaled into the x of the variant -1 draw */
constexpr uint32_t kRecordScaleY = 0x1C;   /* int32: scaled into the y of the variant -1 draw */
constexpr uint32_t kRecordZeroDwords = 0xB4; /* a draw that is done clears 0xB4 dwords of the record */

/* the draw entries of the slots (cdecl, the caller removes the arguments). Slots 0 and 1 take four arguments, slot 3 six */
typedef void(CC_CDECL *ObjectDrawFourProc)(uint32_t flag, int32_t x, int32_t y, ObjectRecord *info);
typedef void(CC_CDECL *ObjectDrawSixProc)(uint32_t flag, int32_t x, int32_t y, ObjectRecord *info, ListDraw *entry,
                                          int32_t *count);

template <typename Proc> Proc SlotProc(ObjectProcSlot slot)
{
    return reinterpret_cast<Proc>(static_cast<uintptr_t>(GfxHardwareState::ObjectProc(slot)));
}

void DrawFour(ObjectProcSlot slot, uint32_t flag, int32_t x, int32_t y, ObjectRecord *info)
{
    SlotProc<ObjectDrawFourProc>(slot)(flag, x, y, info);
}

/* the list draw (slot 3): the entry at the end of the list and the count, which the draw may change */
void DrawList(Frame &f, uint32_t flag, int32_t y, ObjectRecord *info)
{
    SlotProc<ObjectDrawSixProc>(ObjectProcSlot::Building)(flag, f.screenX, y, info, f.list + f.listCount, &f.listCount);
}

/* the record's bytes that the original clears (rep stosd of 0xB4 dwords, from the record's first byte) */
void ZeroRecord(ObjectRecord *info)
{
    uint32_t *words = reinterpret_cast<uint32_t *>(info);
    for (uint32_t i = 0; i < kRecordZeroDwords; ++i) {
        words[i] = 0;
    }
}

/* the partial clear of a queued record (0x18C12905) */
void ClearQueuedRecord(ObjectRecord *info)
{
    info->stream = 0;
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(info) + kRecordDwordC) = 0;
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(info) + kRecordDword5C) = 0;
    *(reinterpret_cast<uint8_t *>(info) + kRecordByte14) = 0;
    *(reinterpret_cast<uint8_t *>(info) + kRecordByte15) = 0;
    *(reinterpret_cast<uint8_t *>(info) + kRecordByte16) = 0;
}

int32_t RecordDword(const ObjectRecord *info, uint32_t offset)
{
    return *reinterpret_cast<const int32_t *>(reinterpret_cast<const uint8_t *>(info) + offset);
}

/* the cell's flag (CellFlagTable::FlagOfCell: the low byte of the cell's table entry) */
uint32_t FlagOf(const GfxMapCell *cell)
{
    return CellFlagTable::FlagOfCell(reinterpret_cast<const uint8_t *>(cell));
}

/* the record of an object id, from the object info callback (fastcall: the id, then -1 unused) */
ObjectRecord *ObjectInfoOf(uint32_t id)
{
    return reinterpret_cast<ObjectRecord *>(ExportGlobals::ObjectInfoProc()(id, -1));
}

/* the height offset of a cell height. The original leaves the height in the cellIndex slot (-0x4) */
int32_t HeightOfCell(Frame &f, uint8_t height)
{
    f.cellIndex = height;
    return HeightOffset(height);
}

/* the cell pointer slot (-0x54) holds the screen y after the cell's record is read */
void SetCellSlot(Frame &f, int32_t y)
{
    f.cell = reinterpret_cast<GfxMapCell *>(static_cast<uintptr_t>(static_cast<uint32_t>(y)));
}

/* (delta * lift) >> 8 with the 32-bit product of the original (imul, sar 8) */
int32_t ScaleByLift(int32_t delta, uint32_t lift)
{
    const int32_t product = static_cast<int32_t>(static_cast<uint32_t>(delta) * lift);
    return product >> 8;
}

/* the variant -1 offset: ((value * factor + sign bias) >> 8) << 16, the bias being 0xFF for a negative product (cdq and 0xFF) */
int32_t ScaleTerm(int32_t value, int32_t factor)
{
    const int32_t product = static_cast<int32_t>(static_cast<uint32_t>(value) * static_cast<uint32_t>(factor));
    const int32_t bias = (product < 0) ? 0xFF : 0;
    const int32_t shifted = (product + bias) >> 8;
    return static_cast<int32_t>(static_cast<uint32_t>(shifted) << 16);
}

/* the neighbour cell of a variant 0..5: the byte offset of its cell from this one, the object's x (nx) and y (ny) with
 * the neighbour's height offset taken off. The neighbour's height goes through the cellIndex slot too */
void NeighbourPoint(Frame &f, const GfxMapCell *cell, uint32_t variant, int32_t &nx, int32_t &ny)
{
    const uint8_t *bytes = reinterpret_cast<const uint8_t *>(cell);
    const int32_t rowBytes = f.stride * 4; /* one row of cells, 4 bytes each */
    int32_t offset = 0;
    int32_t dy = 0; /* the y offset of the object from the screen y, before the neighbour's height offset */
    switch (variant) {
    case 0: /* the cell to the left */
        offset = -4;
        nx = f.screenX - f.viewWidth;
        dy = 0;
        break;
    case 1: /* the cell up and to the left */
        offset = -rowBytes - 4;
        nx = f.screenX - f.halfViewWidth;
        dy = -f.viewHeight;
        break;
    case 2: /* the cell up */
        offset = -rowBytes;
        nx = f.screenX + f.halfViewWidth;
        dy = -f.viewHeight;
        break;
    case 3: /* the cell to the right */
        offset = 4;
        nx = f.screenX + f.viewWidth;
        dy = 0;
        break;
    case 4: /* the cell down and to the right */
        offset = rowBytes + 4;
        nx = f.screenX + f.halfViewWidth;
        dy = f.viewHeight;
        break;
    default: /* 5: the cell down */
        offset = rowBytes;
        nx = f.screenX - f.halfViewWidth;
        dy = f.viewHeight;
        break;
    }
    const uint8_t neighbourHeight = bytes[offset];
    const int32_t ho = HeightOfCell(f, neighbourHeight);
    ny = f.screenY + dy - ho;
}

/* the draw through a slot at the offset point (variants with a lift, and the out-of-range variants with (0, 0)) */
void DrawOffset(Frame &f, uint32_t flag, ObjectProcSlot slot, int32_t nx, int32_t ny, ObjectRecord *info)
{
    const uint32_t lift = f.cellX;
    const int32_t h = f.m44;
    const int32_t x = f.screenX - ScaleByLift(f.screenX - nx, lift);
    const int32_t y = f.screenY - ScaleByLift(f.screenY - ny - h, lift) - h;
    DrawFour(slot, flag, x, y, info);
}

/* the variant tables B (kind 0x80, slot 1) and C (kind 1, slot 0). Index = variant + 1: 0 is the variant -1 draw at
 * the record's own offsets, 1..6 the neighbours 0..5, anything else traces and draws at (0, 0) */
void DrawVariant(Frame &f, GfxMapCell *cell, ObjectRecord *info, uint32_t flag, int32_t h, ObjectProcSlot slot)
{
    const uint32_t index = static_cast<uint32_t>(static_cast<int32_t>(info->variant) + 1);
    if (index > 6) {
        /* unknown variant: BB_Support trace (level 0) with the string at 0x18C3A3A8, then the draw at (0, 0) */
        engine::gfxengine::GfxImports::trace(0u, "GFX ENGINE: DATA ERROR: Illegal value in iDirection");
        DrawOffset(f, flag, slot, 0, 0, info);
        return;
    }
    if (index == 0) {
        const int32_t x = f.screenX + ScaleTerm(RecordDword(info, kRecordScaleX), f.m68);
        const int32_t y = f.screenY + ScaleTerm(RecordDword(info, kRecordScaleY), f.viewHeight >> 16);
        f.m4C = x;
        SetCellSlot(f, y);
        DrawFour(slot, flag, x, y - h, info);
        return;
    }
    int32_t nx = 0;
    int32_t ny = 0;
    NeighbourPoint(f, cell, index - 1, nx, ny);
    DrawOffset(f, flag, slot, nx, ny, info);
}

/* the variant table A (kinds 2 and 4): the object goes to the list (kind 2, while there is room) or to the delayed entry
 * of the column (kind 4). Both then clear the record */
void QueueOrDelay(Frame &f, ObjectRecord *info, int32_t nx, int32_t ny)
{
    const uint32_t lift = f.cellX;
    const int32_t h = f.m44;
    const int32_t x = f.screenX - ScaleByLift(f.screenX - nx, lift);
    const int32_t y = f.screenY - ScaleByLift(f.screenY - ny - h, lift) - h;
    if (info->kind == kKindQueue) {
        const int32_t count = f.listCount;
        if (count < Frame::kList) {
            ListDraw &entry = f.list[count];
            entry.id = static_cast<uint32_t>(f.m58);
            entry.x = x;
            entry.y = y;
            entry.shadeFactor = static_cast<uint32_t>(f.m24);
            f.listCount = count + 1;
        }
        return;
    }
    f.columnMap[f.column + f.parity] = f.mark;
    DelayedDraw &entry = f.delayed[f.mark];
    entry.id = static_cast<uint32_t>(f.m58);
    entry.x = x;
    entry.y = y;
    entry.shadeFactor = static_cast<uint32_t>(f.m24);
    f.mark = static_cast<uint8_t>(f.mark + 1);
}

/* the layer 2 object (id b, the first layer drawn; 0x18C12481..0x18C12587) */
void DrawLayerTwo(Frame &f, GfxMapCell *cell, uint32_t id)
{
    const uint32_t flag = FlagOf(cell);
    if (flag <= kLayerTwoFlagMin) {
        return;
    }
    ObjectRecord *info = ObjectInfoOf(id);
    if (info == nullptr || info->visible == 0) {
        return;
    }
    const int32_t h = HeightOfCell(f, cell->height);
    if (info->kind == kKindList) {
        if (flag > kDrawFlagMin) {
            DrawList(f, flag, f.screenY - h, info);
        }
        ZeroRecord(info);
        return;
    }
    if (info->kind == kKindLayerTwoSkip && flag <= kDrawFlagMin) {
        return;
    }
    DrawFour(ObjectProcSlot::MapObject, flag, f.screenX, f.screenY - h, info);
}

/* the layer 1 object (id a in Frame::m58; 0x18C12592..0x18C12D92) */
void DrawLayerOne(Frame &f, GfxMapCell *cell)
{
    const uint32_t flag = FlagOf(cell);
    f.m24 = static_cast<int32_t>(flag);
    if (flag <= kDrawFlagMin) {
        return;
    }
    ObjectRecord *info = ObjectInfoOf(static_cast<uint32_t>(f.m58));
    if (info == nullptr || info->visible == 0) {
        return;
    }
    f.cellX = info->lift;
    SetCellSlot(f, f.screenY);
    const int32_t h = HeightOfCell(f, cell->height);
    f.m44 = h;
    f.m4C = f.screenX;

    const uint32_t kindIndex = static_cast<uint32_t>(info->kind) - 1u; /* the unsigned compare of the original */
    if (kindIndex >= kKindRouteCount) {
        DrawFour(kDirectSlot, flag, f.screenX, f.screenY - h, info);
        return;
    }
    const uint8_t route = RouteOfKind(kindIndex);
    switch (route) {
    case kRouteVariantC:
        DrawVariant(f, cell, info, flag, h, ObjectProcSlot::Settler);
        break;
    case kRouteQueue: {
        int32_t nx = 0;
        int32_t ny = 0;
        const uint32_t variant = static_cast<uint32_t>(static_cast<int32_t>(info->variant));
        if (variant <= 5) {
            NeighbourPoint(f, cell, variant, nx, ny);
        } else {
            /* unknown variant: trace (level 0) and queue at (0, 0) */
            engine::gfxengine::GfxImports::trace(0u, "GFX ENGINE: DATA ERROR: Illegal value in iDirection");
        }
        QueueOrDelay(f, info, nx, ny);
        ClearQueuedRecord(info);
        break;
    }
    case kRouteList:
        DrawList(f, flag, f.screenY - h, info);
        ZeroRecord(info);
        break;
    case kRouteVariantB:
        DrawVariant(f, cell, info, flag, h, ObjectProcSlot::MapObject);
        break;
    default:
        DrawFour(kDirectSlot, flag, f.screenX, f.screenY - h, info);
        break;
    }
}

} /* namespace */

void Pieces::CellObjects(Frame &f)
{
    const int32_t index = f.cellIndex;
    ObjectLayers &layers = ObjectLayers::Instance();
    /* the layer 1 id is read first (it is kept in m58) and the layer 2 id second, as the original does */
    f.m58 = static_cast<int32_t>(layers.objects[index]);
    const uint32_t layerTwoId = layers.layer2[index];
    GfxMapCell *cell = f.cell; /* the cell pointer; layer 2 does not write its slot */
    if (layerTwoId != 0) {
        DrawLayerTwo(f, cell, layerTwoId);
    }
    if (f.m58 == 0) {
        return;
    }
    DrawLayerOne(f, cell);
}

} /* namespace engine::gfxengine::drawobjects */
