/*
 * RebuiltGfxEngine_Camera.cpp - the view, scroll and camera exports of GfxEngine.dll (members of RebuiltGfxEngine,
 * see RebuiltGfxEngine.hpp). Each entry is the export's address, its convention (from its ret N and the reads of
 * the stack and of ecx) and what it does:
 *
 *   SetScrollOffsets          0x18C050B0  stdcall, ret 0xC  (this, x, y)           static member (this unused)
 *   SetCameraMode             0x18C05120  stdcall, ret 8    (this, mode)           static member (this unused)
 *   SetTriangleSize           0x18C05160  stdcall, ret 8    (this, size)           member (this+0, the size)
 *   SetWindowPosition         0x18C053F0  stdcall, ret 0xC  (this, x, y)           static member (this unused)
 *   UpdateWorldPosition(x,y)  0x18C06C10  stdcall, ret 0xC  (this, x, y)           static member (this unused)
 *   UpdateWorldPosition(i)    0x18C06C90  stdcall, ret 8    (this, index)          static member (this unused)
 *   SetCameraViewPosition     0x18C07D90  stdcall, ret 0xC  (this, x, y)           static member (this unused)
 *   SetCameraTriangleSize     0x18C07E00  stdcall, ret 8    (this, size)           member (this+4, the camera size)
 *   EnableCameraWindow        0x18C07D10  stdcall, ret 0x18 (this, flag, x, y, w, h) static member (this unused)
 *   ShowCachePage             0x18C07BB0  stdcall, ret 0xC  (this, page, flags)    static member (this unused)
 *   CanChangeGround           0x18C07A40  stdcall, ret 0x10 (this, x, y, value)    static member, returns bool
 *   DrawRectangle             0x18C06DC0  stdcall, ret 0xC  (this, rect, color)    static member (this unused)
 *
 * The globals are in CameraViewState (CameraViewState.hpp). The scroll split of SetScrollOffsets and of the camera
 * functions is the original's fixed-point arithmetic (CameraViewState::Scroll::Set).
 */
#include "s4.h"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/CameraViewState.hpp"
#include "engine/gfxengine/GfxFrameState.hpp"
#include "engine/gfxengine/GfxHardwareState.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"
#include "engine/gfxengine/HeightLiftTable.hpp"
#include "engine/gfxengine/TerrainCells.hpp"
#include "engine/gfxengine/MiniMap.hpp"

namespace engine::gfxengine {

namespace {

/* the original helpers (conventions from the prologues and from the callers' stack cleanup) */
inline void SetupStep()                                                             /* 0x18C119D0: MiniMap::UpdateViewFrameSize */
{ MiniMap::UpdateViewFrameSize(); }
inline void RefreshStep()                                                           /* 0x18C11720: MiniMap::DrawViewFrame */
{ MiniMap::DrawViewFrame(); }

/* the bits of a float, as the original copies it (a dword move) */
inline uint32_t FloatBits(float value) { return *reinterpret_cast<uint32_t *>(&value); }

/* the device's dword at +0x6FC (not named in GfxDevice.hpp: a reserved word of the device object) */
inline uint32_t &DeviceWord6FC(GfxDevice *dev) { return *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(dev) + 0x6FC); }

/* the fullscreen byte of the render configuration (0x18C38FC9), read as a byte as the original does */
inline uint8_t FullscreenByte() { return *reinterpret_cast<const uint8_t *>(&RenderConfig().fullscreen); }

/* the size bounds of SetTriangleSize and SetCameraTriangleSize (signed): 0x20000 <= size <= 0xBE0000 */
inline bool SizeInRange(int32_t size) { return size >= 0x20000 && size <= 0xBE0000; }

} /* namespace */

/* 0x18C050B0: IGfxEngine::SetScrollOffsets (stdcall, ret 0xC, the engine is not used). Sets the scroll quotients and
 * fractions from x and y and the half view sizes; then the two original steps 0x18C119D0 and 0x18C11720. */
void RebuiltGfxEngine::SetScrollOffsets(int32_t x, int32_t y)
{
    GfxFrameState::Scrolled() = 1;
    CameraViewState::ViewScroll().Set(x, y, CameraViewState::View());
    SetupStep();
    RefreshStep();
}

/* 0x18C05120: IGfxEngine::SetCameraMode (stdcall, ret 8, the engine is not used). A mode of 0 or more is stored;
 * the view height is the view width, or half of it in mode 1. */
void RebuiltGfxEngine::SetCameraMode(int32_t mode)
{
    if (mode >= 0)
        MapViewGeometry::CameraMode() = mode;
    CameraViewState::Extent &view = CameraViewState::View();
    view.height = (MapViewGeometry::CameraMode() == 1) ? view.width / 2 : view.width;
    GfxFrameState::ViewChanged() = 1;
    LayerFullRedraw() = 1;
}

/* 0x18C05160: IGfxEngine::SetTriangleSize (stdcall, ret 8). this+0 holds the size (the field the constructor sets to -1).
 * An unchanged or out-of-range size is ignored. Otherwise the view size is set, the camera mode is re-applied with -1,
 * the scale floats and the twenty-fourth are computed, and the render steps run. The device's dword at +0x6FC gates a copy
 * of the scale bits into 0x18C407A0. */
void RebuiltGfxEngine::SetTriangleSize(int32_t size)
{
    if (unk00 == size)
        return;
    if (!SizeInRange(size))
        return;
    unk00 = size;
    CameraViewState::View().width = size;
    MapViewGeometry::ViewWidthFloat() = static_cast<float>(size);
    SetCameraMode(-1);
    CameraViewState::TriangleScale() = static_cast<float>(CameraViewState::View().width) * CameraViewState::ScaleConstant();
    GfxHardwareState::CacheMask() = 0xFFFF0000u;
    LayerFullRedraw() = 1;
    CameraViewState::TriangleTwentyFourth() = CameraViewState::View().width / 24;
    SetupStep();
    RefreshStep();
    HeightLiftTable::FillMain();
    GfxDevice *dev = GfxDevice::Current();
    if (dev != NULL && DeviceWord6FC(dev) != 0)
        CameraViewState::TriangleScaleCopy() = FloatBits(CameraViewState::TriangleScale());
}

/* 0x18C053F0: IGfxEngine::SetWindowPosition (stdcall, ret 0xC, the engine is not used). The position is stored when
 * the window mode flag (0x18C38FC9) is zero; otherwise both are cleared. */
void RebuiltGfxEngine::SetWindowPosition(int32_t x, int32_t y)
{
    if (FullscreenByte() == 0) {
        RenderConfig().x = x;
        RenderConfig().y = y;
    } else {
        RenderConfig().x = 0;
        RenderConfig().y = 0;
    }
}

/* 0x18C06C10: IGfxEngine::UpdateWorldPosition(x, y) (stdcall, ret 0xC, the engine is not used). With a cell array and
 * (x, y) inside the map: the cell's byte 0 is the row's maximum, the row range grows, and the world flag is set. The
 * original first runs 0x18C02590 (TerrainCells::UpdateShading) on the cell index, with flag 0. */
void RebuiltGfxEngine::UpdateWorldPosition(int32_t x, int32_t y)
{
    if (LayerCells() == 0)
        return;
    if (x < 0 || y < 0)
        return;
    if (x >= LayerMapSize() || y >= LayerMapSize())
        return;
    const int32_t index = y * LayerMapSize() + x;
    TerrainCells::UpdateShading(index, false);
    const uint8_t cell = reinterpret_cast<const TerrainCells::Cell *>(LayerCells())[index].height;
    CameraViewState::MarkRowChanged(y, cell);
}

/* 0x18C06C90: IGfxEngine::UpdateWorldPosition(index) (stdcall, ret 8, the engine is not used). The same as the (x, y)
 * version for a cell index: the row is index / map size (the original's cdq and idiv). */
void RebuiltGfxEngine::UpdateWorldPositionByIndex(int32_t index)
{
    if (LayerCells() == 0)
        return;
    if (index < 0)
        return;
    const int32_t mapSize = LayerMapSize();
    const int32_t cellCount = static_cast<int32_t>(static_cast<uint32_t>(mapSize) * static_cast<uint32_t>(mapSize));
    if (index >= cellCount)
        return;
    TerrainCells::UpdateShading(index, false);
    const int32_t row = index / LayerMapSize();
    const uint8_t cell = reinterpret_cast<const TerrainCells::Cell *>(LayerCells())[index].height;
    CameraViewState::MarkRowChanged(row, cell);
}

/* 0x18C07D90: IGfxEngine::SetCameraViewPosition (stdcall, ret 0xC, the engine is not used). The camera's scroll
 * quotients and fractions, from x and y and the half camera sizes. */
void RebuiltGfxEngine::SetCameraViewPosition(int32_t x, int32_t y)
{
    GfxFrameState::CameraScrolled() = 1;
    CameraViewState::CameraScroll().Set(x, y, CameraViewState::CameraView());
}

/* 0x18C07E00: IGfxEngine::SetCameraTriangleSize (stdcall, ret 8). this+4 holds the camera size (the field the
 * constructor sets to -1). An unchanged or out-of-range size is ignored. The camera height is the size, or half of it
 * in mode 1; the scale floats and the twenty-fourth are set; then the camera lift table is filled (0x18C06D70). */
void RebuiltGfxEngine::SetCameraTriangleSize(int32_t size)
{
    if (unk04 == size)
        return;
    if (!SizeInRange(size))
        return;
    unk04 = size;
    CameraViewState::CameraWidthFloat() = static_cast<float>(size);
    CameraViewState::CameraView().width = size;
    CameraViewState::CameraView().height = (MapViewGeometry::CameraMode() == 1) ? size / 2 : size;
    GfxFrameState::ViewChanged() = 1;
    CameraViewState::CameraTriangleScale() = static_cast<float>(size) * CameraViewState::ScaleConstant();
    GfxHardwareState::CacheMask() = 0xFFFF0000u;
    CameraViewState::CameraTriangleTwentyFourth() = size / 24;
    HeightLiftTable::FillCamera();
}

/* 0x18C07D10: IGfxEngine::EnableCameraWindow (stdcall, ret 0x18, the engine is not used). Returns false when x or y is
 * negative or the width or height is at or above its bound. Otherwise the window origin is the base (getters
 * 0x18C08BE0 and 0x18C08BF0, which only return globals) plus x and y, the size is stored, and the flag byte is the low
 * byte of the first argument. The view-changed flag is set. */
bool RebuiltGfxEngine::EnableCameraWindow(uint8_t flag, int32_t x, int32_t y, int32_t width, int32_t height)
{
    if (x < 0 || y < 0)
        return false;
    if (width >= CameraViewState::CameraMaxWidth() || height >= CameraViewState::CameraMaxHeight())
        return false;
    CameraViewState::Window &window = CameraViewState::CameraWindow();
    window.origin.x = CameraViewState::CameraBase().x + x;
    window.origin.y = CameraViewState::CameraBase().y + y;
    window.height = height;
    window.width = width;
    CameraViewState::CameraWindowFlag() = flag;
    GfxFrameState::ViewChanged() = 1;
    return true;
}

/* 0x18C07BB0: IGfxEngine::ShowCachePage (stdcall, ret 0xC, the engine is not used). Stores the page, and bit 0 and bit 1
 * of the flags as two bytes (set when the bit is set). */
void RebuiltGfxEngine::ShowCachePage(uint32_t page, uint8_t flags)
{
    CameraViewState::CachePage() = page;
    CameraViewState::CachePageBit0() = (flags & 1) != 0 ? 1 : 0;
    CameraViewState::CachePageBit1() = (flags & 2) != 0 ? 1 : 0;
}

/* 0x18C07A40: IGfxEngine::CanChangeGround (stdcall, ret 0x10, the engine is not used). False without a cell array;
 * otherwise the result of 0x18C02070 (TerrainCells::CanChangeGroundType) with x, y, the cell index y * map size + x, and value. */
bool RebuiltGfxEngine::CanChangeGround(int32_t x, int32_t y, int32_t value)
{
    if (LayerCells() == 0)
        return false;
    const int32_t index = y * LayerMapSize() + x;
    return TerrainCells::CanChangeGroundType(x, y, index, value);
}

/* 0x18C06DC0: IGfxEngine::DrawRectangle (stdcall, ret 0xC, the engine is not used). Stores the rectangle pointer and
 * the 16-bit colour in the draw globals. */
void RebuiltGfxEngine::DrawRectangle(RECT *rect, uint16_t color)
{
    CameraViewState::SelectionRectangle() = rect;
    CameraViewState::SelectionRectangleColour() = color;
}

/* 0x18C08BE0: the camera base x (thiscall, ret 0): the first dword of the base point, which the original returns in eax */
int32_t RebuiltGfxEngine::GetCameraBaseX()
{
    return CameraViewState::CameraBase().x;
}

int32_t CC_THISCALL S4R_RebuiltGfxEngine_GetCameraBaseX(RebuiltGfxEngine *self)
{
    return self->GetCameraBaseX();
}

/* 0x18C08BF0: the camera base y (thiscall, ret 0): the second dword of the base point (0x18C40C1C) */
int32_t RebuiltGfxEngine::GetCameraBaseY()
{
    return CameraViewState::CameraBase().y;
}

int32_t CC_THISCALL S4R_RebuiltGfxEngine_GetCameraBaseY(RebuiltGfxEngine *self)
{
    return self->GetCameraBaseY();
}

} /* namespace engine::gfxengine */
