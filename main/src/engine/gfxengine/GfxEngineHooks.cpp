/*
 * GfxEngineHooks.cpp - installs the rebuilt functions of GfxEngine.dll at their original entry points.
 *
 * Each hook writes "E9 rel32" (a jmp to the rebuilt function) over the first 5 bytes of the original. The installer
 * first checks the image base (0x18C00000: the rebuild uses absolute addresses) and the 5 expected bytes of every
 * entry, and writes nothing if one of them differs. S4REBUILD_SKIP=<tag>,<tag> leaves hooks out by tag (the same
 * switch as for the game's hooks), so a rebuilt function can be compared with the original.
 */
#include <string.h>
#include "engine/DllHooks.hpp"
#include "engine/NoExeMode.hpp"
#include "s4.h"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxDevice_InitHardware.hpp"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/landscape/Draw.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot0.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot1.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot2.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot3.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot4.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot5.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot6.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot0.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot1.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot2.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot3.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot4.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot5.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot6.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareCachedPicture.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareBlit.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawCacheEntry.hpp"
#include "engine/gfxengine/drawobjects/DrawObjects.hpp"
#include "engine/gfxengine/landscape/Grid.hpp"
#include "engine/gfxengine/landscape/VertexBuffer.hpp"
#include "engine/gfxengine/landscape/VertexTemplates.hpp"
#include "engine/gfxengine/camera/CameraDraw.hpp"
#include "engine/gfxengine/DarkLandMap.hpp"
#include "engine/gfxengine/DdBltFx.hpp"
#include "engine/gfxengine/DeviceQueries.hpp"
#include "engine/gfxengine/DisplayModeEnumerator.hpp"
#include "engine/gfxengine/GfxCacheManager.hpp"
#include "engine/gfxengine/GfxCursor.hpp"
#include "engine/gfxengine/GfxDeviceCleanup.hpp"
#include "engine/gfxengine/GfxDeviceLifetime.hpp"
#include "engine/gfxengine/GfxFramePresenter.hpp"
#include "engine/gfxengine/GfxGuiSurfaceTable.hpp"
#include "engine/gfxengine/GfxSurfaceDescPair.hpp"
#include "engine/gfxengine/GfxSurfaceFactory.hpp"
#include "engine/gfxengine/GfxTable40ED8.hpp"
#include "engine/gfxengine/GfxTemporaryText.hpp"
#include "engine/gfxengine/GfxViewState.hpp"
#include "engine/gfxengine/GfxViewport.hpp"
#include "engine/gfxengine/GuiSurfaceClip.hpp"
#include "engine/gfxengine/HardwareProbe.hpp"
#include "engine/gfxengine/HeightLiftTable.hpp"
#include "engine/gfxengine/LandscapeColourRamps.hpp"
#include "engine/gfxengine/landscape/SoftwareTriangle.hpp"
#include "engine/gfxengine/PixelShade.hpp"
#include "engine/gfxengine/LayerGrid.hpp"
#include "engine/gfxengine/MapProjection.hpp"
#include "engine/gfxengine/MiniMap.hpp"
#include "engine/gfxengine/MiniMapRenderer.hpp"
#include "engine/gfxengine/PlayerColor.hpp"
#include "engine/gfxengine/PlayerShadeTable.hpp"
#include "engine/gfxengine/RenderConfigurationCheck.hpp"
#include "engine/gfxengine/RenderDeviceCreation.hpp"
#include "engine/gfxengine/RowMaxHeights.hpp"
#include "engine/gfxengine/ShadeFormat.hpp"
#include "engine/gfxengine/SoftwareRenderInit.hpp"
#include "engine/gfxengine/StaticGuiSurfaces.hpp"
#include "engine/gfxengine/TerrainCells.hpp"
#include "engine/gfxengine/TexturePageLoader.hpp"
#include "engine/gfxengine/delta/DeltaBody.hpp"
#include "engine/gfxengine/GfxSurfaceNonNt4.hpp"
#include "engine/gfxengine/GfxSurface.hpp"
#include "engine/gfxengine/MiniMapPlacement.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"
#include "engine/gfxengine/GfxGlobalSetters.hpp"
#include "engine/gfxengine/GfxRecordTable.hpp"
#include "engine/gfxengine/GfxCursorPlacement.hpp"
#include "engine/gfxengine/GfxEmptyFunction.hpp"
#include "engine/gfxengine/CellRunWalker.hpp"
#include "engine/gfxengine/CellFlagTable.hpp"
#include "engine/gfxengine/landscape/TextureBatch.hpp"
#include "engine/gfxengine/landscape/TileTriple.hpp"
#include "engine/gfxengine/GfxStaticInit.hpp"
#include "engine/gfxengine/GfxImports.hpp"

namespace engine::gfxengine {

namespace {

/* trampolines with the calling convention of the original entry (the rebuilt bodies are plain C++ functions) */
bool CC_STDCALL HookInitEngine(IGfxEngine *self, SGfxRenderConfiguration cfg, bool mmx, int *softwareError, int *hardwareError,
                               int *objectHardwareError)
{
    return RebuiltGfxEngine::From(self)->InitEngine(cfg, mmx, *softwareError, *hardwareError, *objectHardwareError);
}

/* the constructor runs in place: the game allocated the 0x28 bytes (placement new) */
IGfxEngine *CC_THISCALL HookIGfxEngineCtor(IGfxEngine *self)
{
    new (self) RebuiltGfxEngine();
    return self;
}

bool CC_THISCALL HookIsSoftwareRenderingAvailable(IGfxEngine *self)
{
    return RebuiltGfxEngine::From(self)->IsSoftwareRenderingAvailable();
}

bool CC_CDECL HookInitRenderObject(IGfxEngine *self)
{
    return RebuiltGfxEngine::From(self)->InitRenderObject();
}

uint32_t CC_THISCALL HookCreateSoftware(GfxDevice *self, bool fullscreen, void *hwnd)
{
    return self->CreateSoftware(fullscreen, hwnd);
}

bool CC_THISCALL HookInitCommon(GfxDevice *self)
{
    return self->InitCommon();
}

/* IGfxEngine accessors: stdcall (this first), as their exports */
bool CC_STDCALL HookIsGuiMode(IGfxEngine *self) { return RebuiltGfxEngine::From(self)->IsGuiMode(); }
int CC_STDCALL HookGetGfxMode(IGfxEngine *self) { return RebuiltGfxEngine::From(self)->GetGfxMode(); }

/* 0x18C25610: the landscape delta draw, cdecl, two stack arguments (delta/) */
bool CC_CDECL HookDeltaDraw(uint32_t x, uint32_t y) { return delta::DeltaBody::Draw(x, y); }
/* 0x18C230F0: the landscape draw, cdecl, two stack arguments (landscape/Draw.cpp) */
bool CC_CDECL HookLandscapeDraw(uint32_t scrollX, uint32_t scrollY) { return landscape::Draw::Run(scrollX, scrollY); }
int CC_STDCALL HookGetOutputWidth(IGfxEngine *self) { return RebuiltGfxEngine::From(self)->GetOutputWidth(); }
int CC_STDCALL HookGetOutputHeight(IGfxEngine *self) { return RebuiltGfxEngine::From(self)->GetOutputHeight(); }
bool CC_STDCALL HookIsGfxEngineRebuilded(IGfxEngine *self) { return RebuiltGfxEngine::From(self)->IsGfxEngineRebuilded(); }
int CC_STDCALL HookGetCursorShape(IGfxEngine *self) { return RebuiltGfxEngine::From(self)->GetCursorShape(); }
void CC_STDCALL HookEnableIconLayer(IGfxEngine *self, bool on) { RebuiltGfxEngine::From(self)->EnableIconLayer(on); }
void CC_STDCALL HookSetIconCallbacks(IGfxEngine *self, GfxIconSelectProc select, GfxIconGetProc get)
{
    RebuiltGfxEngine::From(self)->SetIconCallbacks(select, get);
}
void CC_STDCALL HookSetReloadCallback(IGfxEngine *self, GfxReloadProc proc)
{
    RebuiltGfxEngine::From(self)->SetReloadCallback(proc);
}
void CC_STDCALL HookSetOwnerIDCallback(IGfxEngine *self, GfxOwnerIdProc proc)
{
    RebuiltGfxEngine::From(self)->SetOwnerIDCallback(proc);
}
void CC_STDCALL HookSetMiniMapColorCallback(IGfxEngine *self, GfxMiniMapColorProc proc)
{
    RebuiltGfxEngine::From(self)->SetMiniMapColorCallback(proc);
}
void CC_STDCALL HookSetWidthOfLeftGuiBorder(IGfxEngine *self, uint32_t width)
{
    RebuiltGfxEngine::From(self)->SetWidthOfLeftGuiBorder(width);
}
void CC_STDCALL HookSetTickCounterAddress(IGfxEngine *self, void *address)
{
    RebuiltGfxEngine::From(self)->SetTickCounterAddress(address);
}
void CC_STDCALL HookForceMiniMapRefresh(IGfxEngine *self)
{
    RebuiltGfxEngine::From(self)->ForceMiniMapRefresh();
}
void CC_STDCALL HookSetIndexWave1(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave1(index, value);
}
void CC_STDCALL HookSetIndexBorderstone(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexBorderstone(index, value);
}
void CC_STDCALL HookSetFoggingUpdateMode(IGfxEngine *self, uint32_t mode)
{
    RebuiltGfxEngine::From(self)->SetFoggingUpdateMode(mode);
}
void CC_STDCALL HookSetFoggingFadingStep(IGfxEngine *self, int32_t step)
{
    RebuiltGfxEngine::From(self)->SetFoggingFadingStep(step);
}
int32_t CC_STDCALL HookGetRenderHeight(IGfxEngine *self, int32_t value)
{
    return RebuiltGfxEngine::From(self)->GetRenderHeight(value);
}
void CC_STDCALL HookSetCursorShape(IGfxEngine *self, bool show, int shape)
{
    RebuiltGfxEngine::From(self)->SetCursorShape(show, shape);
}
void CC_STDCALL HookFixCursor(IGfxEngine *self, bool fix, bool hide)
{
    RebuiltGfxEngine::From(self)->FixCursor(fix, hide);
}
bool CC_STDCALL HookShowFrame(IGfxEngine *self)
{
    return RebuiltGfxEngine::From(self)->ShowFrame();
}
/* 0x18C2E89A: cdecl, four stack arguments (the thunk keeps the binary's convention) */
void CC_CDECL HookLandscapeGridSet(uint32_t mode, int32_t columnsPlusOne, int32_t rowsPlusOne, uint32_t flags)
{
    landscape::Grid::Set(mode, columnsPlusOne, rowsPlusOne, flags);
}
/* 0x18C2C240: the camera window draw, cdecl, two stack arguments (camera/CameraDraw.cpp) */
bool CC_CDECL HookCameraDraw(uint32_t scrollX, uint32_t scrollY) { return camera::CameraDraw::Run(scrollX, scrollY); }
/* 0x18C27780: thiscall with an unused this and one unused stack argument (ret 4) */
void CC_STDCALL HookVertexTemplates(uint32_t arg) { landscape::VertexTemplates::Build(arg); }
/* 0x18C27890: no stack arguments (this is unused) */
void CC_CDECL HookResetTextureSlot() { landscape::VertexTemplates::ResetTextureSlot(); }
/* 0x18C2BA60: thiscall on the device object, whose first dword is the vertex buffer (ret 4) */
bool CC_THISCALL HookVertexBuffer(uint32_t *bufferSlot, int32_t count)
{
    return landscape::VertexBuffer::Allocate(bufferSlot, count);
}
/* 0x18C0DEA0: the hardware init, thiscall on the device object */
bool CC_THISCALL HookInitHardware(GfxDevice *self) { return InitHardware(self); }
bool CC_STDCALL HookIsCursorVisible(IGfxEngine *self) { return RebuiltGfxEngine::From(self)->IsCursorVisible(); }
bool CC_STDCALL HookIsCursorFixed(IGfxEngine *self) { return RebuiltGfxEngine::From(self)->IsCursorFixed(); }
bool CC_STDCALL HookIsHardwareEngine(IGfxEngine *self) { return RebuiltGfxEngine::From(self)->IsHardwareEngine(); }
bool CC_STDCALL HookIsHardwareRenderingPossible(IGfxEngine *self)
{
    return RebuiltGfxEngine::From(self)->IsHardwareRenderingPossible();
}
/* __stdcall in the original (ret 8: the object, then the mode) */
bool CC_STDCALL HookIsResolutionPossible(IGfxEngine *self, engine::ScreenMode::Id mode)
{
    return RebuiltGfxEngine::From(self)->IsResolutionPossible(mode);
}
bool CC_STDCALL HookIsSoftwareRenderingPossible(IGfxEngine *self)
{
    return RebuiltGfxEngine::From(self)->IsSoftwareRenderingPossible();
}

int CC_STDCALL HookGetClosestMapPoint2(IGfxEngine *self, int x, int y)
{
    return RebuiltGfxEngine::From(self)->GetClosestMapPoint(x, y);
}
int CC_STDCALL HookGetClosestMapPoint4(IGfxEngine *self, int x, int y, int *mx, int *my)
{
    return RebuiltGfxEngine::From(self)->GetClosestMapPoint(x, y, *mx, *my);
}
int CC_STDCALL HookGetClosestMapPointOutside(IGfxEngine *self, int x, int y, int *mx, int *my)
{
    return RebuiltGfxEngine::From(self)->GetClosestMapPointOutsideMap(x, y, *mx, *my);
}
int CC_STDCALL HookGetScreenOffsetsXY(int x, int y, int *ox, int *oy)
{
    return RebuiltGfxEngine::GetScreenOffsetsByMapIndices(x, y, *ox, *oy);
}
int CC_STDCALL HookGetScreenOffsetsIndex(int i, int *ox, int *oy)
{
    return RebuiltGfxEngine::GetScreenOffsetsByMapIndices(i, *ox, *oy);
}
uint16_t CC_STDCALL HookConvertRgbToHicol(int r, int g, int b)
{
    return RebuiltGfxEngine::ConvertRgbToHicol(r, g, b);
}
void CC_STDCALL HookConvertMapPosF(IGfxEngine *self, int x, int y, float *ox, float *oy)
{
    RebuiltGfxEngine::From(self)->ConvertMapPositionToWorldScreenOffsets(x, y, *ox, *oy);
}
void CC_STDCALL HookConvertMapPosI(IGfxEngine *self, int x, int y, int *ox, int *oy)
{
    RebuiltGfxEngine::From(self)->ConvertMapPositionToWorldScreenOffsets(x, y, *ox, *oy);
}
void CC_STDCALL HookSetDarkLand(IGfxEngine *self, int x, int y, uint32_t flag)
{
    RebuiltGfxEngine::From(self)->SetDarkLand(x, y, flag);
}
void CC_STDCALL HookSetScrollOffsets(IGfxEngine *, int x, int y)
{
    RebuiltGfxEngine::SetScrollOffsets(x, y);
}
void CC_STDCALL HookSetCameraMode(IGfxEngine *, int mode)
{
    RebuiltGfxEngine::SetCameraMode(mode);
}
void CC_STDCALL HookSetTriangleSize(IGfxEngine *self, int size)
{
    RebuiltGfxEngine::From(self)->SetTriangleSize(size);
}
void CC_STDCALL HookSetWindowPosition(IGfxEngine *, int x, int y)
{
    RebuiltGfxEngine::SetWindowPosition(x, y);
}
void CC_STDCALL HookUpdateWorldPositionXY(IGfxEngine *, int x, int y)
{
    RebuiltGfxEngine::UpdateWorldPosition(x, y);
}
void CC_STDCALL HookUpdateWorldPositionCell(IGfxEngine *, int index)
{
    RebuiltGfxEngine::UpdateWorldPositionByIndex(index);
}
void CC_STDCALL HookSetCameraViewPosition(IGfxEngine *, int x, int y)
{
    RebuiltGfxEngine::SetCameraViewPosition(x, y);
}
void CC_STDCALL HookSetCameraTriangleSize(IGfxEngine *self, int size)
{
    RebuiltGfxEngine::From(self)->SetCameraTriangleSize(size);
}
bool CC_STDCALL HookEnableCameraWindow(IGfxEngine *, uint32_t flag, int x, int y, int w, int h)
{
    return RebuiltGfxEngine::EnableCameraWindow((uint8_t)flag, x, y, w, h);
}
void CC_STDCALL HookShowCachePage(IGfxEngine *, uint32_t page, uint32_t flags)
{
    RebuiltGfxEngine::ShowCachePage(page, (uint8_t)flags);
}
bool CC_STDCALL HookCanChangeGround(IGfxEngine *, int x, int y, int value)
{
    return RebuiltGfxEngine::CanChangeGround(x, y, value);
}
void CC_STDCALL HookDrawRectangle(IGfxEngine *, RECT *rect, uint32_t color)
{
    RebuiltGfxEngine::DrawRectangle(rect, (uint16_t)color);
}
int CC_STDCALL HookGuiSurfaceCreate(IGfxEngine *self, GfxGuiSurfaceDescription *desc)
{
    return RebuiltGfxEngine::From(self)->CreateGuiSurface(desc);
}
int CC_STDCALL HookGuiSurfaceCreateAt(IGfxEngine *self, int surface, GfxGuiSurfaceDescription *desc)
{
    return RebuiltGfxEngine::From(self)->CreateGuiSurface(surface, desc);
}
bool CC_STDCALL HookGuiSurfaceDestroy(IGfxEngine *self, int surface)
{
    return RebuiltGfxEngine::From(self)->DestroyGuiSurface(surface);
}
bool CC_STDCALL HookGuiSurfaceSetVisibility(IGfxEngine *self, int surface, uint32_t visible)
{
    return RebuiltGfxEngine::From(self)->SetVisibilityOfGuiSurface(surface, (uint8_t)visible);
}
bool CC_STDCALL HookGuiSurfaceSetPosition(IGfxEngine *self, int surface, int x, int y)
{
    return RebuiltGfxEngine::From(self)->SetGuiSurfacePosition(surface, x, y);
}
bool CC_STDCALL HookGuiSurfaceGetPosition(IGfxEngine *self, int surface, RECT *rect)
{
    return RebuiltGfxEngine::From(self)->GetGuiSurfacePosition(surface, *rect);
}
uint32_t CC_STDCALL HookBeginWriteToSurface(IGfxEngine *, int index, uint32_t lockArg)
{
    return RebuiltGfxEngine::BeginWriteToSurface(index, lockArg);
}
bool CC_STDCALL HookEndWriteToSurface(IGfxEngine *, int index)
{
    return RebuiltGfxEngine::EndWriteToSurface(index);
}
bool CC_STDCALL HookGetGuiSurfaceDC(IGfxEngine *, int index, HDC *dc)
{
    return RebuiltGfxEngine::GetGuiSurfaceDC(index, dc);
}
bool CC_STDCALL HookReleaseGuiSurfaceDC(IGfxEngine *, int index, HDC dc)
{
    return RebuiltGfxEngine::ReleaseGuiSurfaceDC(index, dc);
}
bool CC_STDCALL HookSolidColorFillGuiSurface(IGfxEngine *, int index, uint32_t r, uint32_t g, uint32_t b)
{
    return RebuiltGfxEngine::SolidColorFillGuiSurface(index, r, g, b);
}
bool CC_STDCALL HookSolidColorFillGuiSurfaceRect(IGfxEngine *, int index, uint32_t r, uint32_t g, uint32_t b, uint32_t l, uint32_t t, uint32_t rt, uint32_t bt)
{
    return RebuiltGfxEngine::SolidColorFillGuiSurfaceRect(index, r, g, b, l, t, rt, bt);
}
bool CC_STDCALL HookBlitFrameToDIB(IGfxEngine *, uint32_t dib)
{
    return RebuiltGfxEngine::BlitFrameToDIB(dib);
}
bool CC_STDCALL HookSetPlayerColor(IGfxEngine *self, int index, const uint32_t *color)
{
    return RebuiltGfxEngine::From(self)->SetPlayerColor(index, color);
}
bool CC_STDCALL HookGetPlayerColor(IGfxEngine *self, int index, uint32_t *color)
{
    return RebuiltGfxEngine::From(self)->GetPlayerColor(index, color);
}
bool CC_STDCALL HookEnableMiniMap(IGfxEngine *self, bool on, int a, int b, HWND wnd)
{
    return RebuiltGfxEngine::From(self)->EnableMiniMap(on, a, b, wnd);
}
bool CC_STDCALL HookPutAccessoryIcon(IGfxEngine *self, int index, void *icon, void *paletteIndex)
{
    return RebuiltGfxEngine::From(self)->PutAccessoryIcon(index, icon, paletteIndex);
}
bool CC_STDCALL HookSetTemporaryText(IGfxEngine *self, const char *text, int x, int y, int fontHeight, int fontWidth, uint32_t color)
{
    return RebuiltGfxEngine::From(self)->SetTemporaryText(text, x, y, fontHeight, fontWidth, color);
}
void CC_STDCALL HookRenderCursor(IGfxEngine *self)
{
    RebuiltGfxEngine::From(self)->RenderCursor();
}
bool CC_STDCALL HookPutLandscapeObject(IGfxEngine *self, uint32_t id, uint32_t b, uint32_t c)
{
    return RebuiltGfxEngine::From(self)->PutLandscapeObject(id, b, c);
}
void CC_STDCALL HookSetIndexWave2(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave2(index, value);
}
void CC_STDCALL HookSetIndexWave3(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave3(index, value);
}
void CC_STDCALL HookSetIndexWave4(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave4(index, value);
}
void CC_STDCALL HookSetIndexWave5(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave5(index, value);
}
void CC_STDCALL HookSetIndexWave6(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave6(index, value);
}
void CC_STDCALL HookSetIndexWave7(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave7(index, value);
}
void CC_STDCALL HookSetIndexWave8(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave8(index, value);
}
void CC_STDCALL HookSetIndexWave9(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave9(index, value);
}
void CC_STDCALL HookSetIndexWave10(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave10(index, value);
}
void CC_STDCALL HookSetIndexWave11(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave11(index, value);
}
void CC_STDCALL HookSetIndexWave12(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave12(index, value);
}
void CC_STDCALL HookSetIndexWave13(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave13(index, value);
}
void CC_STDCALL HookSetIndexWave14(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave14(index, value);
}
void CC_STDCALL HookSetIndexWave15(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave15(index, value);
}
void CC_STDCALL HookSetIndexWave16(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave16(index, value);
}
void CC_STDCALL HookSetIndexWave17(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave17(index, value);
}
void CC_STDCALL HookSetIndexWave18(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave18(index, value);
}
void CC_STDCALL HookSetFoggingRange(IGfxEngine *self, int32_t lo, int32_t hi)
{
    RebuiltGfxEngine::From(self)->SetFoggingRange(lo, hi);
}
void CC_STDCALL HookSetGfxObject(IGfxEngine *self, const uint32_t *info)
{
    RebuiltGfxEngine::From(self)->SetGfxObject(info);
}
void CC_STDCALL HookSetEffectSystemInterfacePtr(IGfxEngine *self, void *ptr)
{
    RebuiltGfxEngine::From(self)->SetEffectSystemInterfacePtr(ptr);
}
uint8_t CC_STDCALL HookUse4444Palettes(IGfxEngine *self)
{
    return RebuiltGfxEngine::From(self)->Use4444Palettes();
}
bool CC_STDCALL HookIsInitialized(IGfxEngine *self)
{
    return RebuiltGfxEngine::From(self)->IsInitialized();
}
float CC_STDCALL HookGetCurrentZoomFactor(IGfxEngine *self)
{
    return RebuiltGfxEngine::From(self)->GetCurrentZoomFactor();
}
unsigned CC_STDCALL HookGetGfxInterfaceVersion()
{
    return RebuiltGfxEngine::InterfaceVersion();
}
uint16_t * CC_STDCALL HookBeginWriteToVideoSurface(IGfxEngine *self, unsigned *pitch)
{
    return RebuiltGfxEngine::From(self)->BeginWriteToVideoSurface(pitch);
}
bool CC_STDCALL HookEndWriteToVideoSurface(IGfxEngine *self)
{
    return RebuiltGfxEngine::From(self)->EndWriteToVideoSurface();
}
void CC_STDCALL HookSetObjectLayerAccess(IGfxEngine *self, GfxObjectInfoProc proc, uint16_t *objects, uint16_t *layer2)
{
    RebuiltGfxEngine::From(self)->SetObjectLayerAccess(proc, objects, layer2);
}
void CC_STDCALL HookSetGfxLayerAccess(IGfxEngine *self, int32_t mapSize, void *landscape)
{
    RebuiltGfxEngine::From(self)->SetGfxLayerAccess(mapSize, landscape);
}
bool CC_STDCALL HookRebuildRenderEnvironment(IGfxEngine *self, SGfxRenderConfiguration cfg)
{
    return RebuiltGfxEngine::From(self)->RebuildRenderEnvironment(cfg);
}
bool CC_STDCALL HookEnableVideoMode(IGfxEngine *self, uint32_t on)
{
    return RebuiltGfxEngine::From(self)->EnableVideoMode((uint8_t)on);
}
bool CC_THISCALL HookIsHardwareRenderingAvailable(IGfxEngine *self)
{
    return RebuiltGfxEngine::From(self)->IsHardwareRenderingAvailable();
}
bool CC_STDCALL HookRenderFrame(IGfxEngine *self, uint32_t forceRedraw, uint32_t landscapeChanged)
{
    return RebuiltGfxEngine::From(self)->RenderFrame((uint8_t)forceRedraw, (uint8_t)landscapeChanged);
}

struct GfxHook {
    uintptr_t addr;         /* original entry (GfxEngine.dll, image base 0x18C00000) */
    uint8_t expect[5];      /* the first 5 bytes of the original, checked before anything is written */
    void *replacement;      /* the rebuilt function */
    const char *tag;        /* the S4REBUILD_SKIP name */
};

/* thiscall wrappers of ports that are static or ordinary member functions */
void CC_THISCALL HookDeviceCleanupRelease(engine::gfxengine::GfxDevice *device)
{
    engine::gfxengine::GfxDeviceCleanup::Release(device);
}
engine::gfxengine::DdBltFx *CC_THISCALL HookDdBltFxConstruct(engine::gfxengine::DdBltFx *self) { return self->Construct(); }
uint32_t CC_THISCALL HookDdBltFxSetFillColor(engine::gfxengine::DdBltFx *self, int32_t red, int32_t green, int32_t blue,
                                             uint32_t is555)
{
    return self->SetFillColor(red, green, blue, (uint8_t)is555);
}
void CC_THISCALL HookPlayerShadeSetColor(engine::gfxengine::PlayerShadeTable *self, int32_t player,
                                         engine::gfxengine::PlayerColor color, engine::gfxengine::ShadeFormat format)
{
    self->SetColor(player, color, format);
}
engine::gfxengine::ShadeFormat CC_THISCALL HookShadeFormatOf(const engine::gfxengine::GfxDevice *device)
{
    return engine::gfxengine::DeviceQueries::ShadeFormatOf(device);
}
bool CC_THISCALL HookSoftwareRenderInit(engine::gfxengine::GfxDevice *device)
{
    return engine::gfxengine::SoftwareRenderInit::Run(device);
}

/* 0x18C15C70: thiscall on the colour object, three stack arguments (ret 0xC) */
uint32_t CC_THISCALL HookLandscapeColourLookup(engine::gfxengine::LandscapeColourRamps *self, uint32_t flag,
                                               uint32_t lowBits, uint32_t nextBits)
{
    return self->Lookup(flag, lowBits, nextBits);
}
/* 0x18C2E810: cdecl, one stack argument (the format) */
void CC_CDECL HookSetColourConstants(uint32_t format) { engine::gfxengine::landscape::SoftwareTriangle::SetColourConstants(format); }
/* 0x18C2E88A: cdecl, two stack arguments (the source palette and the destination) */
void CC_CDECL HookWidenPalette(const uint8_t *rgb, uint16_t *dst) { engine::gfxengine::TexturePageLoader::WidenPalette(rgb, dst); }
/* 0x18C22F30: cdecl, two stack arguments (the pointer to the source pointer, the factor); no result */
void CC_CDECL HookPixelShade(uint16_t **source, int32_t factor) { engine::gfxengine::PixelShade::Scale(source, factor); }
/* 0x18C0FB50: cdecl, four stack arguments, the result in al (1 or 0) */
bool CC_CDECL HookLoadTextureSet(uint8_t hardware, uint8_t highTextureQuality, uint8_t mode555, int32_t count)
{
    return engine::gfxengine::TexturePageLoader::LoadTextureSet(hardware, highTextureQuality, mode555, count);
}

const GfxHook kGfxHooks[] = {
    {0x18C04F80, {0x56, 0x8B, 0xF1, 0x83, 0xC8}, (void *)HookIGfxEngineCtor, "EngineCtor"},
    {0x18C05220, {0x8A, 0x44, 0x24, 0x30, 0x53}, (void *)HookInitEngine, "InitEngine"},
    {0x18C078B0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)HookIsSoftwareRenderingAvailable, "SoftwareProbe"},
    {0x18C01950, {0xA1, 0x58, 0x09, 0xC4, 0x18}, (void *)HookCreateSoftware, "CreateSoftware"},
    {0x18C0F5F0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)HookInitRenderObject, "InitRenderObject"},
    {0x18C01000, {0x8B, 0x44, 0x24, 0x04, 0x81}, (void *)engine::gfxengine::S4R_HardwareProbe_Run, "HardwareProbe::Run"},
    {0x18C0D140, {0x83, 0xEC, 0x10, 0x53, 0x8B}, (void *)engine::gfxengine::S4R_GfxDevice_CreateRenderDevice, "GfxDevice::CreateRenderDevice"},
    {0x18C0C5C0, {0x83, 0xEC, 0x10, 0x53, 0x55}, (void *)HookInitCommon, "InitCommon"},
    {0x18C05DF0, {0xA0, 0xCA, 0x8F, 0xC3, 0x18}, (void *)HookIsGuiMode, "IsGuiMode"},
    {0x18C05E00, {0xA1, 0x24, 0x90, 0xC3, 0x18}, (void *)HookGetGfxMode, "GetGfxMode"},
    {0x18C05E10, {0xA1, 0xD8, 0x8F, 0xC3, 0x18}, (void *)HookGetOutputWidth, "GetOutputWidth"},
    {0x18C05E20, {0xA1, 0xDC, 0x8F, 0xC3, 0x18}, (void *)HookGetOutputHeight, "GetOutputHeight"},
    {0x18C06B30, {0x8B, 0x0D, 0xF4, 0x64, 0xC6}, (void *)HookIsGfxEngineRebuilded, "IsGfxEngineRebuilded"},
    {0x18C230F0, {0x81, 0xEC, 0xF0, 0x00, 0x00}, (void *)HookLandscapeDraw, "LandscapeDraw"},
    {0x18C0FA30, {0xA1, 0xAC, 0x8F, 0xC3, 0x18}, (void *)HookGetCursorShape, "GetCursorShape"},
    {0x18C06D20, {0x8A, 0x44, 0x24, 0x08, 0xA2}, (void *)HookEnableIconLayer, "EnableIconLayer"},
    {0x18C0FA50, {0xA0, 0xA8, 0x8F, 0xC3, 0x18}, (void *)HookIsCursorVisible, "IsCursorVisible"},
    {0x18C0FB40, {0xA0, 0xB0, 0x65, 0xC6, 0x18}, (void *)HookIsCursorFixed, "IsCursorFixed"},
    {0x18C05CA0, {0x8B, 0x44, 0x24, 0x04, 0x8A}, (void *)HookIsHardwareEngine, "IsHardwareEngine"},
    {0x18C02010, {0x8B, 0x44, 0x24, 0x04, 0x8A}, (void *)HookIsHardwareRenderingPossible, "IsHardwareRenderingPossible"},
    {0x18C02020, {0x8B, 0x44, 0x24, 0x04, 0x8A}, (void *)HookIsSoftwareRenderingPossible, "IsSoftwareRenderingPossible"},
    {0x18C06D00, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)HookSetIconCallbacks, "SetIconCallbacks"},
    {0x18C06E10, {0x8B, 0x44, 0x24, 0x08, 0xA3}, (void *)HookSetReloadCallback, "SetReloadCallback"},
    {0x18C06E20, {0x8B, 0x44, 0x24, 0x08, 0xA3}, (void *)HookSetOwnerIDCallback, "SetOwnerIDCallback"},
    {0x18C06B50, {0x8B, 0x44, 0x24, 0x08, 0xA3}, (void *)HookSetMiniMapColorCallback, "SetMiniMapColorCallback"},
    {0x18C06DB0, {0x8B, 0x44, 0x24, 0x08, 0xA3}, (void *)HookSetWidthOfLeftGuiBorder, "SetWidthOfLeftGuiBorder"},
    {0x18C06E30, {0x8B, 0x44, 0x24, 0x08, 0xA3}, (void *)HookSetTickCounterAddress, "SetTickCounterAddress"},
    {0x18C06C00, {0xC6, 0x05, 0x78, 0x90, 0xC3}, (void *)HookForceMiniMapRefresh, "ForceMiniMapRefresh"},
    {0x18C06E40, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave1, "SetIndexWave1"},
    {0x18C07080, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexBorderstone, "SetIndexBorderstone"},
    {0x18C07CA0, {0x8B, 0x44, 0x24, 0x08, 0xC7}, (void *)HookSetFoggingUpdateMode, "SetFoggingUpdateMode"},
    {0x18C07C40, {0x8B, 0x4C, 0x24, 0x08, 0xA1}, (void *)HookSetFoggingFadingStep, "SetFoggingFadingStep"},
    {0x18C07E90, {0x83, 0xEC, 0x08, 0xDB, 0x44}, (void *)HookGetRenderHeight, "GetRenderHeight"},
    {0x18C0F9A0, {0x56, 0x8B, 0x74, 0x24, 0x10}, (void *)HookSetCursorShape, "SetCursorShape"},
    {0x18C0FA60, {0xA1, 0xF4, 0x64, 0xC6, 0x18}, (void *)HookFixCursor, "FixCursor"},
    {0x18C0F850, {0xA1, 0xD4, 0x8F, 0xC3, 0x18}, (void *)HookShowFrame, "ShowFrame"},
    {0x18C2E89A, {0x60, 0x8B, 0x44, 0x24, 0x24}, (void *)HookLandscapeGridSet, "LandscapeGridSet"},
    {0x18C2C240, {0x81, 0xEC, 0xF0, 0x00, 0x00}, (void *)HookCameraDraw, "CameraDraw"},
    {0x18C27780, {0x83, 0xEC, 0x78, 0xA0, 0xCC}, (void *)HookVertexTemplates, "VertexTemplates"},
    {0x18C27890, {0xA1, 0x04, 0x08, 0xCA, 0x18}, (void *)HookResetTextureSlot, "ResetTextureSlot"},
    {0x18C2BA60, {0x53, 0x56, 0x8B, 0xF1, 0x33}, (void *)HookVertexBuffer, "VertexBuffer"},
    {0x18C0DEA0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)HookInitHardware, "HardwareInit"},
    {0x18C25610, {0xA1, 0x80, 0x90, 0xC3, 0x18}, (void *)HookDeltaDraw, "DeltaDraw"},
    {0x18C05E30, {0x8B, 0x54, 0x24, 0x0C, 0x8D}, (void *)HookGetClosestMapPoint2, "GetClosestMapPoint(2)"},
    {0x18C05E60, {0x8B, 0x44, 0x24, 0x14, 0x8B}, (void *)HookGetClosestMapPoint4, "GetClosestMapPoint(4)"},
    {0x18C05E90, {0x8B, 0x44, 0x24, 0x14, 0x8B}, (void *)HookGetClosestMapPointOutside, "GetClosestMapPointOutsideMap"},
    {0x18C06910, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)HookGetScreenOffsetsXY, "GetScreenOffsetsByMapIndices(xy)"},
    {0x18C06980, {0x8B, 0x0D, 0x08, 0x90, 0xC3}, (void *)HookGetScreenOffsetsIndex, "GetScreenOffsetsByMapIndices(index)"},
    {0x18C06B60, {0xDB, 0x44, 0x24, 0x04, 0xA1}, (void *)HookConvertRgbToHicol, "ConvertRgbToHicol"},
    {0x18C07A80, {0x83, 0xEC, 0x08, 0x8B, 0x4C}, (void *)HookConvertMapPosF, "ConvertMapPosition(float)"},
    {0x18C07B20, {0x8B, 0x44, 0x24, 0x0C, 0x56}, (void *)HookConvertMapPosI, "ConvertMapPosition(int)"},
    {0x18C07BE0, {0xA1, 0x0C, 0x90, 0xC3, 0x18}, (void *)HookSetDarkLand, "SetDarkLand"},
    {0x18C050B0, {0xA1, 0xF8, 0x8F, 0xC3, 0x18}, (void *)HookSetScrollOffsets, "SetScrollOffsets"},
    {0x18C05120, {0x8B, 0x44, 0x24, 0x08, 0x85}, (void *)HookSetCameraMode, "SetCameraMode"},
    {0x18C05160, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)HookSetTriangleSize, "SetTriangleSize"},
    {0x18C053F0, {0x8A, 0x0D, 0xC9, 0x8F, 0xC3}, (void *)HookSetWindowPosition, "SetWindowPosition"},
    {0x18C06C10, {0xA1, 0x0C, 0x90, 0xC3, 0x18}, (void *)HookUpdateWorldPositionXY, "UpdateWorldPositionXY"},
    {0x18C06C90, {0xA1, 0x0C, 0x90, 0xC3, 0x18}, (void *)HookUpdateWorldPositionCell, "UpdateWorldPositionCell"},
    {0x18C07D90, {0xA1, 0x00, 0x90, 0xC3, 0x18}, (void *)HookSetCameraViewPosition, "SetCameraViewPosition"},
    {0x18C07E00, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)HookSetCameraTriangleSize, "SetCameraTriangleSize"},
    {0x18C07D10, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)HookEnableCameraWindow, "EnableCameraWindow"},
    {0x18C07BB0, {0x8B, 0x44, 0x24, 0x08, 0xA3}, (void *)HookShowCachePage, "ShowCachePage"},
    {0x18C07A40, {0xA1, 0x0C, 0x90, 0xC3, 0x18}, (void *)HookCanChangeGround, "CanChangeGround"},
    {0x18C06DC0, {0x8B, 0x44, 0x24, 0x08, 0x66}, (void *)HookDrawRectangle, "DrawRectangle"},
    {0x18C07EE0, {0xA1, 0xF4, 0x64, 0xC6, 0x18}, (void *)HookGuiSurfaceCreate, "GuiSurfaceCreate"},
    {0x18C080B0, {0xA1, 0xF4, 0x64, 0xC6, 0x18}, (void *)HookGuiSurfaceCreateAt, "GuiSurfaceCreateAt"},
    {0x18C08270, {0xA1, 0xF4, 0x64, 0xC6, 0x18}, (void *)HookGuiSurfaceDestroy, "GuiSurfaceDestroy"},
    {0x18C08430, {0x8B, 0x0D, 0xF4, 0x64, 0xC6}, (void *)HookGuiSurfaceSetVisibility, "GuiSurfaceSetVisibility"},
    {0x18C08470, {0xA1, 0xF4, 0x64, 0xC6, 0x18}, (void *)HookGuiSurfaceSetPosition, "GuiSurfaceSetPosition"},
    {0x18C08500, {0x8B, 0x0D, 0xF4, 0x64, 0xC6}, (void *)HookGuiSurfaceGetPosition, "GuiSurfaceGetPosition"},
    {0x18C082F0, {0xA1, 0xF4, 0x64, 0xC6, 0x18}, (void *)HookBeginWriteToSurface, "BeginWriteToSurface"},
    {0x18C083F0, {0xA1, 0xF4, 0x64, 0xC6, 0x18}, (void *)HookEndWriteToSurface, "EndWriteToSurface"},
    {0x18C087E0, {0xA1, 0xF4, 0x64, 0xC6, 0x18}, (void *)HookGetGuiSurfaceDC, "GetGuiSurfaceDC"},
    {0x18C088D0, {0xA1, 0xF4, 0x64, 0xC6, 0x18}, (void *)HookReleaseGuiSurfaceDC, "ReleaseGuiSurfaceDC"},
    {0x18C10720, {0xA1, 0xF4, 0x64, 0xC6, 0x18}, (void *)HookSolidColorFillGuiSurface, "SolidFillGuiSurface"},
    {0x18C10800, {0xA1, 0xF4, 0x64, 0xC6, 0x18}, (void *)HookSolidColorFillGuiSurfaceRect, "SolidFillGuiSurfaceRect"},
    {0x18C05DB0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)HookBlitFrameToDIB, "BlitFrameToDIB"},
    {0x18C069F0, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)HookSetPlayerColor, "SetPlayerColor"},
    {0x18C06A60, {0x8B, 0x44, 0x24, 0x08, 0x83}, (void *)HookGetPlayerColor, "GetPlayerColor"},
    {0x18C06AA0, {0x8A, 0x44, 0x24, 0x08, 0x8B}, (void *)HookEnableMiniMap, "EnableMiniMap"},
    {0x18C06DE0, {0x8B, 0x44, 0x24, 0x08, 0x85}, (void *)HookPutAccessoryIcon, "PutAccessoryIcon"},
    {0x18C07540, {0x8B, 0x54, 0x24, 0x08, 0x57}, (void *)HookSetTemporaryText, "SetTemporaryText"},
    {0x18C05C40, {0x56, 0x8B, 0x35, 0xF4, 0x64}, (void *)HookRenderCursor, "RenderCursor"},
    {0x18C070A0, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)HookPutLandscapeObject, "PutLandscapeObject"},
    {0x18C06E60, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave2, "SetIndexWave2"},
    {0x18C06E80, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave3, "SetIndexWave3"},
    {0x18C06EA0, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave4, "SetIndexWave4"},
    {0x18C06EC0, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave5, "SetIndexWave5"},
    {0x18C06EE0, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave6, "SetIndexWave6"},
    {0x18C06F00, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave7, "SetIndexWave7"},
    {0x18C06F20, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave8, "SetIndexWave8"},
    {0x18C06F40, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave9, "SetIndexWave9"},
    {0x18C06F60, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave10, "SetIndexWave10"},
    {0x18C06F80, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave11, "SetIndexWave11"},
    {0x18C06FA0, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave12, "SetIndexWave12"},
    {0x18C06FC0, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave13, "SetIndexWave13"},
    {0x18C06FE0, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave14, "SetIndexWave14"},
    {0x18C07000, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave15, "SetIndexWave15"},
    {0x18C07020, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave16, "SetIndexWave16"},
    {0x18C07040, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave17, "SetIndexWave17"},
    {0x18C07060, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave18, "SetIndexWave18"},
    {0x18C07CC0, {0x8B, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetFoggingRange, "SetFoggingRange"},
    {0x18C076E0, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)HookSetGfxObject, "SetGfxObject"},
    {0x18C22F20, {0x8B, 0x44, 0x24, 0x08, 0xA3}, (void *)HookSetEffectSystemInterfacePtr, "SetEffectSystemInterfacePtr"},
    {0x18C07B90, {0xA0, 0xCC, 0x8F, 0xC3, 0x18}, (void *)HookUse4444Palettes, "Use4444Palettes"},
    {0x18C05DD0, {0xF6, 0x05, 0xCC, 0x8F, 0xC3}, (void *)HookIsInitialized, "IsInitialized"},
    {0x18C07710, {0xD9, 0x05, 0x60, 0x90, 0xC3}, (void *)HookGetCurrentZoomFactor, "GetCurrentZoomFactor"},
    {0x18C05210, {0xB8, 0xE5, 0x00, 0x00, 0x00}, (void *)HookGetGfxInterfaceVersion, "GetGfxInterfaceVersion"},
    {0x18C07500, {0x8B, 0x44, 0x24, 0x04, 0x8A}, (void *)HookBeginWriteToVideoSurface, "BeginWriteToVideoSurface"},
    {0x18C07520, {0x8B, 0x44, 0x24, 0x04, 0x8A}, (void *)HookEndWriteToVideoSurface, "EndWriteToVideoSurface"},
    {0x18C05090, {0x8B, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetObjectLayerAccess, "SetObjectLayerAccess"},
    {0x18C05020, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)HookSetGfxLayerAccess, "SetGfxLayerAccess"},
    {0x18C05CD0, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)HookRebuildRenderEnvironment, "RebuildRenderEnvironment"},
    {0x18C07380, {0xA1, 0xF4, 0x64, 0xC6, 0x18}, (void *)HookEnableVideoMode, "EnableVideoMode"},
    {0x18C07720, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)HookIsHardwareRenderingAvailable, "IsHardwareRenderingAvailable"},
    {0x18C055C0, {0xA1, 0xD4, 0x8F, 0xC3, 0x18}, (void *)HookRenderFrame, "RenderFrame"},
    {0x18C02070, {0x83, 0xEC, 0x18, 0x53, 0x55}, (void *)&engine::gfxengine::TerrainCells::CanChangeGroundType, "TerrainCells::CanChangeGroundType"},
    {0x18C02590, {0x8B, 0x15, 0xB4, 0xB6, 0xC3}, (void *)&engine::gfxengine::TerrainCells::UpdateShading, "TerrainCells::UpdateShading"},
    {0x18C06D30, {0x83, 0xEC, 0x0C, 0xC7, 0x44}, (void *)&engine::gfxengine::HeightLiftTable::FillMain, "HeightLiftTable::FillMain"},
    {0x18C06D70, {0x83, 0xEC, 0x0C, 0xC7, 0x44}, (void *)&engine::gfxengine::HeightLiftTable::FillCamera, "HeightLiftTable::FillCamera"},
    {0x18C10920, {0xA1, 0x0C, 0x90, 0xC3, 0x18}, (void *)&engine::gfxengine::MiniMapRenderer::RefreshTerrainStep, "MiniMapRenderer::RefreshTerrainStep"},
    {0x18C10C90, {0xA1, 0xDC, 0x37, 0xC7, 0x18}, (void *)&engine::gfxengine::MiniMapRenderer::RefreshObjectsStep, "MiniMapRenderer::RefreshObjectsStep"},
    {0x18C10EC0, {0xA1, 0x0C, 0x90, 0xC3, 0x18}, (void *)&engine::gfxengine::MiniMapRenderer::Redraw, "MiniMapRenderer::Redraw"},
    {0x18C11B10, {0xA1, 0xD4, 0x37, 0xC7, 0x18}, (void *)&engine::gfxengine::MiniMapRenderer::AdvanceScanPhase, "MiniMapRenderer::AdvanceScanPhase"},
    {0x18C11720, {0xA1, 0xF4, 0x64, 0xC6, 0x18}, (void *)&engine::gfxengine::MiniMap::DrawViewFrame, "MiniMap::DrawViewFrame"},
    {0x18C11990, {0xDB, 0x05, 0x08, 0x90, 0xC3}, (void *)&engine::gfxengine::MiniMap::UpdateScale, "MiniMap::UpdateScale"},
    {0x18C119D0, {0x83, 0xEC, 0x08, 0xA1, 0xDC}, (void *)&engine::gfxengine::MiniMap::UpdateViewFrameSize, "MiniMap::UpdateViewFrameSize"},
    {0x18C11A40, {0x83, 0xEC, 0x08, 0xB9, 0xA1}, (void *)&engine::gfxengine::MiniMap::CountCells, "MiniMap::CountCells"},
    {0x18C2C1F0, {0x55, 0x57, 0x8B, 0x7C, 0x24}, (void *)&engine::gfxengine::RowMaxHeights::Build, "RowMaxHeights::Build"},
    {0x18C02050, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)&engine::gfxengine::LayerGrid::Set, "LayerGrid::Set"},
    {0x18C06760, {0x83, 0xEC, 0x08, 0xA1, 0x0C}, (void *)&engine::gfxengine::MapProjection::ScreenOffsetOfCell, "MapProjection::ScreenOffsetOfCell"},
    {0x18C064B0, {0x83, 0xEC, 0x08, 0x55, 0x8B}, (void *)&engine::gfxengine::MapProjection::CellExtent, "MapProjection::CellExtent"},
    {0x18C05EC0, {0xA1, 0x0C, 0x90, 0xC3, 0x18}, (void *)&engine::gfxengine::MapProjection::ClosestMapPoint, "MapProjection::ClosestMapPoint"},
    {0x18C02280, {0xA1, 0xB4, 0xB6, 0xC3, 0x18}, (void *)&engine::gfxengine::DarkLandMap::SetCell, "DarkLandMap::SetCell"},
    {0x18C05420, {0x8A, 0x44, 0x24, 0x04, 0x84}, (void *)&engine::gfxengine::GfxViewState::Swap, "GfxViewState::Swap"},
    {0x18C075D0, {0x51, 0xA0, 0x5C, 0x09, 0xC4}, (void *)&engine::gfxengine::GfxTemporaryText::Draw, "GfxTemporaryText::Draw"},
    {0x18C08560, {0x51, 0x8B, 0x0D, 0xF4, 0x64}, (void *)&engine::gfxengine::GfxGuiSurfaceTable::Draw, "GfxGuiSurfaceTable::Draw"},
    {0x18C0E910, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)&engine::gfxengine::GfxViewport::Set, "GfxViewport::Set"},
    {0x18C08920, {0x8B, 0x4C, 0x24, 0x04, 0x53}, (void *)&engine::gfxengine::GuiSurfaceClip::Clip, "GuiSurfaceClip::Clip"},
    {0x18C0F490, {0x8B, 0x0D, 0xF4, 0x64, 0xC6}, (void *)&engine::gfxengine::DeviceQueries::BlitFrameToDib, "DeviceQueries::BlitFrameToDib"},
    {0x18C0F4E0, {0xA1, 0xF4, 0x64, 0xC6, 0x18}, (void *)&engine::gfxengine::DeviceQueries::IsFlag6F5Set, "DeviceQueries::IsFlag6F5Set"},
    {0x18C0F500, {0xA1, 0xF4, 0x64, 0xC6, 0x18}, (void *)&engine::gfxengine::DeviceQueries::IsFlag6F4Set, "DeviceQueries::IsFlag6F4Set"},
    {0x18C08A40, {0x83, 0xEC, 0x18, 0x53, 0x55}, (void *)&engine::gfxengine::StaticGuiSurfaces::Create, "StaticGuiSurfaces::Create"},
    {0x18C0F350, {0x6A, 0xFF, 0x68, 0x8B, 0x01}, (void *)&engine::gfxengine::RenderDeviceCreation::Run, "RenderDeviceCreation::Run"},
    {0x18C0F780, {0x53, 0x55, 0x8B, 0x2D, 0x00}, (void *)&engine::gfxengine::TexturePageLoader::Run, "TexturePageLoader::Run"},
    {0x18C100A0, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)&engine::gfxengine::DisplayModeEnumerator::OnRenderTargetMode, "DisplayModeEnumerator::OnRenderTargetMode"},
    {0x18C10180, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)&engine::gfxengine::DisplayModeEnumerator::OnDirectDrawMode, "DisplayModeEnumerator::OnDirectDrawMode"},
    {0x18C10520, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)&engine::gfxengine::RenderConfigurationCheck::Run, "RenderConfigurationCheck::Run"},
    {0x18C01E90, {0x56, 0x8B, 0xF1, 0x57, 0x33}, (void *)HookDeviceCleanupRelease, "GfxDeviceCleanup::Release"},
    {0x18C03330, {0x8B, 0xD1, 0x57, 0xB9, 0x19}, (void *)HookDdBltFxConstruct, "DdBltFx::Construct"},
    {0x18C03350, {0xDB, 0x44, 0x24, 0x04, 0x8A}, (void *)HookDdBltFxSetFillColor, "DdBltFx::SetFillColor"},
    {0x18C22D10, {0x83, 0xEC, 0x10, 0x8B, 0x44}, (void *)HookPlayerShadeSetColor, "PlayerShadeTable::SetColor"},
    {0x18C0DE80, {0x8A, 0x81, 0xF5, 0x06, 0x00}, (void *)HookShadeFormatOf, "DeviceQueries::ShadeFormatOf"},
    {0x18C0DD10, {0x53, 0x8B, 0x1D, 0x00, 0x10}, (void *)HookSoftwareRenderInit, "SoftwareRenderInit::Run"},
    {0x18C03490, {0x56, 0x8B, 0xD1, 0x57, 0xB9}, (void *)engine::gfxengine::S4R_GfxSurfaceDescPair_Construct, "GfxSurfaceDescPair::Construct"},
    {0x18C034D0, {0x8B, 0x54, 0x24, 0x08, 0x8B}, (void *)engine::gfxengine::S4R_GfxCacheManager_Construct, "GfxCacheManager::Construct"},
    {0x18C04390, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)engine::gfxengine::S4R_GfxSurfaceFactory_Create, "GfxSurfaceFactory::Create"},
    {0x18C04F00, {0x8B, 0xD1, 0x57, 0xB9, 0xFF}, (void *)engine::gfxengine::S4R_GfxTable40ED8_Clear, "GfxTable40ED8::Clear"},
    {0x18C10340, {0x83, 0xEC, 0x0C, 0x8B, 0x44}, (void *)engine::gfxengine::S4R_GfxCursor_Load, "GfxCursor::Load"},
    {0x18C27D30, {0x83, 0xEC, 0x10, 0xD9, 0x05}, (void *)engine::gfxengine::S4R_LandscapeColourRamps_Fill, "LandscapeColourRamps::Fill"},
    {0x18C0EA50, {0x83, 0xEC, 0x2C, 0xA0, 0xCC}, (void *)engine::gfxengine::S4R_GfxFramePresenter_Present, "GfxFramePresenter::Present"},
    {0x18C0EE50, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)engine::gfxengine::S4R_GfxDeviceLifetime_Construct, "GfxDeviceLifetime::Construct"},
    {0x18C0EF70, {0x51, 0x53, 0x55, 0x8B, 0xE9}, (void *)engine::gfxengine::S4R_GfxDeviceLifetime_Destruct, "GfxDeviceLifetime::Destruct"},
    {0x18C0FC90, {0x81, 0xEC, 0x88, 0x01, 0x00}, (void *)HookIsResolutionPossible, "IsResolutionPossible"},
    /* wave: surface, cache manager and helper functions (haiku agents) */
    {0x18C02030, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)engine::gfxengine::S4R_RebuiltGfxEngine_CopyAssign, "RebuiltGfxEngine::CopyAssign"},
    {0x18C02240, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)engine::gfxengine::S4R_TerrainCells_MayBorder, "TerrainCells::MayBorder"},
    {0x18C02310, {0x51, 0x8B, 0x44, 0x24, 0x10}, (void *)engine::gfxengine::S4R_DarkLandMap_UpdateCell, "DarkLandMap::UpdateCell"},
    {0x18C03310, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)engine::gfxengine::S4R_GfxViewState_SetPair408F4, "GfxViewState::SetPair408F4"},
    {0x18C03410, {0x83, 0xEC, 0x08, 0xDB, 0x44}, (void *)engine::gfxengine::S4R_DdBltFx_SetFillColor4444, "DdBltFx::SetFillColor4444"},
    {0x18C035A0, {0x8A, 0x81, 0x18, 0x08, 0x00}, (void *)engine::gfxengine::S4R_GfxCacheManager_CloseSurface0, "GfxCacheManager::CloseSurface0"},
    {0x18C035B0, {0x83, 0xEC, 0x10, 0x33, 0xC0}, (void *)engine::gfxengine::S4R_GfxCacheManager_BltStrips, "GfxCacheManager::BltStrips"},
    {0x18C03740, {0x8B, 0x81, 0xFC, 0x07, 0x00}, (void *)engine::gfxengine::S4R_GfxCacheManager_AddEntry, "GfxCacheManager::AddEntry"},
    {0x18C03DF0, {0x83, 0xEC, 0x0C, 0x53, 0x55}, (void *)engine::gfxengine::S4R_GfxCacheManager_AddRecord, "GfxCacheManager::AddRecord"},
    {0x18C03D40, {0x33, 0xC0, 0x89, 0x41, 0x14}, (void *)engine::gfxengine::S4R_GfxCacheManager_ClearEntries, "GfxCacheManager::ClearEntries"},
    {0x18C03D60, {0x56, 0x8B, 0xF1, 0x8B, 0x86}, (void *)engine::gfxengine::S4R_GfxCacheManager_CheckSurfaces, "GfxCacheManager::CheckSurfaces"},
    {0x18C041D0, {0x56, 0x8B, 0xF1, 0x8A, 0x86}, (void *)engine::gfxengine::S4R_GfxCacheManager_LockSurface0, "GfxCacheManager::LockSurface0"},
    {0x18C04250, {0x56, 0x8B, 0xF1, 0x8A, 0x86}, (void *)engine::gfxengine::S4R_GfxCacheManager_LockSurface4, "GfxCacheManager::LockSurface4"},
    {0x18C042D0, {0x56, 0x8B, 0xF1, 0x8A, 0x86}, (void *)engine::gfxengine::S4R_GfxCacheManager_UnlockSurface0, "GfxCacheManager::UnlockSurface0"},
    {0x18C04310, {0x83, 0xEC, 0x08, 0xD9, 0x05}, (void *)engine::gfxengine::S4R_GfxCacheManager_UpdateTextureScale, "GfxCacheManager::UpdateTextureScale"},
    {0x18C04330, {0x56, 0x8B, 0xF1, 0x8A, 0x86}, (void *)engine::gfxengine::S4R_GfxCacheManager_UnlockSurface4, "GfxCacheManager::UnlockSurface4"},
    {0x18C04360, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)engine::gfxengine::S4R_GfxCacheManager_FindKey, "GfxCacheManager::FindKey"},
    {0x18C04420, {0x8B, 0xC1, 0x33, 0xC9, 0xC7}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_Construct, "GfxSurfaceNonNt4::Construct"},
    {0x18C04440, {0x8A, 0x41, 0x0C, 0xC3, 0x90}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_GetFlag, "GfxSurfaceNonNt4::GetFlag"},
    {0x18C045F0, {0x8B, 0x41, 0x04, 0x6A, 0x01}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_FlipWait, "GfxSurfaceNonNt4::FlipWait"},
    {0x18C04600, {0x51, 0x53, 0x8B, 0x5C, 0x24}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_Blit, "GfxSurfaceNonNt4::Blit"},
    {0x18C04650, {0x8B, 0x41, 0x04, 0xC3, 0x90}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_GetSurface4, "GfxSurfaceNonNt4::GetSurface4"},
    {0x18C04660, {0x8B, 0x44, 0x24, 0x04, 0xC6}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_SetSurface4, "GfxSurfaceNonNt4::SetSurface4"},
    {0x18C04670, {0x83, 0xEC, 0x14, 0x33, 0xC0}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_GetBackBuffer, "GfxSurfaceNonNt4::GetBackBuffer"},
    {0x18C046B0, {0x8B, 0x41, 0x04, 0x8B, 0x54}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_SetClipper, "GfxSurfaceNonNt4::SetClipper"},
    {0x18C046D0, {0x8B, 0x54, 0x24, 0x08, 0x8B}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_SetColorKey, "GfxSurfaceNonNt4::SetColorKey"},
    {0x18C046F0, {0x83, 0xEC, 0x20, 0x56, 0x8B}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_GetPixelFormat, "GfxSurfaceNonNt4::GetPixelFormat"},
    {0x18C04780, {0x83, 0xEC, 0x20, 0x8B, 0xD1}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_GetBitDepth, "GfxSurfaceNonNt4::GetBitDepth"},
    {0x18C047C0, {0x8B, 0x41, 0x04, 0x68, 0xA8}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_GetSize, "GfxSurfaceNonNt4::GetSize"},
    {0x18C047F0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_ColorFill, "GfxSurfaceNonNt4::ColorFill"},
    {0x18C04850, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_FillRect, "GfxSurfaceNonNt4::FillRect"},
    {0x18C048C0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_GetDC, "GfxSurfaceNonNt4::GetDC"},
    {0x18C048F0, {0x8B, 0x41, 0x04, 0x8B, 0x54}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_ReleaseDC, "GfxSurfaceNonNt4::ReleaseDC"},
    {0x18C04910, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_Lock, "GfxSurfaceNonNt4::Lock"},
    {0x18C04960, {0x8B, 0x41, 0x04, 0x6A, 0x00}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_Unlock, "GfxSurfaceNonNt4::Unlock"},
    {0x18C04970, {0x8B, 0x41, 0x04, 0x50, 0x8B}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_IsLost, "GfxSurfaceNonNt4::IsLost"},
    {0x18C04980, {0x8B, 0x41, 0x04, 0x50, 0x8B}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_Restore, "GfxSurfaceNonNt4::Restore"},
    {0x18C04990, {0x8B, 0x41, 0x04, 0x85, 0xC0}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_Destroy, "GfxSurfaceNonNt4::Destroy"},
    {0x18C049A0, {0x8B, 0xC1, 0x33, 0xC9, 0xC7}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_ConstructNt4, "GfxSurfaceNonNt4::ConstructNt4"},
    {0x18C049C0, {0x8A, 0x41, 0x0C, 0xC3, 0x90}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_GetFlagSecond, "GfxSurfaceNonNt4::GetFlagSecond"},
    {0x18C049D0, {0x8A, 0x44, 0x24, 0x20, 0xC7}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_CreateSurface, "GfxSurfaceNonNt4::CreateSurface"},
    {0x18C04B50, {0x8B, 0x41, 0x08, 0x6A, 0x01}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_FlipWaitWrapped, "GfxSurfaceNonNt4::FlipWaitWrapped"},
    {0x18C04B60, {0x51, 0x53, 0x8B, 0x5C, 0x24}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_BlitWrapped, "GfxSurfaceNonNt4::BlitWrapped"},
    {0x18C04BB0, {0x8B, 0x41, 0x08, 0xC3, 0x90}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_GetWrapped, "GfxSurfaceNonNt4::GetWrapped"},
    {0x18C04BC0, {0x8B, 0x44, 0x24, 0x04, 0xC6}, (void *)engine::gfxengine::S4R_GfxSurfaceNonNt4_SetWrapped, "GfxSurfaceNonNt4::SetWrapped"},
    {0x18C04C00, {0x8B, 0x41, 0x08, 0x8B, 0x54}, (void *)engine::gfxengine::S4R_GfxSurface_InnerSetClipper, "GfxSurface::InnerSetClipper"},
    {0x18C04C20, {0x8B, 0x54, 0x24, 0x08, 0x8B}, (void *)engine::gfxengine::S4R_GfxSurface_InnerSetColorKey, "GfxSurface::InnerSetColorKey"},
    {0x18C04C40, {0x83, 0xEC, 0x20, 0x56, 0x8B}, (void *)engine::gfxengine::S4R_GfxSurface_InitSolidFills, "GfxSurface::InitSolidFills"},
    {0x18C04CD0, {0x83, 0xEC, 0x20, 0x8B, 0xD1}, (void *)engine::gfxengine::S4R_GfxSurface_InnerGetRgbBitCount, "GfxSurface::InnerGetRgbBitCount"},
    {0x18C04D10, {0x8B, 0x41, 0x08, 0x68, 0x24}, (void *)engine::gfxengine::S4R_GfxSurface_InnerGetSize, "GfxSurface::InnerGetSize"},
    {0x18C04D40, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)engine::gfxengine::S4R_GfxSurface_FillSurface, "GfxSurface::FillSurface"},
    {0x18C04DA0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)engine::gfxengine::S4R_GfxSurface_FillRect, "GfxSurface::FillRect"},
    {0x18C04E10, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)engine::gfxengine::S4R_GfxSurface_InnerGetDC, "GfxSurface::InnerGetDC"},
    {0x18C04E40, {0x8B, 0x41, 0x08, 0x8B, 0x54}, (void *)engine::gfxengine::S4R_GfxSurface_InnerReleaseDC, "GfxSurface::InnerReleaseDC"},
    {0x18C04E60, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)engine::gfxengine::S4R_GfxSurface_InnerLock, "GfxSurface::InnerLock"},
    {0x18C04EB0, {0x8B, 0x41, 0x08, 0x6A, 0x00}, (void *)engine::gfxengine::S4R_GfxSurface_InnerUnlock, "GfxSurface::InnerUnlock"},
    {0x18C04EC0, {0x8B, 0x41, 0x08, 0x50, 0x8B}, (void *)engine::gfxengine::S4R_GfxSurface_InnerIsLost, "GfxSurface::InnerIsLost"},
    {0x18C04ED0, {0x8B, 0x41, 0x08, 0x50, 0x8B}, (void *)engine::gfxengine::S4R_GfxSurface_InnerRestore, "GfxSurface::InnerRestore"},
    {0x18C04EE0, {0x8B, 0x41, 0x08, 0x85, 0xC0}, (void *)engine::gfxengine::S4R_GfxSurface_InnerRelease, "GfxSurface::InnerRelease"},
    {0x18C04EF0, {0x56, 0x8B, 0xF1, 0xE8, 0x08}, (void *)engine::gfxengine::S4R_GfxTable40ED8_Reset, "GfxTable40ED8::Reset"},
    {0x18C04F20, {0x8B, 0x44, 0x24, 0x04, 0x8A}, (void *)engine::gfxengine::S4R_GfxTable40ED8_SetPair, "GfxTable40ED8::SetPair"},
    {0x18C04F50, {0xA1, 0x70, 0x90, 0xC3, 0x18}, (void *)engine::gfxengine::S4R_MiniMapPlacement_UpdateScreenRect, "MiniMapPlacement::UpdateScreenRect"},
    {0x18C04FD0, {0xE8, 0x2B, 0xA4, 0x00, 0x00}, (void *)engine::gfxengine::S4R_RebuiltGfxEngine_Destruct, "RebuiltGfxEngine::Destruct"},
    {0x18C068D0, {0x83, 0xEC, 0x08, 0xD9, 0x05}, (void *)engine::gfxengine::S4R_MapViewGeometry_UpdateCellScreenScale, "MapViewGeometry::UpdateCellScreenScale"},
    {0x18C068F0, {0x8B, 0x4C, 0x24, 0x0C, 0x8B}, (void *)engine::gfxengine::S4R_MapProjection_SquaredDistance, "MapProjection::SquaredDistance"},
    {0x18C07ED0, {0xB9, 0x68, 0x0C, 0xC4, 0x18}, (void *)engine::gfxengine::S4R_GfxSurfaceDescPair_ConstructStatic, "GfxSurfaceDescPair::ConstructStatic"},
    {0x18C08BE0, {0xA1, 0x18, 0x0C, 0xC4, 0x18}, (void *)engine::gfxengine::S4R_RebuiltGfxEngine_GetCameraBaseX, "RebuiltGfxEngine::GetCameraBaseX"},
    {0x18C08C10, {0x83, 0xEC, 0x08, 0xD9, 0x05}, (void *)engine::gfxengine::S4R_GfxGlobalSetters_Scaled40B80, "GfxGlobalSetters::Scaled40B80"},
    {0x18C09F10, {0x83, 0xEC, 0x08, 0xD9, 0x05}, (void *)engine::gfxengine::S4R_GfxGlobalSetters_Scaled40EA4, "GfxGlobalSetters::Scaled40EA4"},
    {0x18C0C510, {0x8B, 0x0D, 0x58, 0x0E, 0xC4}, (void *)engine::gfxengine::S4R_GfxRecordTable_Append, "GfxRecordTable::Append"},
    {0x18C0C5A0, {0x8B, 0x44, 0x24, 0x04, 0xA3}, (void *)engine::gfxengine::S4R_GfxGlobalSetters_Store665AC, "GfxGlobalSetters::Store665AC"},
    {0x18C0D120, {0x83, 0xEC, 0x08, 0xD9, 0x05}, (void *)engine::gfxengine::S4R_GfxGlobalSetters_Scaled65EC4, "GfxGlobalSetters::Scaled65EC4"},
    {0x18C10260, {0x8B, 0xC1, 0x33, 0xC9, 0x88}, (void *)engine::gfxengine::S4R_GfxCursor_Construct, "GfxCursor::Construct"},
    {0x18C10290, {0x8A, 0x44, 0x24, 0x0C, 0x53}, (void *)engine::gfxengine::S4R_GfxCursorPlacement_Set, "GfxCursorPlacement::Set"},
    {0x18C104E0, {0x8B, 0xC1, 0x8A, 0x48, 0x24}, (void *)engine::gfxengine::S4R_GfxCursor_Blit, "GfxCursor::Blit"},
    {0x18C11B90, {0x56, 0x57, 0xB9, 0x1B, 0x00}, (void *)engine::gfxengine::S4R_MiniMapRenderer_CopyOwnerColours, "MiniMapRenderer::CopyOwnerColours"},
    /* wave: second pass over the skipped functions */
    {0x18C01930, {0x83, 0xEC, 0x08, 0xD9, 0x05}, (void *)engine::gfxengine::S4R_GfxGlobalSetters_Scaled3AF40, "GfxGlobalSetters::Scaled3AF40"},
    {0x18C027F0, {0x8B, 0x4C, 0x24, 0x0C, 0x33}, (void *)engine::gfxengine::S4R_CellRunWalker_Step, "CellRunWalker::Step"},
    {0x18C02A90, {0x83, 0xEC, 0x18, 0x53, 0x55}, (void *)engine::gfxengine::S4R_DarkLandMap_NeighbourTagsMatch, "DarkLandMap::NeighbourTagsMatch"},
    {0x18C03250, {0xC3, 0x90, 0x90, 0x90, 0x90}, (void *)engine::gfxengine::S4R_GfxEmptyFunction_Run, "GfxEmptyFunction::Run"},
    {0x18C04BD0, {0x83, 0xEC, 0x08, 0x8B, 0x41}, (void *)engine::gfxengine::S4R_GfxSurface_InnerBackBuffer, "GfxSurface::InnerBackBuffer"},
    {0x18C08BF0, {0xA1, 0x1C, 0x0C, 0xC4, 0x18}, (void *)engine::gfxengine::S4R_RebuiltGfxEngine_GetCameraBaseY, "RebuiltGfxEngine::GetCameraBaseY"},
    {0x18C0C310, {0x33, 0xC0, 0xA2, 0x04, 0x0F}, (void *)engine::gfxengine::S4R_GfxRecordTable_Clear, "GfxRecordTable::Clear"},
    {0x18C0E980, {0x51, 0x55, 0x8B, 0xE9, 0x8D}, (void *)engine::gfxengine::S4R_GfxDevice_BlitToDib, "GfxDevice::BlitToDib"},
    {0x18C0F400, {0x56, 0x8B, 0x35, 0x00, 0x10}, (void *)engine::gfxengine::S4R_GfxDeviceLifetime_ReleaseDevice, "GfxDeviceLifetime::ReleaseDevice"},
    {0x18C0F520, {0x8A, 0x44, 0x24, 0x0C, 0x53}, (void *)engine::gfxengine::S4R_TexturePageLoader_CopyPage, "TexturePageLoader::CopyPage"},
    {0x18C11B60, {0x83, 0xEC, 0x08, 0xD9, 0x05}, (void *)engine::gfxengine::S4R_GfxGlobalSetters_Scaled6D14C, "GfxGlobalSetters::Scaled6D14C"},
    {0x18C15C50, {0x83, 0xEC, 0x08, 0xD9, 0x05}, (void *)engine::gfxengine::S4R_GfxGlobalSetters_Scaled7545C, "GfxGlobalSetters::Scaled7545C"},
    {0x18C15CA0, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)engine::gfxengine::S4R_CellFlagTable_FlagOfCell, "CellFlagTable::FlagOfCell"},
    {0x18C255F0, {0x83, 0xEC, 0x08, 0xD9, 0x05}, (void *)engine::gfxengine::S4R_GfxGlobalSetters_ScaledCA07F4, "GfxGlobalSetters::ScaledCA07F4"},
    {0x18C27750, {0x8B, 0xD1, 0x57, 0xB9, 0x2C}, (void *)engine::gfxengine::landscape::S4R_TextureBatch_ClearTable, "TextureBatch::ClearTable"},
    {0x18C278C0, {0x8B, 0x44, 0x24, 0x04, 0x55}, (void *)engine::gfxengine::landscape::S4R_TextureBatch_SelectFirst, "TextureBatch::SelectFirst"},
    {0x18C27AE0, {0x8B, 0x44, 0x24, 0x04, 0x55}, (void *)engine::gfxengine::landscape::S4R_TextureBatch_SelectSecond, "TextureBatch::SelectSecond"},
    {0x18C2BE80, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)engine::gfxengine::landscape::S4R_TileTriple_Resolve, "TileTriple::Resolve"},
    /* wave: third pass */
    {0x18C0C320, {0x83, 0xEC, 0x08, 0x8B, 0x0D}, (void *)engine::gfxengine::S4R_GfxRecordTable_Flush, "GfxRecordTable::Flush"},
    {0x18C0FE60, {0x8B, 0x44, 0x24, 0x10, 0x81}, (void *)engine::gfxengine::S4R_RenderConfigurationCheck_CheckRenderConfiguration, "RenderConfigurationCheck::CheckRenderConfiguration"},
    {0x18C2BB80, {0x8B, 0x44, 0x24, 0x10, 0x83}, (void *)engine::gfxengine::S4R_VertexTemplates_BuildCorner, "landscape::VertexTemplates::BuildCorner"},
    /* wave: colour lookup, colour constants, palette widening and the texture set loader (one function each) */
    {0x18C15C70, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)HookLandscapeColourLookup, "LandscapeColourRamps::Lookup"},
    {0x18C2E810, {0x60, 0x8B, 0x44, 0x24, 0x24}, (void *)HookSetColourConstants, "SoftwareTriangle::SetColourConstants"},
    {0x18C2E88A, {0x60, 0x8B, 0x74, 0x24, 0x24}, (void *)HookWidenPalette, "TexturePageLoader::WidenPalette"},
    {0x18C0FB50, {0xA1, 0xC0, 0x65, 0xC6, 0x18}, (void *)HookLoadTextureSet, "TexturePageLoader::LoadTextureSet"},
    {0x18C22F30, {0x55, 0x8B, 0xEC, 0x8B, 0x45}, (void *)HookPixelShade, "PixelShade::Scale"},
    /* wave: render exports */
    {0x18C15CD0, {0x8B, 0x44, 0x24, 0x1C, 0x81}, (void *)engine::gfxengine::S4R_RebuiltGfxEngine_RenderResource, "RebuiltGfxEngine::RenderResource"},
    {0x18C15EF0, {0xA1, 0xF4, 0x64, 0xC6, 0x18}, (void *)engine::gfxengine::S4R_RebuiltGfxEngine_RenderObject, "RebuiltGfxEngine::RenderObject"},
    {0x18C11BB0, {0x55, 0x8B, 0xEC, 0xB8, 0x98}, (void *)engine::gfxengine::drawobjects::DrawObjects::Run, "DrawObjects"},
    /* the software object draws (the slots of GfxHardwareState::ObjectProcs) */
    {0x18C160A0, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, (void *)engine::gfxengine::objectdraw::ObjectDrawSlot0::Run, "ObjectDraw0"},
    {0x18C1D060, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, (void *)engine::gfxengine::objectdraw::ObjectDrawSlot1::Run, "ObjectDraw1"},
    {0x18C1EF70, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, (void *)engine::gfxengine::objectdraw::ObjectDrawSlot2::Run, "ObjectDraw2"},
    {0x18C17350, {0x55, 0x8B, 0xEC, 0x81, 0xEC}, (void *)engine::gfxengine::objectdraw::ObjectDrawSlot3::Run, "ObjectDraw3"},
    {0x18C1E790, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, (void *)engine::gfxengine::objectdraw::ObjectDrawSlot4::Run, "ObjectDraw4"},
    {0x18C22550, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, (void *)engine::gfxengine::objectdraw::ObjectDrawSlot5::Run, "ObjectDraw5"},
    {0x18C16B70, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, (void *)engine::gfxengine::objectdraw::ObjectDrawSlot6::Run, "ObjectDraw6"},
    {0x18C08C50, {0x83, 0xEC, 0x0C, 0x53, 0x55}, (void *)engine::gfxengine::objectdraw::ObjectDrawHardwareSlot0::Run, "ObjectDrawHardware0"},
    {0x18C09F30, {0x83, 0xEC, 0x0C, 0x57, 0x8B}, (void *)engine::gfxengine::objectdraw::ObjectDrawHardwareSlot1::Run, "ObjectDrawHardware1"},
    {0x18C0A3E0, {0x83, 0xEC, 0x38, 0x53, 0x55}, (void *)engine::gfxengine::objectdraw::ObjectDrawHardwareSlot2::Run, "ObjectDrawHardware2"},
    {0x18C09230, {0x83, 0xEC, 0x4C, 0x53, 0x8B}, (void *)engine::gfxengine::objectdraw::ObjectDrawHardwareSlot3::Run, "ObjectDrawHardware3"},
    {0x18C0A2C0, {0x53, 0x8B, 0x1D, 0x40, 0x65}, (void *)engine::gfxengine::objectdraw::ObjectDrawHardwareSlot4::Run, "ObjectDrawHardware4"},
    {0x18C0AB30, {0x53, 0x8B, 0x1D, 0x58, 0x67}, (void *)engine::gfxengine::objectdraw::ObjectDrawHardwareSlot5::Run, "ObjectDrawHardware5"},
    {0x18C09110, {0x83, 0xEC, 0x0C, 0x8B, 0x44}, (void *)engine::gfxengine::objectdraw::ObjectDrawHardwareSlot6::Run, "ObjectDrawHardware6"},
    {0x18C0BCB0, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, (void *)engine::gfxengine::objectdraw::ObjectDrawHardwareCachedPicture::Run, "ObjectDrawCachedPicture"},
    {0x18C0B5C0, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, (void *)engine::gfxengine::objectdraw::ObjectDrawHardwareBlit::Draw, "ObjectDrawBlit"},
    {0x18C0AC40, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, (void *)engine::gfxengine::objectdraw::ObjectDrawCacheEntry::Run, "ObjectDrawCacheEntry"},
};

const unsigned kHookCount = sizeof kGfxHooks / sizeof kGfxHooks[0];

bool Skipped(const char *tag, const char *skip)
{
    /* whole comma-separated names only: "SetIndexWave1" must not match "SetIndexWave10" */
    size_t len = strlen(tag);
    for (const char *at = strstr(skip, tag); at != NULL; at = strstr(at + 1, tag)) {
        if ((at == skip || at[-1] == ',') && (at[len] == 0 || at[len] == ','))
            return true;
    }
    return false;
}

/* The wipe, on unless S4REBUILD_GFXWIPE=0: every byte of the original code except the installed jumps becomes int3,
 * so original code that still runs, or is still read as data, shows up. The import stubs and the CRT at the end of
 * .text stay: the loader calls the DLL's entry point for every thread and at exit. */
void WipeOriginalCode(unsigned char *base)
{
    constexpr uintptr_t kTextStart = 0x18C01000, kCrtStart = 0x18C2FE46;
    unsigned char *start = base + (kTextStart - kImageBase);
    const size_t size = kCrtStart - kTextStart;
    DWORD old = 0;
    if (!VirtualProtect(start, size, PAGE_EXECUTE_READWRITE, &old)) {
        S4R_Log("GfxEngine code wipe: VirtualProtect failed");
        return;
    }
    static uint8_t keep[kCrtStart - kTextStart];
    for (unsigned i = 0; i < kHookCount; i++)
        memset(keep + (kGfxHooks[i].addr - kTextStart), 1, 5);
    for (size_t i = 0; i < size; i++)
        if (!keep[i])
            start[i] = 0xCC;
    FlushInstructionCache(GetCurrentProcess(), start, size);
    S4R_Log("GfxEngine code wipe: the original code is gone");
}

/* S4REBUILD_GFXWIPE: fills the jump of an entry with int3, so a caller still going through the original address stops
 * there */
bool WipeEntry(unsigned char *base, uintptr_t entry)
{
    unsigned char *code = base + (entry - kImageBase);
    DWORD old = 0;
    if (!VirtualProtect(code, 5, PAGE_EXECUTE_READWRITE, &old)) {
        S4R_Log("GfxEngine entry wipe: VirtualProtect failed");
        return false;
    }
    memset(code, 0xCC, 5);
    VirtualProtect(code, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), code, 5);
    return true;
}

/* S4REBUILD_GFXWIPE: the entries of functions that only the rebuild calls, and directly (no export among them; those are wiped when
 * their imports are redirected) */
void WipeDirectlyCalledEntries(unsigned char *base)
{
    static const uint32_t kEntries[] = {
        0x18C160A0, 0x18C1D060, 0x18C1EF70, 0x18C17350, 0x18C1E790, 0x18C22550, 0x18C16B70, /* software object draws */
        0x18C08C50, 0x18C09F30, 0x18C0A3E0, 0x18C09230, 0x18C0A2C0, 0x18C0AB30, 0x18C09110, /* hardware object draws */
        0x18C0BCB0, 0x18C0B5C0, 0x18C0AC40,                                                 /* their helpers */
        0x18C03740, 0x18C035B0, 0x18C041D0, 0x18C04250, 0x18C042D0, 0x18C04330, 0x18C04F20, 0x18C0C510, 0x18C0C320,
        0x18C10260, 0x18C27750, 0x18C2BA60, 0x18C27780, 0x18C0C310, 0x18C22D10, 0x18C0DE80, 0x18C15C70, 0x18C15CA0,
        0x18C22F30, 0x18C0FB50, 0x18C2E88A, 0x18C11BB0, 0x18C0EE50, 0x18C0EF70, 0x18C01E90, 0x18C0EA50, 0x18C049A0,
        0x18C04420, 0x18C10180, 0x18C100A0, 0x18C2E89A};
    for (const uint32_t entry : kEntries)
        if (!WipeEntry(base, entry))
            return;
}

/* S4REBUILD_GFXWIPE: overwrites the read-only data whose content is in C++ now, so a reader left on the original
 * shows up (GfxConstants.hpp, TextureTables.hpp and the tables of the classes). */
void WipeMovedData(unsigned char *base)
{
    struct Range { uintptr_t from, to; };
    static const Range kMoved[] = {
        {0x18C310D0, 0x18C310D4}, {0x18C31138, 0x18C3113C}, {0x18C3119C, 0x18C331A8}, {0x18C331B4, 0x18C331C0},
        {0x18C333E4, 0x18C333EC}, {0x18C333F0, 0x18C333F4}, {0x18C33458, 0x18C335FC}, {0x18C33660, 0x18C33664},
        {0x18C336C8, 0x18C336CC}, {0x18C336D0, 0x18C336D4}, {0x18C33738, 0x18C3373C}, {0x18C337A0, 0x18C3382C},
        {0x18C33858, 0x18C33B8C}, {0x18C353A8, 0x18C353B8}, {0x18C353D8, 0x18C353E8}, {0x18C355E8, 0x18C355F8}, {0x18C3A700, 0x18C3A70C},
        {0x18C3A710, 0x18C3A714}, {0x18C3A718, 0x18C3A724}, {0x18C3A728, 0x18C3A72C},
        {0x18CB8030, 0x18CB8070},
        /* import slots that GfxImports replaces (free stays: the DLL's shutdown uses it) */
        {0x18C31000, 0x18C31004}, {0x18C31008, 0x18C3100C}, {0x18C3106C, 0x18C3107C}};
    for (const Range &range : kMoved) {
        unsigned char *start = base + (range.from - kImageBase);
        const size_t size = range.to - range.from;
        DWORD old = 0;
        if (!VirtualProtect(start, size, PAGE_READWRITE, &old)) {
            S4R_Log("GfxEngine data wipe: VirtualProtect failed");
            return;
        }
        memset(start, 0xCC, size);
        VirtualProtect(start, size, old, &old);
    }
}

/* S4REBUILD_GFXWIPE: the variables that are C++ now. The originals are filled with 0xCC, so a reader left on them
 * shows up; S4R_GfxCheckMovedState reports a writer left on them. */
struct MovedRange { uintptr_t from, to; };
constexpr MovedRange kMovedState[] = {
    {0x18C39F98, 0x18C39FAC}, /* MiniMap: scales and view frame */
    {0x18C3A72C, 0x18C3A740}, /* Grid and SoftwareTriangle::s_texelShift */
    {0x18C3A740, 0x18C3AF3C}, /* the float(i) table of the software triangle (computed now) */
    {0x18CA1200, 0x18CB7DA0}, /* SoftwareTriangle's working memory and landscape::s_templateWord */
    {0x18CB7DF8, 0x18CB7E4C}, /* drawobjects::BlitScratch */
    {0x18C386DC, 0x18C386E4}, /* CellRunWalker: count, state */
    {0x18C386E8, 0x18C386EC}, /* MapViewGeometry::CameraMode */
    {0x18C386F0, 0x18C38708}, /* GfxPresentState::MiniMapSource, RowRange::Fogging */
    {0x18C3B6C0, 0x18C3B6C8}, /* CellRunWalker: cursors */
    {0x18C3A028, 0x18C3A034}, /* the view width / 24 pair and S4R_renderMask */
    {0x18C3A038, 0x18C3A318}, /* GfxObjectBlock */
    {0x18C38FA8, 0x18C38FC8}, /* S4R_cursorKeys */
    {0x18C38FC8, 0x18C38FF0}, /* S4R_renderConfig */
    {0x18C38FF0, 0x18C39098}, /* S4R_viewState */
    {0x18C407A0, 0x18C407A4}, /* S4R_scaleCopy */
    {0x18C407A8, 0x18C40890}, /* S4R_surfaceDescs */
    {0x18C40890, 0x18C408F4}, /* S4R_staticFill */
    {0x18C408F4, 0x18C40900}, /* S4R_pair408F4 */
    {0x18C40900, 0x18C40928}, /* S4R_videoConfig */
    {0x18C40928, 0x18C40938}, /* S4R_textParameters */
    {0x18C65D60, 0x18C65ECC}, /* S4R_guiFill */
    {0x18C65ECC, 0x18C665A0}, /* S4R_objectRecords */
    {0x18C665A0, 0x18C665C8}, /* S4R_cursorSettings */
    {0x18C665C8, 0x18C66AC8}, /* S4R_terrainColours */
    {0x18C6D14C, 0x18C6D150}, /* S4R_scaled6D14C */
    {0x18C737DC, 0x18C737E0}, /* S4R_miniMapColorProc */
    {0x18C737E0, 0x18C73A4C}, /* S4R_playerColours */
    {0x18C73A4C, 0x18C74230}, /* S4R_objectListC */
    {0x18C74230, 0x18C7423C}, /* S4R_objectCounts */
    {0x18C7423C, 0x18C74A3C}, /* S4R_cameraLift */
    {0x18C74A3C, 0x18C74A40}, /* S4R_factor565 */
    {0x18C74A40, 0x18C74C40}, /* S4R_rowScratch */
    {0x18C74C40, 0x18C74C5C}, /* S4R_drawScratch */
    {0x18C74C5C, 0x18C7545C}, /* S4R_mainLift */
    {0x18C7545C, 0x18C75460}, /* S4R_scaled7545C */
    {0x18C75460, 0x18C7591C}, /* S4R_objectListA */
    {0x18C7591C, 0x18C75B1C}, /* S4R_shadeOut */
    {0x18C75B1C, 0x18C75B20}, /* S4R_resourceBits */
    {0x18C75B20, 0x18C76304}, /* S4R_objectListB */
    {0x18C76304, 0x18C7631C}, /* S4R_drawState */
    {0x18C7631C, 0x18C7671C}, /* S4R_accessoryIcons */
    {0x18C7671C, 0x18C7673C}, /* S4R_surfaceState */
    {0x18C7673C, 0x18C76778}, /* S4R_engineCallbacks */
    {0x18C76778, 0x18C76790}, /* S4R_previousScroll */
    {0x18C76790, 0x18C76B90}, /* S4R_rowMaxHeights */
    {0x18C76B90, 0x18C76B98}, /* S4R_savedFracX */
    {0x18C76B98, 0x18C983DC}, /* S4R_landscapeColours */
    {0x18C983DC, 0x18C983E4}, /* S4R_previousFraction */
    {0x18C983E4, 0x18CA07E4}, /* S4R_texturePalettes */
    {0x18CA07E4, 0x18CA0804}, /* S4R_scrollState */
    {0x18CA0804, 0x18CA08B4}, /* S4R_texturePages */
    {0x18CA08B4, 0x18CA08C8}, /* S4R_cameraState */
    {0x18CA08C8, 0x18CA11C8}, /* S4R_vertexTemplates */
    {0x18CA11C8, 0x18CA1200}, /* S4R_landscapeState */
    {0x18C40938, 0x18C65D2C}, /* settings, temporary text, GUI surfaces, object draw scratch, record table */
    {0x18C65D48, 0x18C65D4C}, {0x18C65D54, 0x18C65D58}, /* object draw streams */
    {0x18C3A504, 0x18C3A518}, /* DrawOk, the two width floats, the column count and offset */
    {0x18C3AF40, 0x18C3AF44}, /* GfxGlobalSetters::Global3AF40 */
    {0x18C3AF48, 0x18C3B374}, /* HardwareProbe: the adapter identifier */
    {0x18C3B378, 0x18C3B380}, /* GfxDevice::CreateFlag, DarkLandMap::MinRow */
    {0x18C3B398, 0x18C3B39C}, /* TerrainCells::CellCount */
    {0x18C3B6B4, 0x18C3B6C0}, /* TerrainCells and DarkLandMap */
    {0x18C3B6C8, 0x18C3B794}, /* DdBltFx::FillB and FillA */
    {0x18C3B798, 0x18C4079C}, /* GfxCacheManager: vertices, texture scale, coordinates */
    {0x18CB8000, 0x18CB8078}, /* SoftwareTriangle: gradients, colour constants, texel steps */
    {0x18C66AC8, 0x18C6D14C}, /* MiniMap::Counts */
    {0x18C6D150, 0x18C737DC}, /* MiniMapRenderer: countdown and scan position */
};
unsigned char *s_wipedBase = nullptr;

void WipeMovedState(unsigned char *base)
{
    for (const MovedRange &range : kMovedState) {
        unsigned char *start = base + (range.from - kImageBase);
        DWORD old = 0;
        if (!VirtualProtect(start, range.to - range.from, PAGE_READWRITE, &old)) {
            S4R_Log("GfxEngine state wipe: VirtualProtect failed");
            return;
        }
        memset(start, 0xCC, range.to - range.from);
    }
    s_wipedBase = base;
}

/* the rebuilt function of the original entry point, or NULL when no hook covers it or S4REBUILD_SKIP leaves it out */
void *ReplacementOf(uintptr_t addr, const char *skip)
{
    for (unsigned i = 0; i < kHookCount; i++)
        if (kGfxHooks[i].addr == addr)
            return Skipped(kGfxHooks[i].tag, skip) ? nullptr : kGfxHooks[i].replacement;
    return nullptr;
}

/* what the import redirect needs: the hooks left out, and the engine whose entries S4REBUILD_GFXWIPE fills (else NULL) */
struct RedirectContext {
    const char *skip;
    unsigned char *wipedBase;
};

/* Points the module's GfxEngine.dll imports at the rebuilt functions, so its calls do not pass through the original
 * DLL. Only the import table in memory changes, not the file. */
void RedirectImports(const char *name, const char *skip, unsigned char *wipedBase)
{
    const char *shownName = name != nullptr ? name : "the game";
    if (GetModuleHandleA(name) == nullptr) {
        S4R_Log("GfxEngine imports: %s is not loaded", shownName);
        return;
    }
    const RedirectContext context = {skip, wipedBase};
    unsigned total = 0;
    const unsigned redirected = engine::RedirectImports(
        name, "GfxEngine.dll",
        [](uintptr_t original, const void *c) { return ReplacementOf(original, static_cast<const RedirectContext *>(c)->skip); },
        &context,
        [](uintptr_t original, const void *c) {
            unsigned char *base = static_cast<const RedirectContext *>(c)->wipedBase;
            if (base != nullptr)
                WipeEntry(base, original);
        },
        &total);
    S4R_Log("GfxEngine imports: %u of %u redirected in %s", redirected, total, shownName);
}

} /* namespace */

void S4R_GfxCheckMovedState()
{
    if (!s_wipedBase)
        return;
    unsigned changed = 0;
    for (const MovedRange &range : kMovedState)
        for (uintptr_t at = range.from; at < range.to; at++)
            if (s_wipedBase[at - kImageBase] != 0xCC && changed++ == 0)
                S4R_Log("GfxEngine state wipe: the original variable at %p was written", (void *)at);
    S4R_Log("GfxEngine state wipe: %u bytes written", changed);
}

/* installs the hooks once, into the GfxEngine.dll mapped at base. Returns true if all the non-skipped hooks are in. */
bool S4R_GfxInstallHooks(unsigned char *base)
{
    static bool tried = false;
    static bool ok = false;
    if (tried)
        return ok;
    tried = true;

    if ((uintptr_t)base != kImageBase) {
        S4R_Log("GfxEngine hooks: not installed, GfxEngine.dll is at %p (the rebuild needs 0x18C00000)", base);
        return false;
    }

    /* a list longer than the buffer comes back empty from GetEnvironmentVariableA, so the buffer is generous */
    char skip[2048] = {};
    GetEnvironmentVariableA("S4REBUILD_SKIP", skip, sizeof skip);

    if (!GfxImports::Load()) {
        S4R_Log("GfxEngine hooks: not installed, an import of GfxImports is missing");
        return false;
    }

    /* check first: nothing is written unless every entry is as expected */
    for (unsigned i = 0; i < kHookCount; i++) {
        const GfxHook &h = kGfxHooks[i];
        if (Skipped(h.tag, skip))
            continue;
        if (memcmp(base + (h.addr - kImageBase), h.expect, 5) != 0) {
            S4R_Log("GfxEngine hooks: %s at 0x%08X does not have the expected bytes; no hook installed", h.tag,
                    (unsigned)h.addr);
            return false;
        }
    }

    unsigned installed = 0, left = 0;
    for (unsigned i = 0; i < kHookCount; i++) {
        const GfxHook &h = kGfxHooks[i];
        if (Skipped(h.tag, skip)) {
            left++;
            continue;
        }
        unsigned char *at = base + (h.addr - kImageBase);
        DWORD old = 0;
        if (!VirtualProtect(at, 5, PAGE_EXECUTE_READWRITE, &old)) {
            S4R_Log("GfxEngine hooks: VirtualProtect failed at 0x%08X; hooks stop here", (unsigned)h.addr);
            return false;
        }
        int32_t rel = (int32_t)((uintptr_t)h.replacement - (uintptr_t)(at + 5));
        at[0] = 0xE9;
        memcpy(at + 1, &rel, 4);
        VirtualProtect(at, 5, old, &old);
        FlushInstructionCache(GetCurrentProcess(), at, 5);
        installed++;
    }

    char value[4] = {};
    /* off with S4REBUILD_GFXWIPE=0, and when S4REBUILD_SKIP needs the original code */
    const bool wipe =
        left == 0 && !(GetEnvironmentVariableA("S4REBUILD_GFXWIPE", value, sizeof value) != 0 && value[0] == '0');
    if (wipe)
    {
        WipeOriginalCode(base);
        WipeDirectlyCalledEntries(base);
        WipeMovedData(base);
        WipeMovedState(base);
    }
    GfxStaticInit::Run();
    /* the exe's imports, which only its code calls through */
    if (!NoExeMode::Active())
        RedirectImports(nullptr, skip, wipe ? base : nullptr);
    /* and the imports of this DLL, which IGfxEngine calls through (engine/IGfxEngineImports.h) */
    HMODULE self = nullptr;
    char selfName[MAX_PATH] = "";
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&S4R_GfxInstallHooks), &self) &&
        GetModuleFileNameA(self, selfName, sizeof selfName) != 0)
        RedirectImports(selfName, skip, wipe ? base : nullptr);

    ok = true;
    S4R_Log("GfxEngine hooks: %u of %u installed%s", installed, kHookCount,
            left ? " (some left out by S4REBUILD_SKIP)" : "");
    return true;
}
} /* namespace engine::gfxengine */
