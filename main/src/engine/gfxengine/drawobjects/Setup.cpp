/*
 * Setup.cpp - GfxEngine.dll 0x18C11BB0..0x18C11EA2: Pieces::Setup (Pieces.hpp). It clears the frame and the column map,
 * checks the preconditions, computes the grid metrics, locks the surface of the device (or counts the device's own
 * draw), gives the extra list the area to draw (vtable slot 0) and starts the row loop at the first row.
 */
#include "engine/gfxengine/GfxImports.hpp"
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include <stdint.h>
#include "msvc6.h"
#include "engine/gfxengine/EngineCallbacks.hpp"
#include "engine/gfxengine/ExportGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxRuntime.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"
#include "engine/gfxengine/drawobjects/ExtraList.hpp"
#include "engine/gfxengine/drawobjects/Pieces.hpp"

namespace engine::gfxengine::drawobjects {

namespace {

/* the device fields that have no name yet: the object at +0x18 and the counter at +0x704 */
constexpr uint32_t kDeviceObjectOffset = 0x18;
constexpr uint32_t kDeviceCounterOffset = 0x704;
/* vtable offsets: the object's draw (slot 5), the surface lock (slot 7) */
constexpr uint32_t kVtableOffsetDraw = 0x14;
constexpr uint32_t kVtableOffsetLock = 0x1C;
/* the message ids of the original (IAT 0x18C31000 texts and the error texts) */
constexpr const char *kTextNoCells = "GFX ENGINE: Can't render objects without having a world!";
constexpr const char *kTextCounter = "GFX ENGINE: WARNING: ObjectScene Lockcounter is %d instead of 0";
constexpr const char *kTextDrawFailed = "BeginObjectScene";
constexpr const char *kTextLockFailed = "LockObjectRenderSurfaceSW";


/* BBSupportTracePrintF (IAT 0x18C31000), level 0 */
void Trace(const char *text) { engine::gfxengine::GfxImports::trace(0u, text); }

void TraceCount(const char *text, uint32_t value) { engine::gfxengine::GfxImports::trace(0u, text, value); }

/* the original's (x + (x < 0 ? 1 : 0)) / 2 with the sign taken from cdq: (v - sign) >> 1 */
int32_t HalfOf(int32_t value) { return (value - (value < 0 ? -1 : 0)) >> 1; }

using ThiscallNoArgs = uint32_t(CC_THISCALL *)(void *);
using ThiscallLock = uint32_t(CC_THISCALL *)(void *, uint32_t *, uint32_t *, uint32_t);

void *VTableEntry(void *object, uint32_t offset)
{
    void *const *const vtable = *reinterpret_cast<void *const *const *>(object);
    return vtable[offset / sizeof(void *)];
}

/* the surface lock: thiscall, the out-parameters pushed in the order of the listing (height, width, 1) */
uint32_t SurfaceLock(void *surface, uint32_t *height, uint32_t *width)
{
    return reinterpret_cast<ThiscallLock>(VTableEntry(surface, kVtableOffsetLock))(surface, height, width, 1u);
}

/* push obj; mov ecx,[obj]; call [ecx+offset]: the object is pushed as an argument and the callee pops it (ret 4) */
uint32_t CallPushedObject(void *object, uint32_t offset)
{
    uint32_t result;
    __asm__ __volatile__("pushl %1\n\t"
                         "movl (%1), %%ecx\n\t"
                         "call *%c2(%%ecx)"
                         : "=a"(result)
                         : "r"(object), "i"(offset)
                         : "ecx", "edx", "memory", "cc");
    return result;
}

/* fild value; fmul scale; fimul factor; fistp qword: the rounded product in the original's order (no C++ float math) */
int64_t RoundedProduct(const int32_t &value, const float &scale, const int32_t &factor)
{
    int64_t result;
    __asm__ __volatile__("fildl %1\n\tfmuls %2\n\tfimull %3\n\tfistpll %0"
                         : "=m"(result)
                         : "m"(value), "m"(scale), "m"(factor)
                         : "st");
    return result;
}

/* the device object at 0x18C664F4 (GfxDevice::Current) and the two fields that have no name yet */
int32_t *CounterOf(GfxDevice *device)
{
    return reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(device) + kDeviceCounterOffset);
}

void *ObjectAt(const GfxDevice *device, uint32_t offset)
{
    return *reinterpret_cast<void *const *>(reinterpret_cast<const uint8_t *>(device) + offset);
}

} /* namespace */

Status Pieces::Setup(Frame &f)
{
    /* 0x18C11BB0: every column starts with no delayed entry; the counts and the marks start at zero */
    const int32_t stride = GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x18));
    for (int32_t column = 0; column < stride; ++column)
        f.columnMap[column] = Frame::kNoDelayed;
    f.topCount = 0;
    f.listCount = 0;
    GAME_VAR(int32_t, (GFX_ADDR(S4R_objectCounts) + 0x4)) = 0;
    GAME_VAR(int32_t, (GFX_ADDR(S4R_drawState) + 0x8)) = 0;
    GAME_VAR(int32_t, (GFX_ADDR(S4R_drawState) + 0x4)) = 0;
    f.mark = 0;

    /* the early exits: a missing callback or array ends DrawObjects with success (no trace) */
    if (ExportGlobals::ObjectInfoProc() == nullptr)
        return Status::Done;
    if (GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x64)) == 0)
        return Status::Done;
    if (GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x68)) == 0)
        return Status::Done;
    if (EngineCallbacks::OwnerId() == nullptr)
        return Status::Done;

    f.stride = stride;
    f.cells = GAME_VAR(GfxMapCell *, (GFX_ADDR(S4R_viewState) + 0x1C));
    if (f.cells == nullptr) {
        Trace(kTextNoCells);
        return Status::Done;
    }

    /* 0x18C11C48: the grid metrics, the cell size and the origin (16.16 where the listing shifts by 16) */
    const int32_t rows = GAME_VAR(int32_t, (GFX_ADDR(S4R_renderConfig) + 0x10));
    const int32_t origin = GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x38));
    const int32_t cellWidth = GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x8));
    const int32_t cellHeight = GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0xC));
    f.viewWidth = cellWidth;
    f.viewHeight = cellHeight;
    const uint32_t spanBase = (static_cast<uint32_t>(rows - origin) << 14) + static_cast<uint32_t>(cellWidth);
    f.columnSpan = static_cast<int32_t>(spanBase << 2) / cellWidth;
    const int32_t cols = GAME_VAR(int32_t, (GFX_ADDR(S4R_renderConfig) + 0x14));
    f.rowSpan = static_cast<int32_t>((static_cast<uint32_t>(cols) << 16) + static_cast<uint32_t>(cellHeight)) / cellHeight;

    /* the last row of the loop: the scroll row plus the span, clamped to the map by the table at 0x18C76790 */
    const int32_t scrollY = MapViewGeometry::ScrollY();
    int32_t lastRow = scrollY + f.rowSpan + 2;
    if (lastRow < GAME_VAR(int32_t, (GFX_ADDR(S4R_scrollState) + 0x14)) && lastRow > 0)
        lastRow += GAME_VAR(uint8_t, GFX_ADDR(S4R_rowMaxHeights) + static_cast<uint32_t>(lastRow)) >> 3;
    lastRow += 11;
    f.lastRow = lastRow;

    f.heightOffset = static_cast<int32_t>(static_cast<uint32_t>(-cellHeight) << 3);
    const int32_t scale = GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x30));
    f.screenY = f.heightOffset - static_cast<int32_t>(static_cast<uint32_t>(scale) << 16);
    const int32_t halfWidth = HalfOf(cellWidth);
    f.halfViewWidth = halfWidth;
    f.halfCellOffset = -halfWidth;
    f.originX = static_cast<int32_t>(RoundedProduct(f.viewWidth, constants::kOriginScale, GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x24))));
    f.originY = static_cast<int32_t>(RoundedProduct(f.viewHeight, constants::kOriginScale, GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x28))));

    /* the device: either its own draw (counted at +0x704) or the surface lock with the surface globals */
    GfxDevice *const device = GfxDevice::Current();
    if (device->initFlag6F5 != 0 && GAME_VAR(uint8_t, (GFX_ADDR(S4R_viewState) + 0x8A)) != 0) {
        int32_t *const counter = CounterOf(device);
        if (*counter != 0) {
            TraceCount(kTextCounter, static_cast<uint32_t>(*counter));
            GfxRuntime::ReportError(0xFFFFFFFFu, kTextDrawFailed);
            return Status::Failed;
        }
        const uint32_t hr = CallPushedObject(ObjectAt(device, kDeviceObjectOffset), kVtableOffsetDraw);
        ++*counter;
        if (hr != 0) {
            GfxRuntime::ReportError(hr, kTextDrawFailed);
            return Status::Failed;
        }
    } else {
        const uint32_t hr = SurfaceLock(device->finalRenderSurface, &f.deviceHeight, &f.deviceWidth);
        if (hr != 0) {
            GfxRuntime::ReportError(hr, kTextLockFailed);
            return Status::Failed;
        }
        const uint32_t height = f.deviceHeight;
        const uint32_t width = f.deviceWidth;
        const uint32_t heightOfRows = GAME_VAR(uint32_t, (GFX_ADDR(S4R_viewState) + 0x4)) * height;
        const uint32_t surfacePointer = (width + heightOfRows) + 2u * GAME_VAR(uint32_t, GFX_ADDR(S4R_viewState));
        GAME_VAR(uint32_t, (GFX_ADDR(S4R_surfaceState) + 0x4)) = height;
        GAME_VAR(uint32_t, (GFX_ADDR(S4R_surfaceState) + 0xC)) = surfacePointer;
        GAME_VAR(uint32_t, (GFX_ADDR(S4R_surfaceState) + 0x8)) = surfacePointer;
        const uint32_t doubleRows = static_cast<uint32_t>(GAME_VAR(int32_t, (GFX_ADDR(S4R_renderConfig) + 0x10))) * 2u;
        GAME_VAR(uint32_t, GFX_ADDR(S4R_drawState)) = doubleRows;
        const uint32_t lastColumn = static_cast<uint32_t>(GAME_VAR(int32_t, (GFX_ADDR(S4R_renderConfig) + 0x14))) - 1u;
        GAME_VAR(uint32_t, (GFX_ADDR(S4R_surfaceState) + 0x10)) = lastColumn * height + doubleRows + surfacePointer;
    }

    /* the first row is the scroll row minus 7; the extra list gets the area (vtable slot 0, five arguments:
     * firstX, firstY, middle, lastRow, lastX, the order the listing pushes them in reverse) */
    const int32_t firstRow = scrollY - 7;
    ExtraList *const extra = ExtraList::Current();
    if (extra != nullptr) {
        const int32_t sHalf = HalfOf(firstRow) + GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x24));
        const int32_t firstX = sHalf - 30;
        const int32_t middle = HalfOf(lastRow - firstRow) + firstX;
        const int32_t lastX = sHalf + middle + f.columnSpan + 9;
        extra->Prepare(firstX, firstRow, middle, lastRow, lastX);
    }
    /* the caller loops while row < lastRow */
    f.row = firstRow;
    return Status::Continue;
}

} /* namespace engine::gfxengine::drawobjects */
