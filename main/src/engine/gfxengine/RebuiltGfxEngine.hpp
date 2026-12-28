/*
 * RebuiltGfxEngine.hpp - the engine object of GfxEngine.dll, rebuilt as a class that implements engine::IGfxEngine.
 *
 * The game allocates the object (game_new(0x28), S4R_InitGfxEngine) and constructs it with IGfxEngine_ctor; the hooks
 * (GfxEngineHooks.cpp) run the rebuilt constructor in place (placement new) and the rebuilt methods below. The object
 * is the one IGfxEngine::Current() points to (g_pGfxEngine, 0xA32A08).
 *
 * IGfxEngine has no virtual functions and no data members, so the derived class has no vtable pointer and its fields
 * start at +0x00: the layout is the one of the listings (docs\InitEngine-chain.asm.txt). The methods hide the
 * IGfxEngine wrappers of the same name: a call through an IGfxEngine pointer still goes to the GfxEngine export, and
 * the export is hooked to the rebuilt method.
 *
 * Fields: the constructor writes +0x00, +0x04, +0x0C (-1), +0x08 (0), +0x14..+0x18 (bytes, 0), +0x1C, +0x20 (dwords, 0).
 * InitEngine and the probe write +0x15..+0x18, +0x1C, +0x20 and read +0x24. Nothing in the chain writes +0x24.
 * The four words at +0x00..+0x0C are not read by the rebuilt code.
 */
#ifndef S4R_ENGINE_GFXENGINE_REBUILTGFXENGINE_HPP
#define S4R_ENGINE_GFXENGINE_REBUILTGFXENGINE_HPP

#include <stddef.h>
#include "msvc6.h"
#include "engine/IGfxEngine.hpp"

namespace engine::gfxengine {

class RebuiltGfxEngine : public IGfxEngine {
public:
    /* 0x18C04F80: IGfxEngine::IGfxEngine (thiscall, ret 0). Sets the fields and clears the DirectDraw global
     * (0x18C40958) and its flag (0x18C40954). Constructed in place by the hook. */
    RebuiltGfxEngine();

    /* 0x18C04FD0: IGfxEngine::~IGfxEngine (exported, thiscall, ret 0). Tears the render device down (the helper 0x18C0F400,
     * not rebuilt), releases the DirectDraw object of the global 0x18C40958 (cooperative level normal first) and traces
     * "Engine object successfully destroyed." */
    void Destruct();

    /* 0x18C08BE0: the camera base x (thiscall, ret 0; no calls, the engine is not used). Returns CameraBase().x. */
    int32_t GetCameraBaseX();

    /* 0x18C08BF0: the camera base y (thiscall, ret 0; no calls). Returns CameraBase().y. */
    int32_t GetCameraBaseY();

    /* 0x18C05220: IGfxEngine::InitEngine (stdcall, ret 0x3C). The configuration is copied to the global block; the
     * hardware check (not with isNT4: error 0x17), the software probe (only with mmx: otherwise error 0x16), the
     * reports, the hardware object flags, the render step, and the render object. */
    bool InitEngine(SGfxRenderConfiguration cfg, bool mmx, int &outSoftwareError, int &outHardwareError, int &outObjectHardwareError);

    /* 0x18C078B0: the software probe (thiscall, ret 0). Stores its error code in softwareError. */
    bool IsSoftwareRenderingAvailable();

    /* 0x18C0F5F0: the render object (cdecl, ret 0): a new device, the common init or CreateRenderDevice, the tail. */
    bool InitRenderObject();

    /* IGfxEngine accessors (stdcall, this first; no calls in their bodies) */
    bool IsGuiMode();              /* 0x18C05DF0: the configuration's guiMode */
    int  GetGfxMode();             /* 0x18C05E00: the colour class global (0x18C39024) */
    int  GetOutputWidth();         /* 0x18C05E10: the configuration's width */
    int  GetOutputHeight();        /* 0x18C05E20: the configuration's height */
    bool IsGfxEngineRebuilded();   /* 0x18C06B30: the device's rebuiltSinceLastCheck, read and cleared (true without a device) */
    int  GetCursorShape();         /* 0x18C0FA30: the cursor shape global; -1 reads as 0 and is stored as 0 */
    void EnableIconLayer(bool on); /* 0x18C06D20: the icon layer global (0x18C39079) */

    /* more exports of IGfxEngine with no IAT wrapper in IGfxEngine.hpp (stdcall, this first; see the .cpp) */
    bool IsCursorVisible();                /* 0x18C0FA50: the cursor-visible global (0x18C38FA8) */
    bool IsCursorFixed();                  /* 0x18C0FB40: the cursor-fixed global (0x18C665B0) */
    bool IsHardwareEngine();               /* 0x18C05CA0: renderingPossible set, and the configuration's flag bit 0 */
    bool IsHardwareRenderingPossible();    /* 0x18C02010: landscapeHardwareAvailable (+0x17) */
    bool IsSoftwareRenderingPossible();    /* 0x18C02020: softwareAvailable (+0x18) */

    /* callback registrations (stdcall, this first): the game's procs are kept in globals; the IGfxEngine wrappers of
     * the same names call these exports */
    void SetIconCallbacks(GfxIconSelectProc select, GfxIconGetProc get); /* 0x18C06D00: 0x18C76760, 0x18C76764 */
    void SetReloadCallback(GfxReloadProc proc);                          /* 0x18C06E10: 0x18C665C0 */
    void SetOwnerIDCallback(GfxOwnerIdProc proc);                        /* 0x18C06E20: 0x18C76768 */
    void SetMiniMapColorCallback(GfxMiniMapColorProc proc);              /* 0x18C06B50: 0x18C737DC */

    /* plain stores into globals (stdcall, this first); no IAT wrapper in IGfxEngine.hpp */
    void SetWidthOfLeftGuiBorder(uint32_t width);       /* 0x18C06DB0: 0x18C39028 */
    static void ApplyLeftGuiBorder();                   /* the border for the current screen height */
    void SetTickCounterAddress(void *address);          /* 0x18C06E30 (export spelled SetTickCounterAdress): 0x18C40950 */
    void ForceMiniMapRefresh();                         /* 0x18C06C00: 0x18C39078 = 1 */
    void SetIndexWave1(uint32_t index, uint8_t value);  /* 0x18C06E40: 0x18C66558 = index, 0x18C66544 = value */
    void SetIndexBorderstone(uint32_t index, uint8_t value); /* 0x18C07080: 0x18C665A4 = index, 0x18C665A0 = value */
    void SetFoggingUpdateMode(uint32_t mode);           /* 0x18C07CA0: 0x18CA11F4 = 0xF, 0x18C3A510 = mode */
    void SetFoggingFadingStep(int32_t step);            /* 0x18C07C40: see the .cpp (min/max into 0x18C39080/0x18C39084) */
    int32_t GetRenderHeight(int32_t value);             /* 0x18C07E90: value * CameraWidthFloat * 1.65f * 1/32, rounded, then >> 16 */
    void SetCursorShape(bool show, int shape);          /* 0x18C0F9A0: the cursor handle table 0x18C65DCC, ShowCursor, SetCursor */
    void FixCursor(bool fix, bool hide);                /* 0x18C0FA60: keeps the cursor in the window; the shape is unk08 */
    bool ShowFrame();                                   /* 0x18C0F850: blits the render surface to the primary surface */
    static bool EnumerateModesFor(engine::ScreenMode::Id mode);

    bool IsResolutionPossible(engine::ScreenMode::Id mode); /* 0x18C0FC90: mode 0..4 fits the video memory and was enumerated */

    /* map coordinates (RebuiltGfxEngine_Coordinates.cpp) */
    int GetClosestMapPoint(int x, int y);                                     /* 0x18C05E30 */
    int GetClosestMapPoint(int x, int y, int &mapX, int &mapY);               /* 0x18C05E60 */
    int GetClosestMapPointOutsideMap(int x, int y, int &mapX, int &mapY);     /* 0x18C05E90 */
    static int GetScreenOffsetsByMapIndices(int x, int y, int &offX, int &offY); /* 0x18C06910 */
    static int GetScreenOffsetsByMapIndices(int index, int &offX, int &offY);    /* 0x18C06980 */
    static uint16_t ConvertRgbToHicol(int r, int g, int b);                   /* 0x18C06B60 */
    void ConvertMapPositionToWorldScreenOffsets(int x, int y, float &offsetX, float &offsetY); /* 0x18C07A80 */
    void ConvertMapPositionToWorldScreenOffsets(int x, int y, int &offsetX, int &offsetY);     /* 0x18C07B20 */
    void SetDarkLand(int x, int y, uint32_t flag);                            /* 0x18C07BE0 */

    /* camera and view (RebuiltGfxEngine_Camera.cpp) */
    static void SetScrollOffsets(int32_t x, int32_t y);                       /* 0x18C050B0 */
    static void SetCameraMode(int32_t mode);                                  /* 0x18C05120 */
    void SetTriangleSize(int32_t size);                                       /* 0x18C05160 */
    static void SetWindowPosition(int32_t x, int32_t y);                      /* 0x18C053F0 */
    static void UpdateWorldPosition(int32_t x, int32_t y);                    /* 0x18C06C10 */
    static void UpdateWorldPositionByIndex(int32_t index);                    /* 0x18C06C90 */
    static void SetCameraViewPosition(int32_t x, int32_t y);                  /* 0x18C07D90 */
    void SetCameraTriangleSize(int32_t size);                                 /* 0x18C07E00 */
    static bool EnableCameraWindow(uint8_t flag, int32_t x, int32_t y, int32_t width, int32_t height); /* 0x18C07D10 */
    static void ShowCachePage(uint32_t page, uint8_t flags);                  /* 0x18C07BB0 */
    static bool CanChangeGround(int32_t x, int32_t y, int32_t value);         /* 0x18C07A40 */
    static void DrawRectangle(RECT *rect, uint16_t color);                    /* 0x18C06DC0 */

    /* the render calls (RebuiltGfxEngine_Render.cpp). Exports, stdcall with this first; the thunks are below. */
    /* 0x18C15CD0, ret 0x1C: the resource draw. Mode 1 locks the final render surface, mode 2 unlocks it and runs the GUI
     * surface blits (0x18C08560); the other modes draw the view's landscape object (0x18C1D060) at the mapped position. */
    bool RenderResource(int p1, int p2, void *p3, void *p4, void *p5, int mode);
    /* 0x18C15EF0, ret 0x18: the object draw. Mode 1 and 2 lock and unlock as above; the other modes draw the object info
     * with the object draw (0x18C160A0 or 0x18C1D060, by the info's byte 0x2C8) at the mapped position. */
    bool RenderObject(int p1, int p2, SGfxObjectInfo *info, int scale, int mode);

    /* GUI surfaces (RebuiltGfxEngine_GuiSurfaces.cpp, RebuiltGfxEngine_GuiAccess.cpp) */
    int CreateGuiSurface(GfxGuiSurfaceDescription *desc);                     /* 0x18C07EE0 */
    int CreateGuiSurface(int surface, GfxGuiSurfaceDescription *desc);        /* 0x18C080B0 */
    bool DestroyGuiSurface(int surface);                                      /* 0x18C08270 */
    bool SetVisibilityOfGuiSurface(int surface, uint8_t visible);             /* 0x18C08430 */
    bool SetGuiSurfacePosition(int surface, int x, int y);                    /* 0x18C08470 */
    bool GetGuiSurfacePosition(int surface, RECT &rect);                      /* 0x18C08500 */
    static uint32_t BeginWriteToSurface(int index, uint32_t lockArg);         /* 0x18C082F0 */
    static bool EndWriteToSurface(int index);                                 /* 0x18C083F0 */
    static bool GetGuiSurfaceDC(int index, HDC *dc);                          /* 0x18C087E0 */
    static bool ReleaseGuiSurfaceDC(int index, HDC dc);                       /* 0x18C088D0 */
    static bool SolidColorFillGuiSurface(int index, uint32_t red, uint32_t green, uint32_t blue); /* 0x18C10720 */
    static bool SolidColorFillGuiSurfaceRect(int index, uint32_t red, uint32_t green, uint32_t blue, uint32_t left,
                                             uint32_t top, uint32_t right, uint32_t bottom);      /* 0x18C10800 */
    static bool BlitFrameToDIB(uint32_t dib);                                 /* 0x18C05DB0 */

    /* colours, minimap, icons, text, cursor (RebuiltGfxEngine_PlayerUi.cpp) */
    bool SetPlayerColor(int index, const uint32_t *color);                    /* 0x18C069F0 */
    bool GetPlayerColor(int index, uint32_t *color);                          /* 0x18C06A60 */
    bool EnableMiniMap(bool on, int a, int b, HWND wnd);                      /* 0x18C06AA0 */
    bool PutAccessoryIcon(int index, void *icon, void *paletteIndex);         /* 0x18C06DE0 */
    bool SetTemporaryText(const char *text, int x, int y, int fontHeight, int fontWidth, uint32_t color); /* 0x18C07540 */
    void RenderCursor();                                                      /* 0x18C05C40 */

    /* objects (RebuiltGfxEngine_Objects.cpp) */
    bool PutLandscapeObject(uint32_t id, uint32_t b, uint32_t c);             /* 0x18C070A0 */

    /* setters and queries (RebuiltGfxEngine_Setters.cpp) */
    void SetIndexWave2(uint32_t index, uint8_t value);
    void SetIndexWave3(uint32_t index, uint8_t value);
    void SetIndexWave4(uint32_t index, uint8_t value);
    void SetIndexWave5(uint32_t index, uint8_t value);
    void SetIndexWave6(uint32_t index, uint8_t value);
    void SetIndexWave7(uint32_t index, uint8_t value);
    void SetIndexWave8(uint32_t index, uint8_t value);
    void SetIndexWave9(uint32_t index, uint8_t value);
    void SetIndexWave10(uint32_t index, uint8_t value);
    void SetIndexWave11(uint32_t index, uint8_t value);
    void SetIndexWave12(uint32_t index, uint8_t value);
    void SetIndexWave13(uint32_t index, uint8_t value);
    void SetIndexWave14(uint32_t index, uint8_t value);
    void SetIndexWave15(uint32_t index, uint8_t value);
    void SetIndexWave16(uint32_t index, uint8_t value);
    void SetIndexWave17(uint32_t index, uint8_t value);
    void SetIndexWave18(uint32_t index, uint8_t value);
    void SetFoggingRange(int32_t lo, int32_t hi);                             /* 0x18C07CC0 */
    void SetGfxObject(const uint32_t *info);                                  /* 0x18C076E0 */
    void SetEffectSystemInterfacePtr(void *ptr);                              /* 0x18C22F20 */
    uint8_t Use4444Palettes();                                                /* 0x18C07B90 */
    bool IsInitialized();                                                     /* 0x18C05DD0 */
    float GetCurrentZoomFactor();                                             /* 0x18C07710 */
    static unsigned InterfaceVersion();                                       /* 0x18C05210 (GetGfxInterfaceVersion is a macro) */
    uint16_t *BeginWriteToVideoSurface(unsigned *pitch);                      /* 0x18C07500 */
    bool EndWriteToVideoSurface();                                            /* 0x18C07520 */
    void SetObjectLayerAccess(GfxObjectInfoProc proc, uint16_t *objects, uint16_t *layer2); /* 0x18C05090 */
    void SetGfxLayerAccess(int32_t mapSize, void *landscape);                 /* 0x18C05020 */

    /* frame and video mode (RebuiltGfxEngine_Frame.cpp) */
    bool RebuildRenderEnvironment(SGfxRenderConfiguration cfg);               /* 0x18C05CD0 */
    bool EnableVideoMode(uint8_t on);                                         /* 0x18C07380 */
    bool IsHardwareRenderingAvailable();                                      /* 0x18C07720 */
    bool RenderFrame(uint8_t forceRedraw, uint8_t landscapeChanged);          /* 0x18C055C0 */

    /* 0x18C02030: the copy assignment of IGfxEngine (export ??4IGfxEngine@@QAEAAV0@ABV0@@Z, thiscall, ret 4). The class
     * name is a guess: the export is IGfxEngine's, and the 0x28 bytes copied are this class's (10 dwords, the whole
     * object). Returns this. */
    RebuiltGfxEngine &CopyAssign(const RebuiltGfxEngine &source);

    /* the object the game's pointer refers to, for the trampolines (the object is constructed by the hook) */
    static RebuiltGfxEngine *From(IGfxEngine *self) { return static_cast<RebuiltGfxEngine *>(self); }

    /* the fields (the layout of the listings; the size is game_new(0x28)) */
    int32_t  unk00;             /* +0x00 constructor: -1 (never read by the rebuilt code) */
    int32_t  unk04;             /* +0x04 constructor: -1 */
    int32_t  unk08;             /* +0x08 constructor: 0 */
    int32_t  unk0C;             /* +0x0C constructor: -1 */
    int32_t  objectCount;       /* +0x10 PutLandscapeObject: objects left of the kind in unk0C */
    uint8_t  videoModeActive;   /* +0x14 constructor: 0 (not read by the chain) */
    uint8_t  renderingPossible;        /* +0x15 set to 1 when the hardware or the software error code is 0 */
    uint8_t  mmxAllowed;        /* +0x16 InitEngine: the mmx argument; nonzero = the software probe runs */
    uint8_t  landscapeHardwareAvailable;       /* +0x17 InitEngine: hardware rendering is possible (0 with isNT4) */
    uint8_t  softwareAvailable;       /* +0x18 InitEngine: software rendering is possible (0 without mmx) */
    uint8_t  unk19[3];          /* +0x19 not written by the chain */
    uint32_t hardwareError;           /* +0x1C hardware error code: 0x17 with isNT4, else from IsHardwareRenderingAvailable */
    uint32_t softwareError;           /* +0x20 software error code: 0x16 without mmx, else the probe's result */
    uint8_t  objectHardwarePossible;  /* +0x24 hardware object rendering is possible (read by InitEngine) */
};

static_assert(offsetof(RebuiltGfxEngine, unk00) == 0x00, "RebuiltGfxEngine::unk00");
static_assert(offsetof(RebuiltGfxEngine, unk0C) == 0x0C, "RebuiltGfxEngine::unk0C");
static_assert(offsetof(RebuiltGfxEngine, videoModeActive) == 0x14, "RebuiltGfxEngine::videoModeActive");
static_assert(offsetof(RebuiltGfxEngine, renderingPossible) == 0x15, "RebuiltGfxEngine::renderingPossible");
static_assert(offsetof(RebuiltGfxEngine, mmxAllowed) == 0x16, "RebuiltGfxEngine::mmxAllowed");
static_assert(offsetof(RebuiltGfxEngine, landscapeHardwareAvailable) == 0x17, "RebuiltGfxEngine::landscapeHardwareAvailable");
static_assert(offsetof(RebuiltGfxEngine, softwareAvailable) == 0x18, "RebuiltGfxEngine::softwareAvailable");
static_assert(offsetof(RebuiltGfxEngine, hardwareError) == 0x1C, "RebuiltGfxEngine::hardwareError");
static_assert(offsetof(RebuiltGfxEngine, softwareError) == 0x20, "RebuiltGfxEngine::softwareError");
static_assert(offsetof(RebuiltGfxEngine, objectHardwarePossible) == 0x24, "RebuiltGfxEngine::objectHardwarePossible");
/* the game allocates the object with game_new(0x28) (S4R_InitGfxEngine, CGameStateHandler_Render.cpp) */
static_assert(sizeof(RebuiltGfxEngine) == 0x28, "RebuiltGfxEngine size (game_new(0x28) in the original)");

/* hook entry of RebuiltGfxEngine::CopyAssign (0x18C02030, thiscall, ret 4) */
RebuiltGfxEngine *CC_THISCALL S4R_RebuiltGfxEngine_CopyAssign(RebuiltGfxEngine *self, const RebuiltGfxEngine *source);

/* hook entries of RebuiltGfxEngine::Destruct (0x18C04FD0, thiscall, ret 0) and GetCameraBaseX (0x18C08BE0, thiscall, ret 0) */
void CC_THISCALL S4R_RebuiltGfxEngine_Destruct(RebuiltGfxEngine *self);
int32_t CC_THISCALL S4R_RebuiltGfxEngine_GetCameraBaseX(RebuiltGfxEngine *self);
int32_t CC_THISCALL S4R_RebuiltGfxEngine_GetCameraBaseY(RebuiltGfxEngine *self);

/* hook entries of RebuiltGfxEngine::RenderResource (0x18C15CD0, stdcall, ret 0x1C) and RenderObject (0x18C15EF0, stdcall,
 * ret 0x18) */
bool CC_STDCALL S4R_RebuiltGfxEngine_RenderResource(RebuiltGfxEngine *self, int p1, int p2, void *p3, void *p4, void *p5,
                                                    int mode);
bool CC_STDCALL S4R_RebuiltGfxEngine_RenderObject(RebuiltGfxEngine *self, int p1, int p2, SGfxObjectInfo *info, int scale,
                                                  int mode);

} /* namespace engine::gfxengine */

#endif
