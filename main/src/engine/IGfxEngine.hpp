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
/* the graphics engine object; its methods are defined in engine/gfxengine/IGfxEngine.cpp, on RebuiltGfxEngine */
class IGfxEngine {
public:
    /* 0x18C04F80: constructs the engine object in the 0x28 bytes at memory and returns it */
    static IGfxEngine *Construct(void *memory);
    /* 0x18C04FD0: the destructor; the memory is the caller's */
    void Destruct();
    /* 0x18C05210 (?GetGfxInterfaceVersion@@YGIXZ) */
    static unsigned InterfaceVersion();
    /* g_pGfxEngine (0xA32A08): the pointer variable of the graphics engine object (reference: the game assigns it) */
    static IGfxEngine * &Current() { static IGfxEngine *value{}; return value; } /* 0xA32A08 */
    /* IGfxEngine::EnableCameraWindow (0x005C11B4, stdcall member; ?EnableCameraWindow@IGfxEngine@@QAG_N_NHHHH@Z): the camera
       window on or off, with its rectangle */
    bool EnableCameraWindow(bool enable, int x, int y, int width, int height);
    /* IGfxEngine::SetCameraTriangleSize (0x005C11B8, stdcall member; ?SetCameraTriangleSize@IGfxEngine@@QAGXH@Z) */
    void SetCameraTriangleSize(int size);
    /* IGfxEngine::ConvertMapPositionToWorldScreenOffsets (0x005C11FC, stdcall member): the screen offsets of the map
       position (x, y) */
    void ConvertMapPositionToWorldScreenOffsets(int x, int y, float &offsetX, float &offsetY);
    bool InitEngine(SGfxRenderConfiguration cfg, bool mmx, int &softwareError, int &hardwareError, int &objectHardwareError);
    bool RebuildRenderEnvironment(SGfxRenderConfiguration cfg);
    bool CheckRenderConfiguration(SGfxRenderConfiguration cfg);
    int  GetGfxMode();
    void SetTriangleSize(int size);
    void SetCameraMode(int mode);
    void SetScrollOffsets(int x, int y);
    int  GetRenderHeight(int height);
    void SetCameraViewPosition(int x, int y);
    bool EnableMiniMap(bool on, int a, int b, HWND wnd);
    void SetGfxLayerAccess(int mapSize, void *landscape);
    void SetObjectLayerAccess(GfxObjectInfoProc proc, uint16_t *objects, uint16_t *layer2);
    void SetMiniMapColorCallback(GfxMiniMapColorProc proc);
    void SetIconCallbacks(GfxIconSelectProc select, GfxIconGetProc get);
    void EnableIconLayer(bool on);
    void SetReloadCallback(GfxReloadProc proc);
    void SetOwnerIDCallback(GfxOwnerIdProc proc);
    bool IsGuiMode();
    bool IsResolutionPossible(ScreenMode::Id mode);
    void SetCursorShape(bool show, CursorShape shape);
    bool RenderFrame(bool a, bool b);
    bool ShowFrame();
    bool EnableVideoMode(bool on);
    /* the surface of the next frame (16 bit) and its pitch; EndWriteToVideoSurface closes it (CStateVideo.cpp) */
    uint16_t *BeginWriteToVideoSurface(unsigned &pitch);
    bool EndWriteToVideoSurface();
    bool IsGfxEngineRebuilded();
    CursorShape GetCursorShape();
    void FixCursor(bool fix, bool hide);
    void DrawRectangle(RECT *rect, uint16_t color);
    /* static: the screen offset of a map position (0x5C1230: GetScreenOffsetsByMapIndices, the output coordinates by reference) */
    static int GetScreenOffsetsByMapIndices(int x, int y, int &offX, int &offY);
    int  GetOutputWidth();
    int  GetOutputHeight();
    int  GetClosestMapPoint(int x, int y, int &mapX, int &mapY);
    static uint16_t ConvertRgbToHicol(int r, int g, int b);
    /* GUI surfaces (stdcall members of GfxEngine.dll; the slideshow, CStateSlideshow.cpp) */
    int  CreateGuiSurface(GfxGuiSurfaceDescription *desc);
    bool SetVisibilityOfGuiSurface(int surface, bool visible);
    bool DestroyGuiSurface(int surface);
    bool GetGuiSurfaceDC(int surface, HDC *dc);
    bool ReleaseGuiSurfaceDC(int surface, HDC dc);
    /* 0x5C1164: the address of the tick counter the engine reads (NULL: none) */
    void SetTickCounterAdress(uint32_t *counter);
    /* the fog of the map (CFogging): the update mode, the row range and the fading step (stdcall members) */
    void SetFoggingUpdateMode(int mode);
    void SetFoggingRange(int firstRow, int lastRow);
    void SetFoggingFadingStep(int step);
    /* the client origin of the game window on the screen (CSystemEventHandler) */
    void SetWindowPosition(int x, int y);
    /* the index ranges of the animated waves 1..16 and of the boundary stones (0x5C10FC..0x5C117C): first index, count */
    void SetIndexWave(int wave, int first, int count);
    void SetIndexBorderstone(int first, int count);
    /* the dark land flag of the cell x, y (0x5C1220); the flag word is passed on as the caller has it (the export reads a bool) */
    void SetDarkLand(int x, int y, uint32_t flag);
    /* the cache page shown with the frame (0x5C121C) */
    void ShowCachePage(int page, int frame);
    /* the colour of a player (0x5C1190); the RGB words go to rgb[0..2] */
    bool GetPlayerColor(int player, uint32_t *rgb);
    /* the landscape and accessory objects of the image cache (CGfxManager) */
    bool PutLandscapeObject(int id, void *image, void *palette);
    bool PutAccessoryIcon(int id, void *image, void *palette);
    bool Use4444Palettes();
    float GetCurrentZoomFactor();
    /* the graphics object of the cursor marker (the pointer, or NULL to clear it) */
    void SetGfxObject(void *object);
    /* the effect system of the engine (NULL to clear it) */
    void SetEffectSystemInterfacePtr(void *effects);
    /* whether the ground of the column x, row y may change to z (0x5C11F0) */
    bool CanChangeGround(int x, int y, int z);
    /* the world position update of one cell (0x5C1208) and of x and y (0x5C1228) */
    void UpdateWorldPosition(int cell);
    void UpdateWorldPosition(int x, int y);
};
}
#define GFX_INTERFACE_VERSION 0xE5

#endif
