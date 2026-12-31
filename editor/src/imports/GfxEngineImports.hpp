/* GfxEngineImports.hpp - the exports of GfxEngine.dll that the editor calls. Each accessor returns the export's function pointer,
 * resolved by its exported name once (ImportResolution.hpp). Signatures and calling conventions are those of the casts they
 * replace: IGfxEngine members are stdcall with the engine object as the first stack argument, the constructor and destructor
 * are thiscall. */
#pragma once

#include <stdint.h>
#include <windows.h>

#include "gfx/GfxRenderConfiguration.hpp"
#include "msvc6.h"
#include "views/RandomMapParameters.hpp"

namespace editor::imports::gfxengine {

using RebuildRenderEnvironmentFunction = bool(CC_STDCALL *)(void *engine, gfx::GfxRenderConfiguration configuration);
using UpdateWorldPositionFunction = void(CC_STDCALL *)(void *engine, int32_t cell);
using SetDarkLandFunction = void(CC_STDCALL *)(void *engine, int32_t x, int32_t y, bool dark);
using IsInitializedFunction = bool(CC_STDCALL *)(void *engine);
using SetTriangleSizeFunction = void(CC_STDCALL *)(void *engine, int32_t size);
/* static: no engine object, four arguments */
using GetScreenOffsetsByMapIndicesFunction = int32_t(CC_STDCALL *)(int32_t, int32_t, int32_t *, int32_t *);
using GetGuiSurfaceDcFunction = bool(CC_STDCALL *)(void *engine, int32_t surfaceId, HDC *context);
using ReleaseGuiSurfaceDcFunction = bool(CC_STDCALL *)(void *engine, int32_t surfaceId, HDC context);
using SolidColorFillGuiSurfaceFunction = bool(CC_STDCALL *)(void *engine, int32_t surfaceId, uint8_t red, uint8_t green, uint8_t blue);
using SetGuiSurfacePositionFunction = bool(CC_STDCALL *)(void *engine, int32_t surfaceId, int32_t x, int32_t y);
using BeginWriteToSurfaceFunction = uint16_t *(CC_STDCALL *)(void *engine, int32_t surfaceId, uint32_t *pitch);
using EndWriteToSurfaceFunction = bool(CC_STDCALL *)(void *engine, int32_t surfaceId);
using GetClosestMapPointFunction = int32_t(CC_STDCALL *)(void *engine, int32_t x, int32_t y, int32_t *outputX, int32_t *outputY);
/* the ground cells of the map: an array of world::GroundCell (the callers pass it as void *, as the original casts did) */
using SetGfxLayerAccessFunction = void(CC_STDCALL *)(void *engine, int32_t width, void *ground);
using SetMiniMapColorCallbackFunction = void(CC_STDCALL *)(void *engine, uintptr_t callback);
using SetObjectLayerAccessFunction = void(CC_STDCALL *)(void *engine, uintptr_t callback, uint16_t *cellWords, uint16_t *minimapWords);
using SetOwnerIDCallbackFunction = void(CC_STDCALL *)(void *engine, uintptr_t callback);
using RenderFrameFunction = bool(CC_STDCALL *)(void *engine, bool first, bool second);
using GetPlayerColorFunction = bool(CC_STDCALL *)(void *engine, int32_t playerId, int32_t *color);
using ShowFrameFunction = bool(CC_STDCALL *)(void *engine);
using FixCursorFunction = void(CC_STDCALL *)(void *engine, int32_t first, int32_t second);
using EnableMiniMapFunction = bool(CC_STDCALL *)(void *engine, bool enable, int32_t x, int32_t y, HWND window);
using ForceMiniMapRefreshFunction = void(CC_STDCALL *)(void *engine);
using SetWindowPositionFunction = void(CC_STDCALL *)(void *engine, int32_t x, int32_t y);
/* a free function of the DLL (no engine object) */
using GetGfxInterfaceVersionFunction = uint32_t(CC_STDCALL *)();
/* thiscall: the object goes in ecx, the function returns the object in eax (the caller reads eax) */
using IGfxEngineConstructorFunction = void *(CC_THISCALL *)(void *);
using IGfxEngineDestructorFunction = void(CC_THISCALL *)(void *);
using SetCameraModeFunction = void(CC_STDCALL *)(void *engine, int32_t mode);
using SetTickCounterFunction = void(CC_STDCALL *)(void *engine, uint32_t *counter);
using InitEngineFunction = bool(CC_STDCALL *)(void *engine, gfx::GfxRenderConfiguration configuration, bool windowed,
                                              int32_t *firstOutput, int32_t *secondOutput, int32_t *thirdOutput);
using SetVisibilityOfGuiSurfaceFunction = bool(CC_STDCALL *)(void *engine, int32_t surfaceId, bool visible);
using Use4444PalettesFunction = bool(CC_STDCALL *)(void *engine);
using SetScrollOffsetsFunction = void(CC_STDCALL *)(void *engine, int32_t x, int32_t y);
using GetOutputSizeFunction = int32_t(CC_STDCALL *)(void *engine);
using GetGfxModeFunction = int32_t(CC_STDCALL *)(void *engine);
/* the reload callback the engine calls: void * stdcall (int, bool, bool) */
using ReloadCallbackFunction = void *(CC_STDCALL *)(int32_t, bool, bool);
using SetReloadCallbackFunction = void(CC_STDCALL *)(void *engine, ReloadCallbackFunction callback);
using SetIndexWaveFunction = void(CC_STDCALL *)(void *engine, int32_t firstIndex, int32_t count);
using SetIndexBorderstoneFunction = void(CC_STDCALL *)(void *engine, int32_t firstIndex, int32_t count);
using PutLandscapeObjectFunction = bool(CC_STDCALL *)(void *engine, int32_t id, void *image, void *palette);
using PutAccessoryIconFunction = bool(CC_STDCALL *)(void *engine, int32_t index, uintptr_t fromTable35C, uintptr_t fromTable2A0);
using IsGuiModeFunction = bool(CC_STDCALL *)(void *engine);

RebuildRenderEnvironmentFunction RebuildRenderEnvironment();
UpdateWorldPositionFunction UpdateWorldPosition();
SetDarkLandFunction SetDarkLand();
IsInitializedFunction IsInitialized();
SetTriangleSizeFunction SetTriangleSize();
GetScreenOffsetsByMapIndicesFunction GetScreenOffsetsByMapIndices();
GetGuiSurfaceDcFunction GetGuiSurfaceDc();
ReleaseGuiSurfaceDcFunction ReleaseGuiSurfaceDc();
SolidColorFillGuiSurfaceFunction SolidColorFillGuiSurface();
SetGuiSurfacePositionFunction SetGuiSurfacePosition();
BeginWriteToSurfaceFunction BeginWriteToSurface();
EndWriteToSurfaceFunction EndWriteToSurface();
GetClosestMapPointFunction GetClosestMapPoint();
SetGfxLayerAccessFunction SetGfxLayerAccess();
SetMiniMapColorCallbackFunction SetMiniMapColorCallback();
SetObjectLayerAccessFunction SetObjectLayerAccess();
SetOwnerIDCallbackFunction SetOwnerIDCallback();
RenderFrameFunction RenderFrame();
GetPlayerColorFunction GetPlayerColor();
ShowFrameFunction ShowFrame();
FixCursorFunction FixCursor();
EnableMiniMapFunction EnableMiniMap();
ForceMiniMapRefreshFunction ForceMiniMapRefresh();
SetWindowPositionFunction SetWindowPosition();
GetGfxInterfaceVersionFunction GetGfxInterfaceVersion();
IGfxEngineConstructorFunction IGfxEngineConstructor();
SetCameraModeFunction SetCameraMode();
/* the export is spelled "SetTickCounterAdress" in the DLL */
SetTickCounterFunction SetTickCounterAddress();
InitEngineFunction InitEngine();
SetVisibilityOfGuiSurfaceFunction SetVisibilityOfGuiSurface();
IGfxEngineDestructorFunction IGfxEngineDestructor();
Use4444PalettesFunction Use4444Palettes();
SetScrollOffsetsFunction SetScrollOffsets();
GetOutputSizeFunction GetOutputHeight();
GetOutputSizeFunction GetOutputWidth();
GetGfxModeFunction GetGfxMode();
SetReloadCallbackFunction SetReloadCallback();
/* the wave index 1 to 16 (IndexWave1 to IndexWave16 in the DLL) */
SetIndexWaveFunction SetIndexWave(int32_t waveNumber);
SetIndexBorderstoneFunction SetIndexBorderstone();
PutLandscapeObjectFunction PutLandscapeObject();
PutAccessoryIconFunction PutAccessoryIcon();
IsGuiModeFunction IsGuiMode();

} // namespace editor::imports::gfxengine
