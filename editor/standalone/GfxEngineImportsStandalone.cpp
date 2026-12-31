/* GfxEngineImports.cpp - the GfxEngine accessors of the editor. The engine is no longer a DLL: each accessor returns a thunk
 * with the signature of the DLL export it replaces, and the thunk calls the copied rebuild (engine::gfxengine::RebuiltGfxEngine,
 * editor\src\engine\gfxengine). The engine object is the RebuiltGfxEngine itself (0x28 bytes). */
#include "imports/GfxEngineImports.hpp"

#include <string.h>

#include "engine/IGfxEngine.hpp"
#include "engine/gfxengine/GfxStaticInit.hpp"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"

namespace editor::imports::gfxengine {

namespace {

using Engine = ::engine::gfxengine::RebuiltGfxEngine;

inline Engine *EngineOf(void *engine) { return static_cast<Engine *>(engine); }

/* the editor's configuration is the same ten dwords as the game's SGfxRenderConfiguration (0x28 bytes); the original copies them */
inline ::engine::SGfxRenderConfiguration ConfigurationOf(const gfx::GfxRenderConfiguration &configuration)
{
    static_assert(sizeof(gfx::GfxRenderConfiguration) == sizeof(::engine::SGfxRenderConfiguration),
                  "the editor's configuration and the engine's have the same 0x28 bytes");
    ::engine::SGfxRenderConfiguration cfg;
    memcpy(&cfg, &configuration, sizeof cfg);
    return cfg;
}

bool CC_STDCALL RebuildRenderEnvironmentThunk(void *engine, gfx::GfxRenderConfiguration configuration)
{
    return EngineOf(engine)->RebuildRenderEnvironment(ConfigurationOf(configuration));
}

void CC_STDCALL UpdateWorldPositionThunk(void *, int32_t cell) { Engine::UpdateWorldPositionByIndex(cell); }

void CC_STDCALL SetDarkLandThunk(void *engine, int32_t x, int32_t y, bool dark)
{
    EngineOf(engine)->SetDarkLand(x, y, dark ? 1u : 0u);
}

bool CC_STDCALL IsInitializedThunk(void *engine) { return EngineOf(engine)->IsInitialized(); }

void CC_STDCALL SetTriangleSizeThunk(void *engine, int32_t size) { EngineOf(engine)->SetTriangleSize(size); }

int32_t CC_STDCALL GetScreenOffsetsByMapIndicesThunk(int32_t x, int32_t y, int32_t *offsetX, int32_t *offsetY)
{
    return Engine::GetScreenOffsetsByMapIndices(x, y, *offsetX, *offsetY);
}

bool CC_STDCALL GetGuiSurfaceDcThunk(void *, int32_t surfaceId, HDC *context) { return Engine::GetGuiSurfaceDC(surfaceId, context); }

bool CC_STDCALL ReleaseGuiSurfaceDcThunk(void *, int32_t surfaceId, HDC context)
{
    return Engine::ReleaseGuiSurfaceDC(surfaceId, context);
}

bool CC_STDCALL SolidColorFillGuiSurfaceThunk(void *, int32_t surfaceId, uint8_t red, uint8_t green, uint8_t blue)
{
    return Engine::SolidColorFillGuiSurface(surfaceId, red, green, blue);
}

bool CC_STDCALL SetGuiSurfacePositionThunk(void *engine, int32_t surfaceId, int32_t x, int32_t y)
{
    return EngineOf(engine)->SetGuiSurfacePosition(surfaceId, x, y);
}

/* the export returns the locked pointer and writes the pitch through its last argument: the rebuild takes that argument as
 * the address of the pitch word and returns the pointer as an integer */
uint16_t *CC_STDCALL BeginWriteToSurfaceThunk(void *, int32_t surfaceId, uint32_t *pitch)
{
    return reinterpret_cast<uint16_t *>(
        static_cast<uintptr_t>(Engine::BeginWriteToSurface(surfaceId, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pitch)))));
}

bool CC_STDCALL EndWriteToSurfaceThunk(void *, int32_t surfaceId) { return Engine::EndWriteToSurface(surfaceId); }

int32_t CC_STDCALL GetClosestMapPointThunk(void *engine, int32_t x, int32_t y, int32_t *outputX, int32_t *outputY)
{
    return EngineOf(engine)->GetClosestMapPoint(x, y, *outputX, *outputY);
}

void CC_STDCALL SetGfxLayerAccessThunk(void *engine, int32_t width, void *ground)
{
    EngineOf(engine)->SetGfxLayerAccess(width, ground);
}

void CC_STDCALL SetMiniMapColorCallbackThunk(void *engine, uintptr_t callback)
{
    EngineOf(engine)->SetMiniMapColorCallback(reinterpret_cast<GfxMiniMapColorProc>(callback));
}

void CC_STDCALL SetObjectLayerAccessThunk(void *engine, uintptr_t callback, uint16_t *cellWords, uint16_t *minimapWords)
{
    EngineOf(engine)->SetObjectLayerAccess(reinterpret_cast<GfxObjectInfoProc>(callback), cellWords, minimapWords);
}

void CC_STDCALL SetOwnerIDCallbackThunk(void *engine, uintptr_t callback)
{
    EngineOf(engine)->SetOwnerIDCallback(reinterpret_cast<GfxOwnerIdProc>(callback));
}

bool CC_STDCALL RenderFrameThunk(void *engine, bool first, bool second) { return EngineOf(engine)->RenderFrame(first, second); }

bool CC_STDCALL GetPlayerColorThunk(void *engine, int32_t playerId, int32_t *color)
{
    return EngineOf(engine)->GetPlayerColor(playerId, reinterpret_cast<uint32_t *>(color));
}

bool CC_STDCALL ShowFrameThunk(void *engine) { return EngineOf(engine)->ShowFrame(); }

void CC_STDCALL FixCursorThunk(void *engine, int32_t fix, int32_t hide) { EngineOf(engine)->FixCursor(fix != 0, hide != 0); }

bool CC_STDCALL EnableMiniMapThunk(void *engine, bool enable, int32_t x, int32_t y, HWND window)
{
    return EngineOf(engine)->EnableMiniMap(enable, x, y, window);
}

void CC_STDCALL ForceMiniMapRefreshThunk(void *engine) { EngineOf(engine)->ForceMiniMapRefresh(); }

void CC_STDCALL SetWindowPositionThunk(void *, int32_t x, int32_t y) { Engine::SetWindowPosition(x, y); }

uint32_t CC_STDCALL GetGfxInterfaceVersionThunk() { return Engine::InterfaceVersion(); }

/* thiscall: the memory block comes in ecx and the constructed object goes back in eax. The static initialisers of the engine
 * (what loading GfxEngine.dll ran) run once, before the first object. */
void *CC_THISCALL IGfxEngineConstructorThunk(void *memory)
{
    static bool initialised = false;
    if (!initialised) {
        ::engine::gfxengine::GfxStaticInit::RunOnce();
        initialised = true;
    }
    return ::engine::IGfxEngine::Construct(memory);
}

void CC_THISCALL IGfxEngineDestructorThunk(void *engine) { EngineOf(engine)->Destruct(); }

void CC_STDCALL SetCameraModeThunk(void *, int32_t mode) { Engine::SetCameraMode(mode); }

void CC_STDCALL SetTickCounterAddressThunk(void *engine, uint32_t *counter) { EngineOf(engine)->SetTickCounterAddress(counter); }

bool CC_STDCALL InitEngineThunk(void *engine, gfx::GfxRenderConfiguration configuration, bool windowed, int32_t *firstOutput,
                                int32_t *secondOutput, int32_t *thirdOutput)
{
    /* the rebuild's second argument is the MMX allowance; the editor passes true there, as the original call did */
    return EngineOf(engine)->InitEngine(ConfigurationOf(configuration), windowed, *firstOutput, *secondOutput, *thirdOutput);
}

bool CC_STDCALL SetVisibilityOfGuiSurfaceThunk(void *engine, int32_t surfaceId, bool visible)
{
    return EngineOf(engine)->SetVisibilityOfGuiSurface(surfaceId, visible);
}

bool CC_STDCALL Use4444PalettesThunk(void *engine) { return EngineOf(engine)->Use4444Palettes() != 0; }

void CC_STDCALL SetScrollOffsetsThunk(void *, int32_t x, int32_t y) { Engine::SetScrollOffsets(x, y); }

int32_t CC_STDCALL GetOutputHeightThunk(void *engine) { return EngineOf(engine)->GetOutputHeight(); }

int32_t CC_STDCALL GetOutputWidthThunk(void *engine) { return EngineOf(engine)->GetOutputWidth(); }

int32_t CC_STDCALL GetGfxModeThunk(void *engine) { return EngineOf(engine)->GetGfxMode(); }

void CC_STDCALL SetReloadCallbackThunk(void *engine, ReloadCallbackFunction callback)
{
    EngineOf(engine)->SetReloadCallback(callback);
}

void CC_STDCALL SetIndexBorderstoneThunk(void *engine, int32_t firstIndex, int32_t count)
{
    EngineOf(engine)->SetIndexBorderstone(static_cast<uint32_t>(firstIndex), static_cast<uint8_t>(count));
}

bool CC_STDCALL PutLandscapeObjectThunk(void *engine, int32_t id, void *image, void *palette)
{
    return EngineOf(engine)->PutLandscapeObject(static_cast<uint32_t>(id), static_cast<uint32_t>(reinterpret_cast<uintptr_t>(image)),
                                                static_cast<uint32_t>(reinterpret_cast<uintptr_t>(palette)));
}

bool CC_STDCALL PutAccessoryIconThunk(void *engine, int32_t index, uintptr_t fromTable35C, uintptr_t fromTable2A0)
{
    return EngineOf(engine)->PutAccessoryIcon(index, reinterpret_cast<void *>(fromTable35C), reinterpret_cast<void *>(fromTable2A0));
}

bool CC_STDCALL IsGuiModeThunk(void *engine) { return EngineOf(engine)->IsGuiMode(); }

/* the sixteen waves: IGfxEngine::SetIndexWave1 to SetIndexWave16; the first argument is the index, the second the value */
#define EDITOR_SET_INDEX_WAVE_THUNK(number)                                                                      \
    void CC_STDCALL SetIndexWave##number##Thunk(void *engine, int32_t firstIndex, int32_t count)                 \
    {                                                                                                            \
        EngineOf(engine)->SetIndexWave##number(static_cast<uint32_t>(firstIndex), static_cast<uint8_t>(count));  \
    }
EDITOR_SET_INDEX_WAVE_THUNK(1)
EDITOR_SET_INDEX_WAVE_THUNK(2)
EDITOR_SET_INDEX_WAVE_THUNK(3)
EDITOR_SET_INDEX_WAVE_THUNK(4)
EDITOR_SET_INDEX_WAVE_THUNK(5)
EDITOR_SET_INDEX_WAVE_THUNK(6)
EDITOR_SET_INDEX_WAVE_THUNK(7)
EDITOR_SET_INDEX_WAVE_THUNK(8)
EDITOR_SET_INDEX_WAVE_THUNK(9)
EDITOR_SET_INDEX_WAVE_THUNK(10)
EDITOR_SET_INDEX_WAVE_THUNK(11)
EDITOR_SET_INDEX_WAVE_THUNK(12)
EDITOR_SET_INDEX_WAVE_THUNK(13)
EDITOR_SET_INDEX_WAVE_THUNK(14)
EDITOR_SET_INDEX_WAVE_THUNK(15)
EDITOR_SET_INDEX_WAVE_THUNK(16)
#undef EDITOR_SET_INDEX_WAVE_THUNK

} // namespace

RebuildRenderEnvironmentFunction RebuildRenderEnvironment() { return &RebuildRenderEnvironmentThunk; }
UpdateWorldPositionFunction UpdateWorldPosition() { return &UpdateWorldPositionThunk; }
SetDarkLandFunction SetDarkLand() { return &SetDarkLandThunk; }
IsInitializedFunction IsInitialized() { return &IsInitializedThunk; }
SetTriangleSizeFunction SetTriangleSize() { return &SetTriangleSizeThunk; }
GetScreenOffsetsByMapIndicesFunction GetScreenOffsetsByMapIndices() { return &GetScreenOffsetsByMapIndicesThunk; }
GetGuiSurfaceDcFunction GetGuiSurfaceDc() { return &GetGuiSurfaceDcThunk; }
ReleaseGuiSurfaceDcFunction ReleaseGuiSurfaceDc() { return &ReleaseGuiSurfaceDcThunk; }
SolidColorFillGuiSurfaceFunction SolidColorFillGuiSurface() { return &SolidColorFillGuiSurfaceThunk; }
SetGuiSurfacePositionFunction SetGuiSurfacePosition() { return &SetGuiSurfacePositionThunk; }
BeginWriteToSurfaceFunction BeginWriteToSurface() { return &BeginWriteToSurfaceThunk; }
EndWriteToSurfaceFunction EndWriteToSurface() { return &EndWriteToSurfaceThunk; }
GetClosestMapPointFunction GetClosestMapPoint() { return &GetClosestMapPointThunk; }
SetGfxLayerAccessFunction SetGfxLayerAccess() { return &SetGfxLayerAccessThunk; }
SetMiniMapColorCallbackFunction SetMiniMapColorCallback() { return &SetMiniMapColorCallbackThunk; }
SetObjectLayerAccessFunction SetObjectLayerAccess() { return &SetObjectLayerAccessThunk; }
SetOwnerIDCallbackFunction SetOwnerIDCallback() { return &SetOwnerIDCallbackThunk; }
RenderFrameFunction RenderFrame() { return &RenderFrameThunk; }
GetPlayerColorFunction GetPlayerColor() { return &GetPlayerColorThunk; }
ShowFrameFunction ShowFrame() { return &ShowFrameThunk; }
FixCursorFunction FixCursor() { return &FixCursorThunk; }
EnableMiniMapFunction EnableMiniMap() { return &EnableMiniMapThunk; }
ForceMiniMapRefreshFunction ForceMiniMapRefresh() { return &ForceMiniMapRefreshThunk; }
SetWindowPositionFunction SetWindowPosition() { return &SetWindowPositionThunk; }
GetGfxInterfaceVersionFunction GetGfxInterfaceVersion() { return &GetGfxInterfaceVersionThunk; }
IGfxEngineConstructorFunction IGfxEngineConstructor() { return &IGfxEngineConstructorThunk; }
SetCameraModeFunction SetCameraMode() { return &SetCameraModeThunk; }
SetTickCounterFunction SetTickCounterAddress() { return &SetTickCounterAddressThunk; }
InitEngineFunction InitEngine() { return &InitEngineThunk; }
SetVisibilityOfGuiSurfaceFunction SetVisibilityOfGuiSurface() { return &SetVisibilityOfGuiSurfaceThunk; }
IGfxEngineDestructorFunction IGfxEngineDestructor() { return &IGfxEngineDestructorThunk; }
Use4444PalettesFunction Use4444Palettes() { return &Use4444PalettesThunk; }
SetScrollOffsetsFunction SetScrollOffsets() { return &SetScrollOffsetsThunk; }
GetOutputSizeFunction GetOutputHeight() { return &GetOutputHeightThunk; }
GetOutputSizeFunction GetOutputWidth() { return &GetOutputWidthThunk; }
GetGfxModeFunction GetGfxMode() { return &GetGfxModeThunk; }
SetReloadCallbackFunction SetReloadCallback() { return &SetReloadCallbackThunk; }
SetIndexBorderstoneFunction SetIndexBorderstone() { return &SetIndexBorderstoneThunk; }
PutLandscapeObjectFunction PutLandscapeObject() { return &PutLandscapeObjectThunk; }
PutAccessoryIconFunction PutAccessoryIcon() { return &PutAccessoryIconThunk; }
IsGuiModeFunction IsGuiMode() { return &IsGuiModeThunk; }

/* IGfxEngine::SetIndexWave1 to SetIndexWave16 (their exports differ only in the number) */
SetIndexWaveFunction SetIndexWave(int32_t waveNumber)
{
    static const SetIndexWaveFunction kThunks[16] = {
        &SetIndexWave1Thunk,  &SetIndexWave2Thunk,  &SetIndexWave3Thunk,  &SetIndexWave4Thunk,
        &SetIndexWave5Thunk,  &SetIndexWave6Thunk,  &SetIndexWave7Thunk,  &SetIndexWave8Thunk,
        &SetIndexWave9Thunk,  &SetIndexWave10Thunk, &SetIndexWave11Thunk, &SetIndexWave12Thunk,
        &SetIndexWave13Thunk, &SetIndexWave14Thunk, &SetIndexWave15Thunk, &SetIndexWave16Thunk,
    };
    return kThunks[waveNumber - 1];
}

} // namespace editor::imports::gfxengine
