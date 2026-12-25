/*
 * Finish.cpp - GfxEngine.dll 0x18C15754..0x18C15B30: Pieces::Finish (Pieces.hpp). The final row loop calls the icon
 * callbacks (EngineCallbacks::IconSelect per row, IconGet per cell) and the slot 5 object draw for each cell that has an
 * icon; then the teardown: the device's call at 0x18C0C320, the surface lock (cameraView 0), the bounding box, the
 * fill of the rectangle, and the object's end calls. Returns Done for al=1 and Failed for al=0.
 */
#include "engine/gfxengine/ObjectProcSlot.hpp"
#include "engine/gfxengine/GfxRecordTable.hpp"
#include <stdint.h>
#include "engine/gfxengine/GfxImports.hpp"
#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"
#include "engine/gfxengine/EngineCallbacks.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxHardwareState.hpp"
#include "engine/gfxengine/GfxRuntime.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"
#include "engine/gfxengine/drawobjects/Math.hpp"
#include "engine/gfxengine/drawobjects/Pieces.hpp"

namespace engine::gfxengine::drawobjects {

namespace {

/* the device fields that have no name yet: the object at +0x18 and the counter at +0x704 */
constexpr uint32_t kDeviceObjectOffset = 0x18;
constexpr uint32_t kDeviceCounterOffset = 0x704;
/* vtable offsets: the surface lock (slot 7), the surface unlock (slot 8), the end of the
 * scene (slot 6, pushed) */
constexpr uint32_t kVtableOffsetLock = 0x1C;
constexpr uint32_t kVtableOffsetEnd = 0x20;
constexpr uint32_t kVtableOffsetPushedEnd = 0x18;
/* the texts of the original */
constexpr const char *kTextLockFailed = "LockSoftwareObjectSurface";
constexpr const char *kTextEndFailed = "UnlockFinalObjectRenderSurface";
constexpr const char *kTextCounter = "GFX ENGINE: WARNING: LandscapeScene Lockcounter is %d instead of 1";
constexpr const char *kTextCountFailed = "EndObjectScene";


/* BBSupportTracePrintF (IAT 0x18C31000), level 0 */
void TraceCount(const char *text, uint32_t value) { engine::gfxengine::GfxImports::trace(0u, text, value); }

/* the original's (v - sign) >> 1 with the sign from cdq */
int32_t HalfOf(int32_t value) { return (value - (value < 0 ? -1 : 0)) >> 1; }

using ThiscallNoArgs = uint32_t(CC_THISCALL *)(void *);
using ThiscallLock = uint32_t(CC_THISCALL *)(void *, uint32_t *, uint32_t *, uint32_t);

void *VTableEntry(void *object, uint32_t offset)
{
    void *const *const vtable = *reinterpret_cast<void *const *const *>(object);
    return vtable[offset / sizeof(void *)];
}

/* call [vtable+offset] with ecx = object and no arguments (thiscall) */
uint32_t CallThiscall(void *object, uint32_t offset)
{
    return reinterpret_cast<ThiscallNoArgs>(VTableEntry(object, offset))(object);
}

/* the surface lock: thiscall, the out-parameters in the order of the listing (height, width, 1) */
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

int32_t *CounterOf(GfxDevice *device)
{
    return reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(device) + kDeviceCounterOffset);
}

void *ObjectAt(const GfxDevice *device, uint32_t offset)
{
    return *reinterpret_cast<void *const *>(reinterpret_cast<const uint8_t *>(device) + offset);
}

/* one row of the final loop (18C15754..18C15891): the row's icon select, then the cells from the start column */
void FinalRow(Frame &f)
{
    const int32_t row = f.row;
    const int32_t s = GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x24));
    const int32_t parity = row & 1;
    f.parity = parity;

    /* the first screen x of the row: the view origin less the span and the half columns, shifted by 16 */
    const int32_t span = static_cast<int32_t>(static_cast<uint32_t>(f.viewWidth) * 30u) >> 16;
    int32_t screenX = GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x38)) - span - (f.viewWidth >> 16) - GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x2C));
    screenX = static_cast<int32_t>(static_cast<uint32_t>(screenX) << 16);
    if (parity == 0)
        screenX += f.halfCellOffset;

    const int32_t half = HalfOf(row);
    const int32_t sHalf = half + s;
    const int32_t colStart = sHalf - 30;
    f.heightOffset = f.rowCellIndex + s + half - 30;

    if (row < 0 || row >= GAME_VAR(int32_t, (GFX_ADDR(S4R_scrollState) + 0x14)))
        return;
    EngineCallbacks::IconSelect()(row);
    const int32_t colEnd = sHalf + f.columnSpan + 9;
    f.originY = colEnd;
    if (colStart >= colEnd)
        return;

    int32_t counter = colStart;
    int32_t column = colStart + parity;
    const GfxMapCell *cell = f.cells + (f.heightOffset + parity);
    const int32_t mapLimit = GAME_VAR(int32_t, (GFX_ADDR(S4R_scrollState) + 0x14));
    do {
        if (column >= 0 && column < mapLimit) {
            const uint8_t visibility = EngineCallbacks::IconGet()(static_cast<unsigned>(column));
            f.originX = static_cast<int32_t>((static_cast<uint32_t>(f.originX) & ~0xFFu) | visibility);
            if (visibility == 0xFF)
                break;
            if (visibility != 0) {
                const uint8_t height = cell->height;
                f.heightOffset = height;
                const int32_t y = f.screenY - HeightOffset(height);
                /* the building spot draw: four arguments, pushed as 0, x, y, visibility */
                reinterpret_cast<void(CC_CDECL *)(uint32_t, int32_t, int32_t, uint32_t)>(
                    GfxHardwareState::ObjectProc(ObjectProcSlot::BuildingSpot))(0u, screenX, y, visibility);
            }
        }
        screenX += f.viewWidth;
        f.cellIndex = counter;
        ++counter;
        ++column;
        ++cell;
    } while (counter < colEnd);
}

} /* namespace */

Status Pieces::Finish(Frame &f, uint8_t cameraView, bool finalRows)
{
    /* 0x18C15754: the final row loop from the scroll row minus 7 to the scroll row plus the span and 0x10 */
    /* Fill has set screenY, row and rowCellIndex for it */
    if (finalRows) {
        do {
            FinalRow(f);
            f.rowCellIndex += f.stride;
            f.screenY += f.viewHeight;
            ++f.row;
        } while (f.row < GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x28)) + f.rowSpan + 0x10);
    }

    /* 0x18C158C6: the device's call, then the surface and the bounding box (only for cameraView 0) */
    GfxDevice *device = GfxDevice::Current();
    if (device->initFlag6F5 != 0 && GAME_VAR(uint8_t, (GFX_ADDR(S4R_viewState) + 0x8A)) != 0)
        engine::gfxengine::S4R_GfxRecordTable_Flush();

    int32_t *const bounds = GAME_VAR(int32_t *, (GFX_ADDR(S4R_viewState) + 0x6C));
    if (bounds != nullptr && cameraView == 0) {
        device = GfxDevice::Current();
        if (device->initFlag6F5 != 0 && GAME_VAR(uint8_t, (GFX_ADDR(S4R_viewState) + 0x8A)) != 0) {
            const uint32_t hr = SurfaceLock(device->finalRenderSurface, &f.deviceHeight, &f.deviceWidth);
            if (hr != 0) {
                GfxRuntime::ReportError(hr, kTextLockFailed);
                return Status::Failed;
            }
            GAME_VAR(uint32_t, (GFX_ADDR(S4R_surfaceState) + 0xC)) = f.deviceWidth;
            GAME_VAR(uint32_t, (GFX_ADDR(S4R_surfaceState) + 0x8)) = f.deviceWidth;
            GAME_VAR(uint32_t, GFX_ADDR(S4R_drawState)) = static_cast<uint32_t>(GAME_VAR(int32_t, (GFX_ADDR(S4R_renderConfig) + 0x10))) * 2u;
            GAME_VAR(uint32_t, (GFX_ADDR(S4R_surfaceState) + 0x4)) = f.deviceHeight;
        }

        /* the bounding box: the two pairs in order (min and max), then clamped to the grid */
        const int32_t a = bounds[0];
        const int32_t b = bounds[1];
        const int32_t c = bounds[2];
        const int32_t d = bounds[3];
        int32_t minA = a < c ? a : c;
        int32_t maxA = a < c ? c : a;
        int32_t minB = b < d ? b : d;
        int32_t maxB = b < d ? d : b;
        GAME_VAR(int32_t, (GFX_ADDR(S4R_drawScratch) + 0x8)) = minA;
        GAME_VAR(int32_t, (GFX_ADDR(S4R_drawScratch) + 0xC)) = minB;
        GAME_VAR(int32_t, (GFX_ADDR(S4R_drawScratch) + 0x10)) = maxA;
        GAME_VAR(int32_t, (GFX_ADDR(S4R_drawScratch) + 0x14)) = maxB;
        if (minA < 0)
            GAME_VAR(int32_t, (GFX_ADDR(S4R_drawScratch) + 0x8)) = minA = 0;
        if (minB < 0)
            GAME_VAR(int32_t, (GFX_ADDR(S4R_drawScratch) + 0xC)) = minB = 0;
        const int32_t cols = GAME_VAR(int32_t, (GFX_ADDR(S4R_renderConfig) + 0x14));
        if (maxB >= cols)
            GAME_VAR(int32_t, (GFX_ADDR(S4R_drawScratch) + 0x14)) = maxB = cols - 1;
        const int32_t rows = GAME_VAR(int32_t, (GFX_ADDR(S4R_renderConfig) + 0x10));
        if (maxA >= rows)
            GAME_VAR(int32_t, (GFX_ADDR(S4R_drawScratch) + 0x10)) = maxA = rows - 1;

        /* the rectangle fill (pushal/popal in the listing): words of 0x18C39068 in the surface */
        const int32_t pitch = GAME_VAR(int32_t, (GFX_ADDR(S4R_surfaceState) + 0x4));
        uint8_t *edi = GAME_VAR(uint8_t *, (GFX_ADDR(S4R_surfaceState) + 0x8)) + minB * pitch + minA + minA;
        uint8_t *const start = edi;
        uint8_t *esi = start + 2 * (maxA - minA);
        const uint16_t word = GAME_VAR(uint16_t, (GFX_ADDR(S4R_viewState) + 0x78));
        do {
            *reinterpret_cast<uint16_t *>(edi) = word;
            edi += 2;
        } while (reinterpret_cast<uintptr_t>(edi) <= reinterpret_cast<uintptr_t>(esi));
        edi = start;
        int32_t rowsLeft = maxB - minB;
        if (rowsLeft != 0) {
            do {
                esi += pitch;
                edi += pitch;
                *reinterpret_cast<uint16_t *>(edi) = word;
                *reinterpret_cast<uint16_t *>(esi) = word;
                --rowsLeft;
            } while (rowsLeft > 0);
            do {
                edi += 2;
                *reinterpret_cast<uint16_t *>(edi) = word;
            } while (reinterpret_cast<uintptr_t>(edi) < reinterpret_cast<uintptr_t>(esi));
        }

        /* 0x18C15A63: in hardware mode the lock taken above is released (slot 8). Both jumps that skip this block in
         * the listing (no rectangle, cameraView set) skip the unlock too. */
        device = GfxDevice::Current();
        if (device->initFlag6F5 != 0 && GAME_VAR(uint8_t, (GFX_ADDR(S4R_viewState) + 0x8A)) != 0) {
            const uint32_t hr = CallThiscall(device->finalRenderSurface, kVtableOffsetEnd);
            if (hr != 0) {
                GfxRuntime::ReportError(hr, kTextEndFailed);
                return Status::Failed;
            }
        }
    }

    /* 0x18C15A8C: in hardware mode the scene ends (the object at +0x18, slot 6), otherwise the surface is unlocked */
    device = GfxDevice::Current();
    if (device->initFlag6F5 != 0 && GAME_VAR(uint8_t, (GFX_ADDR(S4R_viewState) + 0x8A)) != 0) {
        int32_t *const counter = CounterOf(device);
        if (*counter > 1)
            TraceCount(kTextCounter, static_cast<uint32_t>(*counter));
        const uint32_t hr = CallPushedObject(ObjectAt(device, kDeviceObjectOffset), kVtableOffsetPushedEnd);
        if (hr != 0)
            GfxRuntime::ReportError(hr, kTextCountFailed);
        --*counter;
        if (hr == 0)
            return Status::Done;
        GfxRuntime::ReportError(hr, kTextCountFailed);
        return Status::Failed;
    }

    const uint32_t hr = CallThiscall(device->finalRenderSurface, kVtableOffsetEnd);
    if (hr == 0)
        return Status::Done;
    GfxRuntime::ReportError(hr, kTextEndFailed);
    return Status::Failed;
}

} /* namespace engine::gfxengine::drawobjects */
