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
 * The globals are the originals' (the names come from their use). The scroll split of SetScrollOffsets and of the
 * camera functions is the original's fixed-point arithmetic: the quotient of (v << 15) by half of the view size, and
 * the fraction, the remainder of the same division shifted right by 15 (sar edx, 0xF in the listings).
 */
#include "s4.h"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/camera/CameraGlobals.hpp"

namespace engine::gfxengine {

namespace {

/* the original helpers (conventions from the prologues and from the callers' stack cleanup) */
inline void SetupStep()                                                             /* 0x18C119D0, cdecl, no arguments */
{ ((void(CC_CDECL *)())0x18C119D0)(); }
inline void RefreshStep()                                                           /* 0x18C11720, cdecl, no arguments */
{ ((void(CC_CDECL *)())0x18C11720)(); }
inline void ResetRenderStep()                                                       /* 0x18C06D30, cdecl, no arguments */
{ ((void(CC_CDECL *)())0x18C06D30)(); }
inline void FillCameraTable()                                                       /* 0x18C06D70, cdecl, no arguments */
{ ((void(CC_CDECL *)())0x18C06D70)(); }
inline void CellUpdate(int32_t index, int32_t flag)                                 /* 0x18C02590, cdecl(index, flag) */
{ ((void(CC_CDECL *)(int32_t, int32_t))0x18C02590)(index, flag); }
inline bool GroundCheck(int32_t x, int32_t y, int32_t index, int32_t value)         /* 0x18C02070, cdecl(x, y, index, value) -> al */
{ return ((bool(CC_CDECL *)(int32_t, int32_t, int32_t, int32_t))0x18C02070)(x, y, index, value); }

/* the globals of the view (GfxEngine.dll, image base 0x18C00000) */
inline int32_t &ViewWidth() { return GAME_VAR(int32_t, 0x18C38FF8); }          /* the view size (the triangle width) */
inline int32_t &ViewHeight() { return GAME_VAR(int32_t, 0x18C38FFC); }         /* the view height */
inline int32_t &WindowX() { return GAME_VAR(int32_t, 0x18C38FE0); }            /* the window position, set by SetWindowPosition */
inline int32_t &WindowY() { return GAME_VAR(int32_t, 0x18C38FE4); }
inline uint8_t &WindowModeFlag() { return GAME_VAR(uint8_t, 0x18C38FC9); }     /* nonzero: SetWindowPosition stores zeros */
inline int32_t &CameraMode() { return GAME_VAR(int32_t, 0x18C386E8); }         /* the camera mode (1: the height is half the width) */
inline int32_t &CameraViewWidth() { return GAME_VAR(int32_t, 0x18C39000); }    /* the camera window's size (its triangle width) */
inline int32_t &CameraViewHeight() { return GAME_VAR(int32_t, 0x18C39004); }
inline int32_t &ScrollX() { return GAME_VAR(int32_t, 0x18C39014); }            /* scroll: quotient and fraction, per axis */
inline int32_t &ScrollY() { return GAME_VAR(int32_t, 0x18C39018); }
inline int32_t &ScrollFracX() { return GAME_VAR(int32_t, 0x18C3901C); }
inline int32_t &ScrollFracY() { return GAME_VAR(int32_t, 0x18C39020); }
inline int32_t &CameraScrollX() { return GAME_VAR(int32_t, 0x18C39030); }     /* camera scroll: quotient and fraction, per axis */
inline int32_t &CameraScrollY() { return GAME_VAR(int32_t, 0x18C39034); }
inline int32_t &CameraScrollFracX() { return GAME_VAR(int32_t, 0x18C39038); }
inline int32_t &CameraScrollFracY() { return GAME_VAR(int32_t, 0x18C3903C); }
inline uint8_t &ScrollDirty() { return GAME_VAR(uint8_t, 0x18C3906E); }       /* set by SetScrollOffsets */
inline uint8_t &CameraScrollDirty() { return GAME_VAR(uint8_t, 0x18C3906F); } /* set by SetCameraViewPosition */
inline uint8_t &ViewChangedFlag() { return GAME_VAR(uint8_t, 0x18C3906A); }   /* set by the mode and size setters */
inline uint8_t &WorldChangedFlag() { return GAME_VAR(uint8_t, 0x18C3906C); }  /* set by the world position updates */
inline int32_t &RowMin() { return GAME_VAR(int32_t, 0x18C39080); }            /* the row range of the delta draw */
inline int32_t &RowMax() { return GAME_VAR(int32_t, 0x18C39084); }
inline float &TriangleScale() { return GAME_VAR(float, 0x18C39060); }         /* float(view width) * 0x18C33458 */
inline float &CameraTriangleScale() { return GAME_VAR(float, 0x18C39064); }   /* float(camera size) * 0x18C33458 */
inline float &ViewWidthFloat() { return GAME_VAR(float, 0x18C3A508); }        /* float(view size) */
inline float &CameraWidthFloat() { return GAME_VAR(float, 0x18C3A50C); }      /* float(camera size) */
inline int32_t &TriangleTwentyFourth() { return GAME_VAR(int32_t, 0x18C3A028); }     /* view width / 24 */
inline int32_t &CameraTriangleTwentyFourth() { return GAME_VAR(int32_t, 0x18C3A02C); } /* camera size / 24 */
inline uint32_t &RenderMask() { return GAME_VAR(uint32_t, 0x18C3A030); }     /* 0xFFFF0000 */
inline uint32_t &TriangleScaleCopy() { return GAME_VAR(uint32_t, 0x18C407A0); } /* the scale bits, copied to the device */
inline uint32_t &CachePage() { return GAME_VAR(uint32_t, 0x18C3907C); }      /* ShowCachePage's page */
inline uint8_t &CachePageBit0() { return GAME_VAR(uint8_t, 0x18C39090); }    /* ShowCachePage's flags, bit 0 */
inline uint8_t &CachePageBit1() { return GAME_VAR(uint8_t, 0x18C39091); }    /* ShowCachePage's flags, bit 1 */
inline uint8_t &CameraWindowFlag() { return GAME_VAR(uint8_t, 0x18C39093); } /* EnableCameraWindow's first argument (low byte) */
inline int32_t &CameraWindowX() { return GAME_VAR(int32_t, 0x18C39040); }    /* the camera window origin: base + argument */
inline int32_t &CameraWindowY() { return GAME_VAR(int32_t, 0x18C39044); }
inline int32_t &CameraBaseX() { return GAME_VAR(int32_t, 0x18C40C18); }      /* read by the getter 0x18C08BE0 (mov eax, [..]; ret) */
inline int32_t &CameraBaseY() { return GAME_VAR(int32_t, 0x18C40C1C); }      /* read by the getter 0x18C08BF0 */
inline int32_t &CameraMaxWidth() { return GAME_VAR(int32_t, 0x18C333E4); }   /* EnableCameraWindow's bounds (constants) */
inline int32_t &CameraMaxHeight() { return GAME_VAR(int32_t, 0x18C333E8); }
inline float ScaleConstant() { return GAME_VAR(float, 0x18C33458); }         /* the triangle scale constant */
inline uint8_t &RowFlagTable(int32_t row) { return *reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(0x18C76790) + row); }

/* the bits of a float, as the original copies it (a dword move) */
inline uint32_t FloatBits(float value) { return *reinterpret_cast<uint32_t *>(&value); }

/* the device's dword at +0x6FC (not named in GfxDevice.hpp: a reserved word of the device object) */
inline uint32_t &DeviceWord6FC(GfxDevice *dev) { return *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(dev) + 0x6FC); }

/* the scroll split: quotient and fraction of (v << 15) divided by half (the original's idiv and sar edx, 0xF) */
inline int32_t ScrollQuotient(int32_t v, int32_t half)
{ return static_cast<int32_t>(static_cast<uint32_t>(v) << 15) / half; }
inline int32_t ScrollFraction(int32_t v, int32_t half)
{ return (static_cast<int32_t>(static_cast<uint32_t>(v) << 15) % half) >> 15; }

/* the size bounds of SetTriangleSize and SetCameraTriangleSize (signed): 0x20000 <= size <= 0xBE0000 */
inline bool SizeInRange(int32_t size) { return size >= 0x20000 && size <= 0xBE0000; }

} /* namespace */

/* 0x18C050B0: IGfxEngine::SetScrollOffsets (stdcall, ret 0xC, the engine is not used). Sets the scroll quotients and
 * fractions from x and y and the half view sizes; then the two original steps 0x18C119D0 and 0x18C11720. */
void RebuiltGfxEngine::SetScrollOffsets(int32_t x, int32_t y)
{
    const int32_t halfWidth = ViewWidth() / 2;
    const int32_t halfHeight = ViewHeight() / 2;
    ScrollDirty() = 1;
    ScrollX() = ScrollQuotient(x, halfWidth);
    ScrollY() = ScrollQuotient(y, halfHeight);
    ScrollFracX() = ScrollFraction(x, halfWidth);
    ScrollFracY() = ScrollFraction(y, halfHeight);
    SetupStep();
    RefreshStep();
}

/* 0x18C05120: IGfxEngine::SetCameraMode (stdcall, ret 8, the engine is not used). A mode of 0 or more is stored;
 * the view height is the view width, or half of it in mode 1. */
void RebuiltGfxEngine::SetCameraMode(int32_t mode)
{
    if (mode >= 0)
        CameraMode() = mode;
    ViewHeight() = (CameraMode() == 1) ? ViewWidth() / 2 : ViewWidth();
    ViewChangedFlag() = 1;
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
    ViewWidth() = size;
    ViewWidthFloat() = static_cast<float>(size);
    SetCameraMode(-1);
    TriangleScale() = static_cast<float>(ViewWidth()) * ScaleConstant();
    RenderMask() = 0xFFFF0000u;
    LayerFullRedraw() = 1;
    TriangleTwentyFourth() = ViewWidth() / 24;
    SetupStep();
    RefreshStep();
    ResetRenderStep();
    GfxDevice *dev = GfxDevice::Current();
    if (dev != NULL && DeviceWord6FC(dev) != 0)
        TriangleScaleCopy() = FloatBits(TriangleScale());
}

/* 0x18C053F0: IGfxEngine::SetWindowPosition (stdcall, ret 0xC, the engine is not used). The position is stored when
 * the window mode flag (0x18C38FC9) is zero; otherwise both are cleared. */
void RebuiltGfxEngine::SetWindowPosition(int32_t x, int32_t y)
{
    if (WindowModeFlag() == 0) {
        WindowX() = x;
        WindowY() = y;
    } else {
        WindowX() = 0;
        WindowY() = 0;
    }
}

/* 0x18C06C10: IGfxEngine::UpdateWorldPosition(x, y) (stdcall, ret 0xC, the engine is not used). With a cell array and
 * (x, y) inside the map: the cell's byte 0 is the row's maximum, the row range grows, and the world flag is set. The
 * original also runs 0x18C02590 on the cell index, with flag 0, first. */
void RebuiltGfxEngine::UpdateWorldPosition(int32_t x, int32_t y)
{
    if (LayerCells() == 0)
        return;
    if (x < 0 || y < 0)
        return;
    if (x >= LayerMapSize() || y >= LayerMapSize())
        return;
    const int32_t index = y * LayerMapSize() + x;
    CellUpdate(index, 0);
    const uint8_t *cells = reinterpret_cast<const uint8_t *>(LayerCells());
    const uint8_t cell = cells[index * 4];
    if (cell > RowFlagTable(y))
        RowFlagTable(y) = cell;
    if (y < RowMin())
        RowMin() = y;
    if (y > RowMax())
        RowMax() = y;
    WorldChangedFlag() = 1;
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
    CellUpdate(index, 0);
    const int32_t row = index / LayerMapSize();
    const uint8_t *cells = reinterpret_cast<const uint8_t *>(LayerCells());
    const uint8_t cell = cells[index * 4];
    if (cell > RowFlagTable(row))
        RowFlagTable(row) = cell;
    if (row < RowMin())
        RowMin() = row;
    if (row > RowMax())
        RowMax() = row;
    WorldChangedFlag() = 1;
}

/* 0x18C07D90: IGfxEngine::SetCameraViewPosition (stdcall, ret 0xC, the engine is not used). The camera's scroll
 * quotients and fractions, from x and y and the half camera sizes. */
void RebuiltGfxEngine::SetCameraViewPosition(int32_t x, int32_t y)
{
    const int32_t halfWidth = CameraViewWidth() / 2;
    const int32_t halfHeight = CameraViewHeight() / 2;
    CameraScrollDirty() = 1;
    CameraScrollX() = ScrollQuotient(x, halfWidth);
    CameraScrollY() = ScrollQuotient(y, halfHeight);
    CameraScrollFracX() = ScrollFraction(x, halfWidth);
    CameraScrollFracY() = ScrollFraction(y, halfHeight);
}

/* 0x18C07E00: IGfxEngine::SetCameraTriangleSize (stdcall, ret 8). this+4 holds the camera size (the field the
 * constructor sets to -1). An unchanged or out-of-range size is ignored. The camera height is the size, or half of it
 * in mode 1; the scale floats and the twenty-fourth are set; then the original 0x18C06D70 fills its table. */
void RebuiltGfxEngine::SetCameraTriangleSize(int32_t size)
{
    if (unk04 == size)
        return;
    if (!SizeInRange(size))
        return;
    unk04 = size;
    CameraWidthFloat() = static_cast<float>(size);
    CameraViewWidth() = size;
    CameraViewHeight() = (CameraMode() == 1) ? size / 2 : size;
    ViewChangedFlag() = 1;
    CameraTriangleScale() = static_cast<float>(size) * ScaleConstant();
    RenderMask() = 0xFFFF0000u;
    CameraTriangleTwentyFourth() = size / 24;
    FillCameraTable();
}

/* 0x18C07D10: IGfxEngine::EnableCameraWindow (stdcall, ret 0x18, the engine is not used). Returns false when x or y is
 * negative or the width or height is at or above its bound. Otherwise the window origin is the base (getters
 * 0x18C08BE0 and 0x18C08BF0, which only return globals) plus x and y, the size is stored, and the flag byte is the low
 * byte of the first argument. The view-changed flag is set. */
bool RebuiltGfxEngine::EnableCameraWindow(uint8_t flag, int32_t x, int32_t y, int32_t width, int32_t height)
{
    if (x < 0 || y < 0)
        return false;
    if (width >= CameraMaxWidth() || height >= CameraMaxHeight())
        return false;
    CameraWindowX() = CameraBaseX() + x;
    CameraWindowY() = CameraBaseY() + y;
    camera::CameraHeight() = height;
    camera::CameraWidth() = width;
    CameraWindowFlag() = flag;
    ViewChangedFlag() = 1;
    return true;
}

/* 0x18C07BB0: IGfxEngine::ShowCachePage (stdcall, ret 0xC, the engine is not used). Stores the page, and bit 0 and bit 1
 * of the flags as two bytes (set when the bit is set). */
void RebuiltGfxEngine::ShowCachePage(uint32_t page, uint8_t flags)
{
    CachePage() = page;
    CachePageBit0() = (flags & 1) != 0 ? 1 : 0;
    CachePageBit1() = (flags & 2) != 0 ? 1 : 0;
}

/* 0x18C07A40: IGfxEngine::CanChangeGround (stdcall, ret 0x10, the engine is not used). False without a cell array;
 * otherwise the result of the original check 0x18C02070 with x, y, the cell index y * map size + x, and value. */
bool RebuiltGfxEngine::CanChangeGround(int32_t x, int32_t y, int32_t value)
{
    if (LayerCells() == 0)
        return false;
    const int32_t index = y * LayerMapSize() + x;
    return GroundCheck(x, y, index, value);
}

/* 0x18C06DC0: IGfxEngine::DrawRectangle (stdcall, ret 0xC, the engine is not used). Stores the rectangle pointer and
 * the 16-bit colour in the draw globals. */
void RebuiltGfxEngine::DrawRectangle(RECT *rect, uint16_t color)
{
    GAME_VAR(RECT *, 0x18C3905C) = rect;
    GAME_VAR(uint16_t, 0x18C39068) = color;
}

} /* namespace engine::gfxengine */
