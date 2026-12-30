/* IGfxEngineImports.h - the DLL's own import slots of GfxEngine.dll (main/imports/gfxengine.def), which IGfxEngine calls
 * through. S4R_GfxInstallHooks redirects them to the rebuilt functions together with the game's import slots. */
#ifndef S4R_ENGINE_IGFXENGINEIMPORTS_H
#define S4R_ENGINE_IGFXENGINEIMPORTS_H

#include "msvc6.h"

S4R_IMPORT_SLOT(gfx_SetIndexWave7);
S4R_IMPORT_SLOT(gfx_SetIndexWave8);
S4R_IMPORT_SLOT(gfx_SetIndexWave4);
S4R_IMPORT_SLOT(gfx_SetIndexWave3);
S4R_IMPORT_SLOT(gfx_SetIndexWave2);
S4R_IMPORT_SLOT(gfx_SetIndexWave9);
S4R_IMPORT_SLOT(gfx_SetIndexWave10);
S4R_IMPORT_SLOT(gfx_SetIndexWave11);
S4R_IMPORT_SLOT(gfx_SetIndexWave12);
S4R_IMPORT_SLOT(gfx_SetIndexWave13);
S4R_IMPORT_SLOT(gfx_SetIndexWave6);
S4R_IMPORT_SLOT(gfx_SetIndexWave5);
S4R_IMPORT_SLOT(gfx_SetIndexWave1);
S4R_IMPORT_SLOT(gfx_EnableVideoMode);
S4R_IMPORT_SLOT(gfx_EnableMiniMap);
S4R_IMPORT_SLOT(gfx_SetCameraMode);
S4R_IMPORT_SLOT(gfx_GetGfxMode);
S4R_IMPORT_SLOT(gfx_SetTriangleSize);
S4R_IMPORT_SLOT(gfx_SetScrollOffsets);
S4R_IMPORT_SLOT(gfx_FixCursor);
S4R_IMPORT_SLOT(gfx_DrawRectangle);
S4R_IMPORT_SLOT(gfx_ConvertRgbToHicol);
S4R_IMPORT_SLOT(gfx_SetGfxLayerAccess);
S4R_IMPORT_SLOT(gfx_SetObjectLayerAccess);
S4R_IMPORT_SLOT(gfx_SetMiniMapColorCallback);
S4R_IMPORT_SLOT(gfx_SetIconCallbacks);
S4R_IMPORT_SLOT(gfx_SetTickCounterAdress);
S4R_IMPORT_SLOT(gfx_RenderFrame);
S4R_IMPORT_SLOT(gfx_ShowFrame);
S4R_IMPORT_SLOT(gfx_SetIndexWave14);
S4R_IMPORT_SLOT(gfx_SetIndexWave15);
S4R_IMPORT_SLOT(gfx_SetIndexWave16);
S4R_IMPORT_SLOT(gfx_SetIndexBorderstone);
S4R_IMPORT_SLOT(gfx_PutLandscapeObject);
S4R_IMPORT_SLOT(gfx_PutAccessoryIcon);
S4R_IMPORT_SLOT(gfx_SetWindowPosition);
S4R_IMPORT_SLOT(gfx_RebuildRenderEnvironment);
S4R_IMPORT_SLOT(gfx_GetPlayerColor);
S4R_IMPORT_SLOT(gfx_EndWriteToVideoSurface);
S4R_IMPORT_SLOT(gfx_IsResolutionPossible);
S4R_IMPORT_SLOT(gfx_GetRenderHeight);
S4R_IMPORT_SLOT(gfx_SetGfxObject);
S4R_IMPORT_SLOT(gfx_SetCursorShape);
S4R_IMPORT_SLOT(gfx_GetCursorShape);
S4R_IMPORT_SLOT(gfx_GetCurrentZoomFactor);
S4R_IMPORT_SLOT(gfx_Use4444Palettes);
S4R_IMPORT_SLOT(gfx_EnableCameraWindow);
S4R_IMPORT_SLOT(gfx_SetCameraTriangleSize);
S4R_IMPORT_SLOT(gfx_SetFoggingUpdateMode);
S4R_IMPORT_SLOT(gfx_SetFoggingRange);
S4R_IMPORT_SLOT(gfx_SetFoggingFadingStep);
S4R_IMPORT_SLOT(gfx_CheckRenderConfiguration);
S4R_IMPORT_SLOT(gfx_SetReloadCallback);
S4R_IMPORT_SLOT(gfx_SetOwnerIDCallback);
S4R_IMPORT_SLOT(gfx_InitEngine);
S4R_IMPORT_SLOT(gfx_GetGfxInterfaceVersion);
S4R_IMPORT_SLOT(gfx_ctor);
S4R_IMPORT_SLOT(gfx_IsGuiMode);
S4R_IMPORT_SLOT(gfx_SetVisibilityOfGuiSurface);
S4R_IMPORT_SLOT(gfx_dtor);
S4R_IMPORT_SLOT(gfx_IsGfxEngineRebuilded);
S4R_IMPORT_SLOT(gfx_CanChangeGround);
S4R_IMPORT_SLOT(gfx_BeginWriteToVideoSurface);
S4R_IMPORT_SLOT(gfx_SetEffectSystemInterfacePtr);
S4R_IMPORT_SLOT(gfx_ConvertMapPositionToWorldScreenOffsets);
S4R_IMPORT_SLOT(gfx_SetCameraViewPosition);
S4R_IMPORT_SLOT(gfx_GetGuiSurfaceDC);
S4R_IMPORT_SLOT(gfx_UpdateWorldPositionCell);
S4R_IMPORT_SLOT(gfx_ReleaseGuiSurfaceDC);
S4R_IMPORT_SLOT(gfx_DestroyGuiSurface);
S4R_IMPORT_SLOT(gfx_CreateGuiSurface);
S4R_IMPORT_SLOT(gfx_GetOutputWidth);
S4R_IMPORT_SLOT(gfx_ShowCachePage);
S4R_IMPORT_SLOT(gfx_SetDarkLand);
S4R_IMPORT_SLOT(gfx_GetClosestMapPoint);
S4R_IMPORT_SLOT(gfx_UpdateWorldPositionXY);
S4R_IMPORT_SLOT(gfx_GetOutputHeight);
S4R_IMPORT_SLOT(gfx_GetScreenOffsetsByMapIndices);
S4R_IMPORT_SLOT(gfx_EnableIconLayer);

#endif
