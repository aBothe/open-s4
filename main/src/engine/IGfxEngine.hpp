/* engine/IGfxEngine.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_IGFXENGINE_HPP
#define S4R_IGFXENGINE_HPP

#include "engine/CursorShape.hpp"
#include "msvc6.h"
#include "ScreenMode.hpp"
#include "engine/GfxGuiSurfaceDescription.hpp"
#include "engine/GraphicsFlags.hpp"
#include "engine/IGfxEngineImports.h"

/* SGfxRenderConfiguration of GfxEngine.dll, passed by value; the game keeps it at 0x7B9398 (CGameStateHandler_Render.cpp) */
namespace engine {
struct SGfxRenderConfiguration {
    uint8_t  f00;        /* always 0 */
    bool     fullscreen;
    bool     guiMode;    /* the 800x600 menus (no game running) */
    bool     isNT4;
    GraphicsFlags flags;
    ScreenMode::Id mode; /* ScreenMode::Of gives its size */
    HWND     hwnd;
    int      width, height;
    int      x, y;       /* client origin on the screen */
    int      f20, f24;   /* always 0 */

    /* HasGraphicsFlag and WithGraphicsFlag (GraphicsFlags.hpp) on flags */
    bool Has(GraphicsFlags f) const { return HasGraphicsFlag(flags, f); }
    void Set(GraphicsFlags f, bool on) { flags = WithGraphicsFlag(flags, f, on); }
};
}
static_assert(sizeof(engine::SGfxRenderConfiguration) == 0x28, "SGfxRenderConfiguration");
struct SGfxColor;
struct SGfxObjectInfo;
typedef SGfxObjectInfo *(CC_FASTCALL *GfxObjectInfoProc)(unsigned id, int unused);
typedef SGfxColor *(CC_FASTCALL *GfxMiniMapColorProc)(unsigned cell);
typedef void(CC_FASTCALL *GfxIconSelectProc)(int list);
typedef uint8_t(CC_FASTCALL *GfxIconGetProc)(unsigned key);
typedef int(CC_FASTCALL *GfxOwnerIdProc)(int cell);
typedef void *(CC_STDCALL *GfxReloadProc)(int what, bool a, bool b);

namespace engine {
class IGfxEngine {
public:
    /* g_pGfxEngine (0xA32A08): the pointer variable of the graphics engine object (reference: the game assigns it) */
    static IGfxEngine * &Current() { static IGfxEngine *value{}; return value; } /* 0xA32A08 */
    /* IGfxEngine::EnableCameraWindow (0x005C11B4, stdcall member; ?EnableCameraWindow@IGfxEngine@@QAG_N_NHHHH@Z): the camera
       window on or off, with its rectangle */
    bool EnableCameraWindow(bool enable, int x, int y, int width, int height)
    {
        return ((bool (CC_STDCALL *)(IGfxEngine *, bool, int, int, int, int))s4r_slot_gfx_EnableCameraWindow)(this, enable, x, y, width, height);
    }
    /* IGfxEngine::SetCameraTriangleSize (0x005C11B8, stdcall member; ?SetCameraTriangleSize@IGfxEngine@@QAGXH@Z) */
    void SetCameraTriangleSize(int size) { ((void (CC_STDCALL *)(IGfxEngine *, int))s4r_slot_gfx_SetCameraTriangleSize)(this, size); }
    /* IGfxEngine::ConvertMapPositionToWorldScreenOffsets (0x005C11FC, stdcall member): the screen offsets of the map
       position (x, y) */
    void ConvertMapPositionToWorldScreenOffsets(int x, int y, float &offsetX, float &offsetY)
    {
        ((void (CC_STDCALL *)(IGfxEngine *, int, int, float *, float *))s4r_slot_gfx_ConvertMapPositionToWorldScreenOffsets)(this, x, y, &offsetX, &offsetY);
    }
    bool InitEngine(SGfxRenderConfiguration cfg, bool mmx, int &softwareError, int &hardwareError, int &objectHardwareError)
    {
        return ((bool (CC_STDCALL *)(IGfxEngine *, SGfxRenderConfiguration, bool, int *, int *, int *))s4r_slot_gfx_InitEngine)(
            this, cfg, mmx, &softwareError, &hardwareError, &objectHardwareError);
    }
    bool RebuildRenderEnvironment(SGfxRenderConfiguration cfg)
    {
        return ((bool (CC_STDCALL *)(IGfxEngine *, SGfxRenderConfiguration))s4r_slot_gfx_RebuildRenderEnvironment)(this, cfg);
    }
    bool CheckRenderConfiguration(SGfxRenderConfiguration cfg)
    {
        return ((bool (CC_STDCALL *)(IGfxEngine *, SGfxRenderConfiguration))s4r_slot_gfx_CheckRenderConfiguration)(this, cfg);
    }
    int  GetGfxMode() { return ((int (CC_STDCALL *)(IGfxEngine *))s4r_slot_gfx_GetGfxMode)(this); }
    void SetTriangleSize(int size) { ((void (CC_STDCALL *)(IGfxEngine *, int))s4r_slot_gfx_SetTriangleSize)(this, size); }
    void SetCameraMode(int mode) { ((void (CC_STDCALL *)(IGfxEngine *, int))s4r_slot_gfx_SetCameraMode)(this, mode); }
    void SetScrollOffsets(int x, int y) { ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetScrollOffsets)(this, x, y); }
    int  GetRenderHeight(int height) { return ((int (CC_STDCALL *)(IGfxEngine *, int))s4r_slot_gfx_GetRenderHeight)(this, height); }
    void SetCameraViewPosition(int x, int y) { ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetCameraViewPosition)(this, x, y); }
    bool EnableMiniMap(bool on, int a, int b, HWND wnd) { return ((bool (CC_STDCALL *)(IGfxEngine *, bool, int, int, HWND))s4r_slot_gfx_EnableMiniMap)(this, on, a, b, wnd); }
    void SetGfxLayerAccess(int mapSize, void *landscape) { ((void (CC_STDCALL *)(IGfxEngine *, int, void *))s4r_slot_gfx_SetGfxLayerAccess)(this, mapSize, landscape); }
    void SetObjectLayerAccess(GfxObjectInfoProc proc, uint16_t *objects, uint16_t *layer2)
    {
        ((void (CC_STDCALL *)(IGfxEngine *, GfxObjectInfoProc, uint16_t *, uint16_t *))s4r_slot_gfx_SetObjectLayerAccess)(this, proc, objects, layer2);
    }
    void SetMiniMapColorCallback(GfxMiniMapColorProc proc) { ((void (CC_STDCALL *)(IGfxEngine *, GfxMiniMapColorProc))s4r_slot_gfx_SetMiniMapColorCallback)(this, proc); }
    void SetIconCallbacks(GfxIconSelectProc select, GfxIconGetProc get)
    {
        ((void (CC_STDCALL *)(IGfxEngine *, GfxIconSelectProc, GfxIconGetProc))s4r_slot_gfx_SetIconCallbacks)(this, select, get);
    }
    void EnableIconLayer(bool on) { ((void (CC_STDCALL *)(IGfxEngine *, bool))s4r_slot_gfx_EnableIconLayer)(this, on); }
    void SetReloadCallback(GfxReloadProc proc) { ((void (CC_STDCALL *)(IGfxEngine *, GfxReloadProc))s4r_slot_gfx_SetReloadCallback)(this, proc); }
    void SetOwnerIDCallback(GfxOwnerIdProc proc) { ((void (CC_STDCALL *)(IGfxEngine *, GfxOwnerIdProc))s4r_slot_gfx_SetOwnerIDCallback)(this, proc); }
    bool IsGuiMode() { return ((bool (CC_STDCALL *)(IGfxEngine *))s4r_slot_gfx_IsGuiMode)(this); }
    bool IsResolutionPossible(ScreenMode::Id mode) { return ((bool (CC_STDCALL *)(IGfxEngine *, ScreenMode::Id))s4r_slot_gfx_IsResolutionPossible)(this, mode); }
    void SetCursorShape(bool show, CursorShape shape) { ((void (CC_STDCALL *)(IGfxEngine *, bool, CursorShape))s4r_slot_gfx_SetCursorShape)(this, show, shape); }
    bool RenderFrame(bool a, bool b) { return ((bool (CC_STDCALL *)(IGfxEngine *, bool, bool))s4r_slot_gfx_RenderFrame)(this, a, b); }
    bool ShowFrame() { return ((bool (CC_STDCALL *)(IGfxEngine *))s4r_slot_gfx_ShowFrame)(this); }
    bool EnableVideoMode(bool on) { return ((bool (CC_STDCALL *)(IGfxEngine *, bool))s4r_slot_gfx_EnableVideoMode)(this, on); }
    /* the surface of the next frame (16 bit) and its pitch; EndWriteToVideoSurface closes it (CStateVideo.cpp) */
    uint16_t *BeginWriteToVideoSurface(unsigned &pitch)
    {
        return ((uint16_t * (CC_STDCALL *)(IGfxEngine *, unsigned *))s4r_slot_gfx_BeginWriteToVideoSurface)(this, &pitch);
    }
    bool EndWriteToVideoSurface() { return ((bool (CC_STDCALL *)(IGfxEngine *))s4r_slot_gfx_EndWriteToVideoSurface)(this); }
    bool IsGfxEngineRebuilded() { return ((bool (CC_STDCALL *)(IGfxEngine *))s4r_slot_gfx_IsGfxEngineRebuilded)(this); }
    CursorShape GetCursorShape() { return ((CursorShape (CC_STDCALL *)(IGfxEngine *))s4r_slot_gfx_GetCursorShape)(this); }
    void FixCursor(bool fix, bool hide) { ((void (CC_STDCALL *)(IGfxEngine *, bool, bool))s4r_slot_gfx_FixCursor)(this, fix, hide); }
    void DrawRectangle(RECT *rect, uint16_t color) { ((void (CC_STDCALL *)(IGfxEngine *, RECT *, uint16_t))s4r_slot_gfx_DrawRectangle)(this, rect, color); }
    /* static: the screen offset of a map position (0x5C1230: GetScreenOffsetsByMapIndices, the output coordinates by reference) */
    static int GetScreenOffsetsByMapIndices(int x, int y, int &offX, int &offY) { return ((int (CC_STDCALL *)(int, int, int *, int *))s4r_slot_gfx_GetScreenOffsetsByMapIndices)(x, y, &offX, &offY); }
    int  GetOutputWidth() { return ((int (CC_STDCALL *)(IGfxEngine *))s4r_slot_gfx_GetOutputWidth)(this); }
    int  GetOutputHeight() { return ((int (CC_STDCALL *)(IGfxEngine *))s4r_slot_gfx_GetOutputHeight)(this); }
    int  GetClosestMapPoint(int x, int y, int &mapX, int &mapY)
    {
        return ((int (CC_STDCALL *)(IGfxEngine *, int, int, int *, int *))s4r_slot_gfx_GetClosestMapPoint)(this, x, y, &mapX, &mapY);
    }
    static uint16_t ConvertRgbToHicol(int r, int g, int b) { return ((uint16_t (CC_STDCALL *)(int, int, int))s4r_slot_gfx_ConvertRgbToHicol)(r, g, b); }
    /* GUI surfaces (stdcall members of GfxEngine.dll; the slideshow, CStateSlideshow.cpp) */
    int  CreateGuiSurface(GfxGuiSurfaceDescription *desc) { return ((int (CC_STDCALL *)(IGfxEngine *, GfxGuiSurfaceDescription *))s4r_slot_gfx_CreateGuiSurface)(this, desc); }
    bool SetVisibilityOfGuiSurface(int surface, bool visible) { return ((bool (CC_STDCALL *)(IGfxEngine *, int, bool))s4r_slot_gfx_SetVisibilityOfGuiSurface)(this, surface, visible); }
    bool DestroyGuiSurface(int surface) { return ((bool (CC_STDCALL *)(IGfxEngine *, int))s4r_slot_gfx_DestroyGuiSurface)(this, surface); }
    bool GetGuiSurfaceDC(int surface, HDC *dc) { return ((bool (CC_STDCALL *)(IGfxEngine *, int, HDC *))s4r_slot_gfx_GetGuiSurfaceDC)(this, surface, dc); }
    bool ReleaseGuiSurfaceDC(int surface, HDC dc) { return ((bool (CC_STDCALL *)(IGfxEngine *, int, HDC))s4r_slot_gfx_ReleaseGuiSurfaceDC)(this, surface, dc); }
    /* 0x5C1164: the address of the tick counter the engine reads (NULL: none) */
    void SetTickCounterAdress(uint32_t *counter) { ((void (CC_STDCALL *)(IGfxEngine *, uint32_t *))s4r_slot_gfx_SetTickCounterAdress)(this, counter); }
    /* the fog of the map (CFogging): the update mode, the row range and the fading step (stdcall members) */
    void SetFoggingUpdateMode(int mode) { ((void (CC_STDCALL *)(IGfxEngine *, int))s4r_slot_gfx_SetFoggingUpdateMode)(this, mode); }
    void SetFoggingRange(int firstRow, int lastRow) { ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetFoggingRange)(this, firstRow, lastRow); }
    void SetFoggingFadingStep(int step) { ((void (CC_STDCALL *)(IGfxEngine *, int))s4r_slot_gfx_SetFoggingFadingStep)(this, step); }
    /* the client origin of the game window on the screen (CSystemEventHandler) */
    void SetWindowPosition(int x, int y) { ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetWindowPosition)(this, x, y); }
    /* the index ranges of the animated waves 1..16 and of the boundary stones (0x5C10FC..0x5C117C): first index, count */
    void SetIndexWave(int wave, int first, int count)
    {
        switch (wave) {
        case 1: ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetIndexWave1)(this, first, count); break;
        case 2: ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetIndexWave2)(this, first, count); break;
        case 3: ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetIndexWave3)(this, first, count); break;
        case 4: ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetIndexWave4)(this, first, count); break;
        case 5: ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetIndexWave5)(this, first, count); break;
        case 6: ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetIndexWave6)(this, first, count); break;
        case 7: ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetIndexWave7)(this, first, count); break;
        case 8: ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetIndexWave8)(this, first, count); break;
        case 9: ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetIndexWave9)(this, first, count); break;
        case 10: ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetIndexWave10)(this, first, count); break;
        case 11: ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetIndexWave11)(this, first, count); break;
        case 12: ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetIndexWave12)(this, first, count); break;
        case 13: ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetIndexWave13)(this, first, count); break;
        case 14: ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetIndexWave14)(this, first, count); break;
        case 15: ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetIndexWave15)(this, first, count); break;
        case 16: ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetIndexWave16)(this, first, count); break;
        default: break;
        }
    }
    void SetIndexBorderstone(int first, int count) { ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_SetIndexBorderstone)(this, first, count); }
    /* the dark land flag of the cell x, y (0x5C1220); the flag word is passed on as the caller has it (the export reads a bool) */
    void SetDarkLand(int x, int y, uint32_t flag) { ((void (CC_STDCALL *)(IGfxEngine *, int, int, uint32_t))s4r_slot_gfx_SetDarkLand)(this, x, y, flag); }
    /* the cache page shown with the frame (0x5C121C) */
    void ShowCachePage(int page, int frame) { ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_ShowCachePage)(this, page, frame); }
    /* the colour of a player (0x5C1190); the RGB words go to rgb[0..2] */
    bool GetPlayerColor(int player, uint32_t *rgb) { return ((bool (CC_STDCALL *)(IGfxEngine *, int, uint32_t *))s4r_slot_gfx_GetPlayerColor)(this, player, rgb); }
    /* the landscape and accessory objects of the image cache (CGfxManager) */
    bool PutLandscapeObject(int id, void *image, void *palette) { return ((bool (CC_STDCALL *)(IGfxEngine *, int, void *, void *))s4r_slot_gfx_PutLandscapeObject)(this, id, image, palette); }
    bool PutAccessoryIcon(int id, void *image, void *palette) { return ((bool (CC_STDCALL *)(IGfxEngine *, int, void *, void *))s4r_slot_gfx_PutAccessoryIcon)(this, id, image, palette); }
    bool Use4444Palettes() { return ((bool (CC_STDCALL *)(IGfxEngine *))s4r_slot_gfx_Use4444Palettes)(this); }
    float GetCurrentZoomFactor() { return ((float (CC_STDCALL *)(IGfxEngine *))s4r_slot_gfx_GetCurrentZoomFactor)(this); }
    /* the graphics object of the cursor marker (the pointer, or NULL to clear it) */
    void SetGfxObject(void *object) { ((void (CC_STDCALL *)(IGfxEngine *, void *))s4r_slot_gfx_SetGfxObject)(this, object); }
    /* the effect system of the engine (NULL to clear it) */
    void SetEffectSystemInterfacePtr(void *effects) { ((void (CC_STDCALL *)(IGfxEngine *, void *))s4r_slot_gfx_SetEffectSystemInterfacePtr)(this, effects); }
    /* whether the ground of the column x, row y may change to z (0x5C11F0) */
    bool CanChangeGround(int x, int y, int z) { return ((bool (CC_STDCALL *)(IGfxEngine *, int, int, int))s4r_slot_gfx_CanChangeGround)(this, x, y, z); }
    /* the world position update of one cell (0x5C1208) and of x and y (0x5C1228) */
    void UpdateWorldPosition(int cell) { ((void (CC_STDCALL *)(IGfxEngine *, int))s4r_slot_gfx_UpdateWorldPositionCell)(this, cell); }
    void UpdateWorldPosition(int x, int y) { ((void (CC_STDCALL *)(IGfxEngine *, int, int))s4r_slot_gfx_UpdateWorldPositionXY)(this, x, y); }
};
}
#define IGfxEngine_dtor ((void (CC_THISCALL *)(engine::IGfxEngine *))s4r_slot_gfx_dtor)
#define IGfxEngine_ctor ((engine::IGfxEngine * (CC_THISCALL *)(void *))s4r_slot_gfx_ctor)
#define GetGfxInterfaceVersion ((unsigned (CC_STDCALL *)(void))s4r_slot_gfx_GetGfxInterfaceVersion)
#define GFX_INTERFACE_VERSION 0xE5

#endif
