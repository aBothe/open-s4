/*
 * Finish.cpp - GfxEngine.dll 0x18C15754..0x18C15B30: Pieces::Finish (Pieces.hpp). The final row loop calls the icon
 * callbacks (EngineCallbacks::IconSelect per row, IconGet per cell) and the slot 5 object draw for each cell that has an
 * icon; then the teardown: the device's call at 0x18C0C320, the end calls, and the outline of the
 * selection rectangle (cameraView 0). Returns Done for al=1 and Failed for al=0.
 */
#include "engine/gfxengine/ObjectProcSlot.hpp"
#include "engine/gfxengine/GfxRecordTable.hpp"
#include <stdint.h>
#include "engine/gfxengine/GfxImports.hpp"
#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"
#include <ddraw.h>
#include "engine/gfxengine/CameraViewState.hpp"
#include "engine/gfxengine/EngineCallbacks.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxHardwareState.hpp"
#include "engine/gfxengine/GfxRuntime.hpp"
#include "engine/gfxengine/GfxSurfaceCalls.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"
#include "engine/gfxengine/drawobjects/Math.hpp"
#include "engine/gfxengine/drawobjects/Pieces.hpp"

namespace engine::gfxengine::drawobjects {

namespace {

/* the device field that has no name yet: the counter at +0x704 */
constexpr uint32_t kDeviceCounterOffset = 0x704;
/* vtable offset: the surface unlock (slot 8) */
constexpr uint32_t kVtableOffsetEnd = 0x20;
/* the texts of the original */
constexpr const char *kTextEndFailed = "UnlockFinalObjectRenderSurface";
constexpr const char *kTextCounter = "GFX ENGINE: WARNING: LandscapeScene Lockcounter is %d instead of 1";


/* BBSupportTracePrintF (IAT 0x18C31000), level 0 */
void TraceCount(const char *text, uint32_t value) { engine::gfxengine::GfxImports::trace(0u, text, value); }

/* the original's (v - sign) >> 1 with the sign from cdq */
int32_t HalfOf(int32_t value) { return (value - (value < 0 ? -1 : 0)) >> 1; }

using ThiscallNoArgs = uint32_t(CC_THISCALL *)(void *);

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

int32_t *CounterOf(GfxDevice *device)
{
    return reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(device) + kDeviceCounterOffset);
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

    /* 0x18C158C6: the device's call: the objects still in the record table are drawn */
    if (GfxDevice::Current()->initFlag6F5 != 0 && GfxHardwareState::ObjectHardwareActive() != 0)
        engine::gfxengine::S4R_GfxRecordTable_Flush();

    /* 0x18C15A8C: in hardware mode the scene ends (the original calls EndScene of the Direct3D device), otherwise the
     * surface is unlocked */
    GfxDevice *const device = GfxDevice::Current();
    if (device->initFlag6F5 != 0 && GfxHardwareState::ObjectHardwareActive() != 0) {
        int32_t *const counter = CounterOf(device);
        if (*counter > 1)
            TraceCount(kTextCounter, static_cast<uint32_t>(*counter));
        --*counter;
    } else {
        const uint32_t hr = CallThiscall(device->finalRenderSurface, kVtableOffsetEnd);
        if (hr != 0) {
            GfxRuntime::ReportError(hr, kTextEndFailed);
            return Status::Failed;
        }
    }

    /* the original draws it just before the end calls, into the locked surface */
    if (cameraView == 0)
        DrawSelectionOutline();
    return Status::Done;
}

/* The original writes the pixels into the surface, which it locks for this in hardware mode. A lock reads the whole
 * picture back from the GPU, so the four lines are DirectDraw colour fills here: the backend does them where the current
 * picture is, on the GPU or in memory. */
void Pieces::DrawSelectionOutline()
{
    const RECT *const selection = CameraViewState::SelectionRectangle();
    if (selection == nullptr)
        return;

    /* the two corners in order, then clamped to the screen; all four edges are inside the outline */
    const LONG lastX = RenderConfig().width - 1, lastY = RenderConfig().height - 1;
    LONG left = selection->left < selection->right ? selection->left : selection->right;
    LONG right = selection->left < selection->right ? selection->right : selection->left;
    LONG top = selection->top < selection->bottom ? selection->top : selection->bottom;
    LONG bottom = selection->top < selection->bottom ? selection->bottom : selection->top;
    left = left < 0 ? 0 : left;
    top = top < 0 ? 0 : top;
    right = right > lastX ? lastX : right;
    bottom = bottom > lastY ? lastY : bottom;

    IDirectDrawSurface7 *const surface =
        static_cast<IDirectDrawSurface7 *>(GfxSurfaceCalls::Inner(GfxDevice::Current()->finalRenderSurface));
    DDBLTFX fx = {};
    fx.dwSize = sizeof fx;
    fx.dwFillColor = CameraViewState::SelectionRectangleColour();
    RECT edges[] = {{left, top, right + 1, top + 1},
                    {left, bottom, right + 1, bottom + 1},
                    {left, top, left + 1, bottom + 1},
                    {right, top, right + 1, bottom + 1}};
    for (RECT &edge : edges)
        surface->Blt(&edge, nullptr, nullptr, DDBLT_COLORFILL | DDBLT_WAIT, &fx);
}

} /* namespace engine::gfxengine::drawobjects */
