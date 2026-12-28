/* engine/IGfxEngine.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_IGFXENGINE_HPP
#define S4R_IGFXENGINE_HPP

#include "engine/CursorShape.hpp"
#include "msvc6.h"
#include "ScreenMode.hpp"
#include "engine/GfxGuiSurfaceDescription.hpp"
#include "engine/GraphicsFlags.hpp"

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
    static IGfxEngine *&Current() { return GAME_VAR(IGfxEngine *, EXE_ADDRESS(0x00A32A08)); }
    /* IGfxEngine::EnableCameraWindow (0x005C11B4, stdcall member; ?EnableCameraWindow@IGfxEngine@@QAG_N_NHHHH@Z): the camera
       window on or off, with its rectangle */
    bool EnableCameraWindow(bool enable, int x, int y, int width, int height)
    {
        return ((bool (CC_STDCALL *)(IGfxEngine *, bool, int, int, int, int))IAT_PTR(EXE_ADDRESS(0x005C11B4)))(this, enable, x, y, width, height);
    }
    /* IGfxEngine::SetCameraTriangleSize (0x005C11B8, stdcall member; ?SetCameraTriangleSize@IGfxEngine@@QAGXH@Z) */
    void SetCameraTriangleSize(int size) { ((void (CC_STDCALL *)(IGfxEngine *, int))IAT_PTR(EXE_ADDRESS(0x005C11B8)))(this, size); }
    /* IGfxEngine::ConvertMapPositionToWorldScreenOffsets (0x005C11FC, stdcall member): the screen offsets of the map
       position (x, y) */
    void ConvertMapPositionToWorldScreenOffsets(int x, int y, float &offsetX, float &offsetY)
    {
        ((void (CC_STDCALL *)(IGfxEngine *, int, int, float *, float *))IAT_PTR(EXE_ADDRESS(0x005C11FC)))(this, x, y, &offsetX, &offsetY);
    }
    bool InitEngine(SGfxRenderConfiguration cfg, bool mmx, int &softwareError, int &hardwareError, int &objectHardwareError)
    {
        return ((bool (CC_STDCALL *)(IGfxEngine *, SGfxRenderConfiguration, bool, int *, int *, int *))IAT_PTR(EXE_ADDRESS(0x005C11D4)))(
            this, cfg, mmx, &softwareError, &hardwareError, &objectHardwareError);
    }
    bool RebuildRenderEnvironment(SGfxRenderConfiguration cfg)
    {
        return ((bool (CC_STDCALL *)(IGfxEngine *, SGfxRenderConfiguration))IAT_PTR(EXE_ADDRESS(0x005C118C)))(this, cfg);
    }
    bool CheckRenderConfiguration(SGfxRenderConfiguration cfg)
    {
        return ((bool (CC_STDCALL *)(IGfxEngine *, SGfxRenderConfiguration))IAT_PTR(EXE_ADDRESS(0x005C11C8)))(this, cfg);
    }
    int  GetGfxMode() { return ((int (CC_STDCALL *)(IGfxEngine *))IAT_PTR(EXE_ADDRESS(0x005C113C)))(this); }
    void SetTriangleSize(int size) { ((void (CC_STDCALL *)(IGfxEngine *, int))IAT_PTR(EXE_ADDRESS(0x005C1140)))(this, size); }
    void SetCameraMode(int mode) { ((void (CC_STDCALL *)(IGfxEngine *, int))IAT_PTR(EXE_ADDRESS(0x005C1138)))(this, mode); }
    void SetScrollOffsets(int x, int y) { ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1144)))(this, x, y); }
    int  GetRenderHeight(int height) { return ((int (CC_STDCALL *)(IGfxEngine *, int))IAT_PTR(EXE_ADDRESS(0x005C119C)))(this, height); }
    void SetCameraViewPosition(int x, int y) { ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1200)))(this, x, y); }
    bool EnableMiniMap(bool on, int a, int b, HWND wnd) { return ((bool (CC_STDCALL *)(IGfxEngine *, bool, int, int, HWND))IAT_PTR(EXE_ADDRESS(0x005C1134)))(this, on, a, b, wnd); }
    void SetGfxLayerAccess(int mapSize, void *landscape) { ((void (CC_STDCALL *)(IGfxEngine *, int, void *))IAT_PTR(EXE_ADDRESS(0x005C1154)))(this, mapSize, landscape); }
    void SetObjectLayerAccess(GfxObjectInfoProc proc, uint16_t *objects, uint16_t *layer2)
    {
        ((void (CC_STDCALL *)(IGfxEngine *, GfxObjectInfoProc, uint16_t *, uint16_t *))IAT_PTR(EXE_ADDRESS(0x005C1158)))(this, proc, objects, layer2);
    }
    void SetMiniMapColorCallback(GfxMiniMapColorProc proc) { ((void (CC_STDCALL *)(IGfxEngine *, GfxMiniMapColorProc))IAT_PTR(EXE_ADDRESS(0x005C115C)))(this, proc); }
    void SetIconCallbacks(GfxIconSelectProc select, GfxIconGetProc get)
    {
        ((void (CC_STDCALL *)(IGfxEngine *, GfxIconSelectProc, GfxIconGetProc))IAT_PTR(EXE_ADDRESS(0x005C1160)))(this, select, get);
    }
    void EnableIconLayer(bool on) { ((void (CC_STDCALL *)(IGfxEngine *, bool))IAT_PTR(EXE_ADDRESS(0x005C1234)))(this, on); }
    void SetReloadCallback(GfxReloadProc proc) { ((void (CC_STDCALL *)(IGfxEngine *, GfxReloadProc))IAT_PTR(EXE_ADDRESS(0x005C11CC)))(this, proc); }
    void SetOwnerIDCallback(GfxOwnerIdProc proc) { ((void (CC_STDCALL *)(IGfxEngine *, GfxOwnerIdProc))IAT_PTR(EXE_ADDRESS(0x005C11D0)))(this, proc); }
    bool IsGuiMode() { return ((bool (CC_STDCALL *)(IGfxEngine *))IAT_PTR(EXE_ADDRESS(0x005C11E0)))(this); }
    bool IsResolutionPossible(ScreenMode::Id mode) { return ((bool (CC_STDCALL *)(IGfxEngine *, ScreenMode::Id))IAT_PTR(EXE_ADDRESS(0x005C1198)))(this, mode); }
    void SetCursorShape(bool show, CursorShape shape) { ((void (CC_STDCALL *)(IGfxEngine *, bool, CursorShape))IAT_PTR(EXE_ADDRESS(0x005C11A4)))(this, show, shape); }
    bool RenderFrame(bool a, bool b) { return ((bool (CC_STDCALL *)(IGfxEngine *, bool, bool))IAT_PTR(EXE_ADDRESS(0x005C1168)))(this, a, b); }
    bool ShowFrame() { return ((bool (CC_STDCALL *)(IGfxEngine *))IAT_PTR(EXE_ADDRESS(0x005C116C)))(this); }
    bool EnableVideoMode(bool on) { return ((bool (CC_STDCALL *)(IGfxEngine *, bool))IAT_PTR(EXE_ADDRESS(0x005C1130)))(this, on); }
    /* the surface of the next frame (16 bit) and its pitch; EndWriteToVideoSurface closes it (CStateVideo.cpp) */
    uint16_t *BeginWriteToVideoSurface(unsigned &pitch)
    {
        return ((uint16_t * (CC_STDCALL *)(IGfxEngine *, unsigned *))IAT_PTR(EXE_ADDRESS(0x005C11F4)))(this, &pitch);
    }
    bool EndWriteToVideoSurface() { return ((bool (CC_STDCALL *)(IGfxEngine *))IAT_PTR(EXE_ADDRESS(0x005C1194)))(this); }
    bool IsGfxEngineRebuilded() { return ((bool (CC_STDCALL *)(IGfxEngine *))IAT_PTR(EXE_ADDRESS(0x005C11EC)))(this); }
    CursorShape GetCursorShape() { return ((CursorShape (CC_STDCALL *)(IGfxEngine *))IAT_PTR(EXE_ADDRESS(0x005C11A8)))(this); }
    void FixCursor(bool fix, bool hide) { ((void (CC_STDCALL *)(IGfxEngine *, bool, bool))IAT_PTR(EXE_ADDRESS(0x005C1148)))(this, fix, hide); }
    void DrawRectangle(RECT *rect, uint16_t color) { ((void (CC_STDCALL *)(IGfxEngine *, RECT *, uint16_t))IAT_PTR(EXE_ADDRESS(0x005C114C)))(this, rect, color); }
    /* static: the screen offset of a map position (0x5C1230: GetScreenOffsetsByMapIndices, the output coordinates by reference) */
    static int GetScreenOffsetsByMapIndices(int x, int y, int &offX, int &offY) { return ((int (CC_STDCALL *)(int, int, int *, int *))IAT_PTR(EXE_ADDRESS(0x005C1230)))(x, y, &offX, &offY); }
    int  GetOutputWidth() { return ((int (CC_STDCALL *)(IGfxEngine *))IAT_PTR(EXE_ADDRESS(0x005C1218)))(this); }
    int  GetOutputHeight() { return ((int (CC_STDCALL *)(IGfxEngine *))IAT_PTR(EXE_ADDRESS(0x005C122C)))(this); }
    int  GetClosestMapPoint(int x, int y, int &mapX, int &mapY)
    {
        return ((int (CC_STDCALL *)(IGfxEngine *, int, int, int *, int *))IAT_PTR(EXE_ADDRESS(0x005C1224)))(this, x, y, &mapX, &mapY);
    }
    static uint16_t ConvertRgbToHicol(int r, int g, int b) { return ((uint16_t (CC_STDCALL *)(int, int, int))IAT_PTR(EXE_ADDRESS(0x005C1150)))(r, g, b); }
    /* GUI surfaces (stdcall members of GfxEngine.dll; the slideshow, CStateSlideshow.cpp) */
    int  CreateGuiSurface(GfxGuiSurfaceDescription *desc) { return ((int (CC_STDCALL *)(IGfxEngine *, GfxGuiSurfaceDescription *))IAT_PTR(EXE_ADDRESS(0x005C1214)))(this, desc); }
    bool SetVisibilityOfGuiSurface(int surface, bool visible) { return ((bool (CC_STDCALL *)(IGfxEngine *, int, bool))IAT_PTR(EXE_ADDRESS(0x005C11E4)))(this, surface, visible); }
    bool DestroyGuiSurface(int surface) { return ((bool (CC_STDCALL *)(IGfxEngine *, int))IAT_PTR(EXE_ADDRESS(0x005C1210)))(this, surface); }
    bool GetGuiSurfaceDC(int surface, HDC *dc) { return ((bool (CC_STDCALL *)(IGfxEngine *, int, HDC *))IAT_PTR(EXE_ADDRESS(0x005C1204)))(this, surface, dc); }
    bool ReleaseGuiSurfaceDC(int surface, HDC dc) { return ((bool (CC_STDCALL *)(IGfxEngine *, int, HDC))IAT_PTR(EXE_ADDRESS(0x005C120C)))(this, surface, dc); }
    /* 0x5C1164: the address of the tick counter the engine reads (NULL: none) */
    void SetTickCounterAdress(uint32_t *counter) { ((void (CC_STDCALL *)(IGfxEngine *, uint32_t *))IAT_PTR(EXE_ADDRESS(0x005C1164)))(this, counter); }
    /* the fog of the map (CFogging): the update mode, the row range and the fading step (stdcall members) */
    void SetFoggingUpdateMode(int mode) { ((void (CC_STDCALL *)(IGfxEngine *, int))IAT_PTR(EXE_ADDRESS(0x005C11BC)))(this, mode); }
    void SetFoggingRange(int firstRow, int lastRow) { ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C11C0)))(this, firstRow, lastRow); }
    void SetFoggingFadingStep(int step) { ((void (CC_STDCALL *)(IGfxEngine *, int))IAT_PTR(EXE_ADDRESS(0x005C11C4)))(this, step); }
    /* the index ranges of the animated waves 1..16 and of the boundary stones (0x5C10FC..0x5C117C): first index, count */
    void SetIndexWave(int wave, int first, int count)
    {
        switch (wave) {
        case 1: ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C112C)))(this, first, count); break;
        case 2: ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C110C)))(this, first, count); break;
        case 3: ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1108)))(this, first, count); break;
        case 4: ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1104)))(this, first, count); break;
        case 5: ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1128)))(this, first, count); break;
        case 6: ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1124)))(this, first, count); break;
        case 7: ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C10FC)))(this, first, count); break;
        case 8: ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1100)))(this, first, count); break;
        case 9: ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1110)))(this, first, count); break;
        case 10: ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1114)))(this, first, count); break;
        case 11: ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1118)))(this, first, count); break;
        case 12: ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C111C)))(this, first, count); break;
        case 13: ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1120)))(this, first, count); break;
        case 14: ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1170)))(this, first, count); break;
        case 15: ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1174)))(this, first, count); break;
        case 16: ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1178)))(this, first, count); break;
        default: break;
        }
    }
    void SetIndexBorderstone(int first, int count) { ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C117C)))(this, first, count); }
    /* the dark land flag of the cell x, y (0x5C1220); the flag word is passed on as the caller has it (the export reads a bool) */
    void SetDarkLand(int x, int y, uint32_t flag) { ((void (CC_STDCALL *)(IGfxEngine *, int, int, uint32_t))IAT_PTR(EXE_ADDRESS(0x005C1220)))(this, x, y, flag); }
    /* the cache page shown with the frame (0x5C121C) */
    void ShowCachePage(int page, int frame) { ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C121C)))(this, page, frame); }
    /* the colour of a player (0x5C1190); the RGB words go to rgb[0..2] */
    bool GetPlayerColor(int player, uint32_t *rgb) { return ((bool (CC_STDCALL *)(IGfxEngine *, int, uint32_t *))IAT_PTR(EXE_ADDRESS(0x005C1190)))(this, player, rgb); }
    /* the landscape and accessory objects of the image cache (CGfxManager) */
    bool PutLandscapeObject(int id, void *image, void *palette) { return ((bool (CC_STDCALL *)(IGfxEngine *, int, void *, void *))IAT_PTR(EXE_ADDRESS(0x005C1180)))(this, id, image, palette); }
    bool PutAccessoryIcon(int id, void *image, void *palette) { return ((bool (CC_STDCALL *)(IGfxEngine *, int, void *, void *))IAT_PTR(EXE_ADDRESS(0x005C1184)))(this, id, image, palette); }
    bool Use4444Palettes() { return ((bool (CC_STDCALL *)(IGfxEngine *))IAT_PTR(EXE_ADDRESS(0x005C11B0)))(this); }
    float GetCurrentZoomFactor() { return ((float (CC_STDCALL *)(IGfxEngine *))IAT_PTR(EXE_ADDRESS(0x005C11AC)))(this); }
    /* the graphics object of the cursor marker (the pointer, or NULL to clear it) */
    void SetGfxObject(void *object) { ((void (CC_STDCALL *)(IGfxEngine *, void *))IAT_PTR(EXE_ADDRESS(0x005C11A0)))(this, object); }
    /* the effect system of the engine (NULL to clear it) */
    void SetEffectSystemInterfacePtr(void *effects) { ((void (CC_STDCALL *)(IGfxEngine *, void *))IAT_PTR(EXE_ADDRESS(0x005C11F8)))(this, effects); }
    /* whether the ground of the column x, row y may change to z (0x5C11F0) */
    bool CanChangeGround(int x, int y, int z) { return ((bool (CC_STDCALL *)(IGfxEngine *, int, int, int))IAT_PTR(EXE_ADDRESS(0x005C11F0)))(this, x, y, z); }
    /* the world position update of one cell (0x5C1208) and of x and y (0x5C1228) */
    void UpdateWorldPosition(int cell) { ((void (CC_STDCALL *)(IGfxEngine *, int))IAT_PTR(EXE_ADDRESS(0x005C1208)))(this, cell); }
    void UpdateWorldPosition(int x, int y) { ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1228)))(this, x, y); }
};
}
#define IGfxEngine_dtor ((void (CC_THISCALL *)(engine::IGfxEngine *))IAT_PTR(EXE_ADDRESS(0x005C11E8)))
#define IGfxEngine_ctor ((engine::IGfxEngine * (CC_THISCALL *)(void *))IAT_PTR(EXE_ADDRESS(0x005C11DC)))
#define GetGfxInterfaceVersion ((unsigned (CC_STDCALL *)(void))IAT_PTR(EXE_ADDRESS(0x005C11D8)))
#define GFX_INTERFACE_VERSION 0xE5

#endif
