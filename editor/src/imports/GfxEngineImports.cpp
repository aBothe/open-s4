/* GfxEngineImports.cpp - the GfxEngine.dll accessors: each resolves its export by the name the editor imported it under. */
#include "imports/GfxEngineImports.hpp"

#include "imports/ImportResolution.hpp"

namespace editor::imports::gfxengine {

namespace {
constexpr const char kModuleName[] = "GfxEngine.dll";
} // namespace

RebuildRenderEnvironmentFunction RebuildRenderEnvironment()
{
    static uintptr_t address = 0;
    return ResolvedFunction<RebuildRenderEnvironmentFunction>(address, kModuleName, "?RebuildRenderEnvironment@IGfxEngine@@QAG_NUSGfxRenderConfiguration@@@Z");
}

UpdateWorldPositionFunction UpdateWorldPosition()
{
    static uintptr_t address = 0;
    return ResolvedFunction<UpdateWorldPositionFunction>(address, kModuleName, "?UpdateWorldPosition@IGfxEngine@@QAGXH@Z");
}

SetDarkLandFunction SetDarkLand()
{
    static uintptr_t address = 0;
    return ResolvedFunction<SetDarkLandFunction>(address, kModuleName, "?SetDarkLand@IGfxEngine@@QAGXHH_N@Z");
}

IsInitializedFunction IsInitialized()
{
    static uintptr_t address = 0;
    return ResolvedFunction<IsInitializedFunction>(address, kModuleName, "?IsInitialized@IGfxEngine@@QAG_NXZ");
}

SetTriangleSizeFunction SetTriangleSize()
{
    static uintptr_t address = 0;
    return ResolvedFunction<SetTriangleSizeFunction>(address, kModuleName, "?SetTriangleSize@IGfxEngine@@QAGXH@Z");
}

GetScreenOffsetsByMapIndicesFunction GetScreenOffsetsByMapIndices()
{
    static uintptr_t address = 0;
    return ResolvedFunction<GetScreenOffsetsByMapIndicesFunction>(address, kModuleName, "?GetScreenOffsetsByMapIndices@IGfxEngine@@SGHHHAAH0@Z");
}

GetGuiSurfaceDcFunction GetGuiSurfaceDc()
{
    static uintptr_t address = 0;
    return ResolvedFunction<GetGuiSurfaceDcFunction>(address, kModuleName, "?GetGuiSurfaceDC@IGfxEngine@@QAG_NHPAPAUHDC__@@@Z");
}

ReleaseGuiSurfaceDcFunction ReleaseGuiSurfaceDc()
{
    static uintptr_t address = 0;
    return ResolvedFunction<ReleaseGuiSurfaceDcFunction>(address, kModuleName, "?ReleaseGuiSurfaceDC@IGfxEngine@@QAG_NHPAUHDC__@@@Z");
}

SolidColorFillGuiSurfaceFunction SolidColorFillGuiSurface()
{
    static uintptr_t address = 0;
    return ResolvedFunction<SolidColorFillGuiSurfaceFunction>(address, kModuleName, "?SolidColorFillGuiSurface@IGfxEngine@@QAG_NHEEE@Z");
}

SetGuiSurfacePositionFunction SetGuiSurfacePosition()
{
    static uintptr_t address = 0;
    return ResolvedFunction<SetGuiSurfacePositionFunction>(address, kModuleName, "?SetGuiSurfacePosition@IGfxEngine@@QAG_NHHH@Z");
}

BeginWriteToSurfaceFunction BeginWriteToSurface()
{
    static uintptr_t address = 0;
    return ResolvedFunction<BeginWriteToSurfaceFunction>(address, kModuleName, "?BeginWriteToSurface@IGfxEngine@@QAGPAGHAAI@Z");
}

EndWriteToSurfaceFunction EndWriteToSurface()
{
    static uintptr_t address = 0;
    return ResolvedFunction<EndWriteToSurfaceFunction>(address, kModuleName, "?EndWriteToSurface@IGfxEngine@@QAG_NH@Z");
}

GetClosestMapPointFunction GetClosestMapPoint()
{
    static uintptr_t address = 0;
    return ResolvedFunction<GetClosestMapPointFunction>(address, kModuleName, "?GetClosestMapPoint@IGfxEngine@@QAGHHHAAH0@Z");
}

SetGfxLayerAccessFunction SetGfxLayerAccess()
{
    static uintptr_t address = 0;
    return ResolvedFunction<SetGfxLayerAccessFunction>(address, kModuleName, "?SetGfxLayerAccess@IGfxEngine@@QAGXHPAUT_GFX_MAP_ELEMENT@@@Z");
}

SetMiniMapColorCallbackFunction SetMiniMapColorCallback()
{
    static uintptr_t address = 0;
    return ResolvedFunction<SetMiniMapColorCallbackFunction>(address, kModuleName, "?SetMiniMapColorCallback@IGfxEngine@@QAGXP6IPAUSGfxColor@@I@Z@Z");
}

SetObjectLayerAccessFunction SetObjectLayerAccess()
{
    static uintptr_t address = 0;
    return ResolvedFunction<SetObjectLayerAccessFunction>(address, kModuleName, "?SetObjectLayerAccess@IGfxEngine@@QAGXP6IPAUSGfxObjectInfo@@IH@ZPAG1@Z");
}

SetOwnerIDCallbackFunction SetOwnerIDCallback()
{
    static uintptr_t address = 0;
    return ResolvedFunction<SetOwnerIDCallbackFunction>(address, kModuleName, "?SetOwnerIDCallback@IGfxEngine@@QAGXP6IHH@Z@Z");
}

RenderFrameFunction RenderFrame()
{
    static uintptr_t address = 0;
    return ResolvedFunction<RenderFrameFunction>(address, kModuleName, "?RenderFrame@IGfxEngine@@QAG_N_N0@Z");
}

GetPlayerColorFunction GetPlayerColor()
{
    static uintptr_t address = 0;
    return ResolvedFunction<GetPlayerColorFunction>(address, kModuleName, "?GetPlayerColor@IGfxEngine@@QAG_NHAAUSGfxColor@@@Z");
}

ShowFrameFunction ShowFrame()
{
    static uintptr_t address = 0;
    return ResolvedFunction<ShowFrameFunction>(address, kModuleName, "?ShowFrame@IGfxEngine@@QAG_NXZ");
}

FixCursorFunction FixCursor()
{
    static uintptr_t address = 0;
    return ResolvedFunction<FixCursorFunction>(address, kModuleName, "?FixCursor@IGfxEngine@@QAGX_N0@Z");
}

EnableMiniMapFunction EnableMiniMap()
{
    static uintptr_t address = 0;
    return ResolvedFunction<EnableMiniMapFunction>(address, kModuleName, "?EnableMiniMap@IGfxEngine@@QAG_N_NHHPAUHWND__@@@Z");
}

ForceMiniMapRefreshFunction ForceMiniMapRefresh()
{
    static uintptr_t address = 0;
    return ResolvedFunction<ForceMiniMapRefreshFunction>(address, kModuleName, "?ForceMiniMapRefresh@IGfxEngine@@QAGXXZ");
}

SetWindowPositionFunction SetWindowPosition()
{
    static uintptr_t address = 0;
    return ResolvedFunction<SetWindowPositionFunction>(address, kModuleName, "?SetWindowPosition@IGfxEngine@@QAGXHH@Z");
}

GetGfxInterfaceVersionFunction GetGfxInterfaceVersion()
{
    static uintptr_t address = 0;
    return ResolvedFunction<GetGfxInterfaceVersionFunction>(address, kModuleName, "?GetGfxInterfaceVersion@@YGIXZ");
}

IGfxEngineConstructorFunction IGfxEngineConstructor()
{
    static uintptr_t address = 0;
    return ResolvedFunction<IGfxEngineConstructorFunction>(address, kModuleName, "??0IGfxEngine@@QAE@XZ");
}

SetCameraModeFunction SetCameraMode()
{
    static uintptr_t address = 0;
    return ResolvedFunction<SetCameraModeFunction>(address, kModuleName, "?SetCameraMode@IGfxEngine@@QAGXH@Z");
}

SetTickCounterFunction SetTickCounterAddress()
{
    static uintptr_t address = 0;
    return ResolvedFunction<SetTickCounterFunction>(address, kModuleName, "?SetTickCounterAdress@IGfxEngine@@QAGXPAI@Z");
}

InitEngineFunction InitEngine()
{
    static uintptr_t address = 0;
    return ResolvedFunction<InitEngineFunction>(address, kModuleName, "?InitEngine@IGfxEngine@@QAG_NUSGfxRenderConfiguration@@_NAAH22@Z");
}

SetVisibilityOfGuiSurfaceFunction SetVisibilityOfGuiSurface()
{
    static uintptr_t address = 0;
    return ResolvedFunction<SetVisibilityOfGuiSurfaceFunction>(address, kModuleName, "?SetVisibilityOfGuiSurface@IGfxEngine@@QAG_NH_N@Z");
}

IGfxEngineDestructorFunction IGfxEngineDestructor()
{
    static uintptr_t address = 0;
    return ResolvedFunction<IGfxEngineDestructorFunction>(address, kModuleName, "??1IGfxEngine@@QAE@XZ");
}

Use4444PalettesFunction Use4444Palettes()
{
    static uintptr_t address = 0;
    return ResolvedFunction<Use4444PalettesFunction>(address, kModuleName, "?Use4444Palettes@IGfxEngine@@QAG_NXZ");
}

SetScrollOffsetsFunction SetScrollOffsets()
{
    static uintptr_t address = 0;
    return ResolvedFunction<SetScrollOffsetsFunction>(address, kModuleName, "?SetScrollOffsets@IGfxEngine@@QAGXHH@Z");
}

GetOutputSizeFunction GetOutputHeight()
{
    static uintptr_t address = 0;
    return ResolvedFunction<GetOutputSizeFunction>(address, kModuleName, "?GetOutputHeight@IGfxEngine@@QAGHXZ");
}

GetOutputSizeFunction GetOutputWidth()
{
    static uintptr_t address = 0;
    return ResolvedFunction<GetOutputSizeFunction>(address, kModuleName, "?GetOutputWidth@IGfxEngine@@QAGHXZ");
}

GetGfxModeFunction GetGfxMode()
{
    static uintptr_t address = 0;
    return ResolvedFunction<GetGfxModeFunction>(address, kModuleName, "?GetGfxMode@IGfxEngine@@QAGHXZ");
}

SetReloadCallbackFunction SetReloadCallback()
{
    static uintptr_t address = 0;
    return ResolvedFunction<SetReloadCallbackFunction>(address, kModuleName, "?SetReloadCallback@IGfxEngine@@QAGXP6GPAXH_N0@Z@Z");
}

SetIndexBorderstoneFunction SetIndexBorderstone()
{
    static uintptr_t address = 0;
    return ResolvedFunction<SetIndexBorderstoneFunction>(address, kModuleName, "?SetIndexBorderstone@IGfxEngine@@QAGXHH@Z");
}

PutLandscapeObjectFunction PutLandscapeObject()
{
    static uintptr_t address = 0;
    return ResolvedFunction<PutLandscapeObjectFunction>(address, kModuleName, "?PutLandscapeObject@IGfxEngine@@QAG_NHPAX0@Z");
}

PutAccessoryIconFunction PutAccessoryIcon()
{
    static uintptr_t address = 0;
    return ResolvedFunction<PutAccessoryIconFunction>(address, kModuleName, "?PutAccessoryIcon@IGfxEngine@@QAG_NHPAX0@Z");
}

IsGuiModeFunction IsGuiMode()
{
    static uintptr_t address = 0;
    return ResolvedFunction<IsGuiModeFunction>(address, kModuleName, "?IsGuiMode@IGfxEngine@@QAG_NXZ");
}

/* IGfxEngine::SetIndexWave1 to SetIndexWave16 (their exports differ only in the number) */
SetIndexWaveFunction SetIndexWave(int32_t waveNumber)
{
    static constexpr const char *kExportNames[16] = {
        "?SetIndexWave1@IGfxEngine@@QAGXHH@Z",  "?SetIndexWave2@IGfxEngine@@QAGXHH@Z",  "?SetIndexWave3@IGfxEngine@@QAGXHH@Z",
        "?SetIndexWave4@IGfxEngine@@QAGXHH@Z",  "?SetIndexWave5@IGfxEngine@@QAGXHH@Z",  "?SetIndexWave6@IGfxEngine@@QAGXHH@Z",
        "?SetIndexWave7@IGfxEngine@@QAGXHH@Z",  "?SetIndexWave8@IGfxEngine@@QAGXHH@Z",  "?SetIndexWave9@IGfxEngine@@QAGXHH@Z",
        "?SetIndexWave10@IGfxEngine@@QAGXHH@Z", "?SetIndexWave11@IGfxEngine@@QAGXHH@Z", "?SetIndexWave12@IGfxEngine@@QAGXHH@Z",
        "?SetIndexWave13@IGfxEngine@@QAGXHH@Z", "?SetIndexWave14@IGfxEngine@@QAGXHH@Z", "?SetIndexWave15@IGfxEngine@@QAGXHH@Z",
        "?SetIndexWave16@IGfxEngine@@QAGXHH@Z",
    };
    static uintptr_t addresses[16] = {};
    const int32_t slot = waveNumber - 1;
    return ResolvedFunction<SetIndexWaveFunction>(addresses[slot], kModuleName, kExportNames[slot]);
}

} // namespace editor::imports::gfxengine
